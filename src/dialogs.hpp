#pragma once
#include "engine.hpp"
#include <commctrl.h>
#include <shlobj.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <uxtheme.h>
#include <thread>
#include <chrono>
#include "ids.h"

namespace ui {
using namespace zip;
using std::to_wstring;
HINSTANCE app;
HWND mainWin;
constexpr UINT QUERY_PASS=WM_APP+4,FINISHED=WM_APP+5;
W getText(HWND h){
    int n=GetWindowTextLengthW(h);
    W s(n+1,L'\0');s.resize(GetWindowTextW(h,s.data(),n+1));return s;
}
W value(HWND h,int id){return getText(GetDlgItem(h,id));}
void set(HWND h,int id,const W& s){SetDlgItemTextW(h,id,s.c_str());}
bool tick(HWND h,int id){return IsDlgButtonChecked(h,id)==BST_CHECKED;}
void enable(HWND h,int id,bool yes){EnableWindow(GetDlgItem(h,id),yes);}
void info(HWND h,const W& text,UINT style=MB_ICONINFORMATION){MessageBoxW(h,text.c_str(),L"ZipSoft",style|MB_OK);}
bool confirm(HWND h,const W& text){return MessageBoxW(h,text.c_str(),L"ZipSoft",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)==IDYES;}
void reveal(HWND h){
    HWND input=GetDlgItem(h,SECRET);
    SendMessageW(input,EM_SETPASSWORDCHAR,tick(h,REVEAL)?0:0x25cf,0);
    InvalidateRect(input,nullptr,TRUE);
}
W bytes(U64 size){
    if(size<1024)return to_wstring(size)+L" B";
    double n=double(size);int i=0;while(n>=1024&&i<4){n/=1024;i++;}
    const wchar_t* unit[]={L"B",L"KB",L"MB",L"GB",L"TB"};
    wchar_t s[64];swprintf(s,64,L"%.1f %ls",n,unit[i]);return s;
}
void showDir(const Path& p){
    if(!p.empty() && fs::is_directory(p))
        ShellExecuteW(mainWin,L"explore",p.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
}
Paths dropList(HDROP drop){
    Paths files;
    auto n=DragQueryFileW(drop,0xffffffff,nullptr,0);
    for(UINT i=0;i<n;++i){
        W s(DragQueryFileW(drop,i,nullptr,0)+1,L'\0');
        s.resize(DragQueryFileW(drop,i,s.data(),UINT(s.size())));files.emplace_back(s);
    }
    DragFinish(drop);return files;
}
constexpr auto formats=L"*.zip;*.7z;*.rar;*.zipx;*.001;*.tar;*.gz;*.tgz;*.xz;*.txz;*.bz2;*.tbz;*.tbz2;*.zst;*.tzst;*.iso;*.cab;*.wim;*.lzh;*.lha;*.apk;*.jar;*.arj;*.deb;*.rpm;*.dmg;*.img;*.msi;*.lzma;*.cbz;*.cbr";
Paths choose(HWND h,bool folder=false,bool many=false,bool archive=false){
    IFileOpenDialog* dlg=nullptr;
    Paths paths;
    if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dlg))))return paths;
    DWORD options=0;dlg->GetOptions(&options);
    if(folder)options|=FOS_PICKFOLDERS;
    if(many)options|=FOS_ALLOWMULTISELECT;
    dlg->SetOptions(options|FOS_FORCEFILESYSTEM|FOS_NOCHANGEDIR);
    COMDLG_FILTERSPEC spec[]={{L"压缩文件",formats},{L"所有文件",L"*.*"}};
    if(archive)dlg->SetFileTypes(2,spec);
    dlg->SetTitle(folder?L"选择文件夹":archive?L"打开压缩包":L"添加文件");
    IShellItemArray* result=nullptr;
    if(SUCCEEDED(dlg->Show(h))&&SUCCEEDED(dlg->GetResults(&result))){
        DWORD count=0;result->GetCount(&count);
        for(DWORD i=0;i<count;++i){
            IShellItem* item=nullptr;PWSTR text=nullptr;
            if(SUCCEEDED(result->GetItemAt(i,&item))){
                if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&text))){paths.emplace_back(text);CoTaskMemFree(text);}
                item->Release();
            }
        }
        result->Release();
    }
    dlg->Release();return paths;
}
void chooseDest(HWND h,const W& fmt){
    Path file=value(h,TARGET);
    IFileSaveDialog* dlg=nullptr;
    if(FAILED(CoCreateInstance(CLSID_FileSaveDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dlg))))return;
    dlg->SetTitle(L"选择保存位置");
    dlg->SetFileName(file.filename().c_str());
    dlg->SetDefaultExtension(fmt.c_str());
    IShellItem* parent=nullptr;
    if(SUCCEEDED(SHCreateItemFromParsingName(file.parent_path().c_str(),nullptr,IID_PPV_ARGS(&parent)))){
        dlg->SetFolder(parent);parent->Release();
    }
    IShellItem* item=nullptr;
    if(SUCCEEDED(dlg->Show(h))&&SUCCEEDED(dlg->GetResult(&item))){
        PWSTR text=nullptr;
        if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&text))){set(h,TARGET,text);CoTaskMemFree(text);}
        item->Release();
    }
    dlg->Release();
}
template<class T>T* state(HWND h,UINT m,LPARAM lp){
    if(m==WM_INITDIALOG)SetWindowLongPtrW(h,DWLP_USER,lp);
    return reinterpret_cast<T*>(GetWindowLongPtrW(h,DWLP_USER));
}
struct Prompt{W title,label,text;bool secret;};
INT_PTR CALLBACK promptProc(HWND h,UINT m,WPARAM w,LPARAM l){
    auto p=state<Prompt>(h,m,l);
    if(m==WM_INITDIALOG){
        SetWindowTextW(h,p->title.c_str());set(h,NOTE,p->label);set(h,SECRET,p->text);
        if(p->secret)reveal(h);else ShowWindow(GetDlgItem(h,REVEAL),SW_HIDE);
        SendDlgItemMessageW(h,SECRET,EM_SETSEL,0,-1);return TRUE;
    }
    if(m==WM_COMMAND){
        if(LOWORD(w)==REVEAL)reveal(h);
        if(LOWORD(w)==IDOK){
            p->text=value(h,SECRET);if(p->text.empty())return TRUE;
            EndDialog(h,IDOK);
        }
        if(LOWORD(w)==IDCANCEL)EndDialog(h,IDCANCEL);
    }
    return FALSE;
}
bool prompt(HWND h,Prompt& p){return DialogBoxParamW(app,MAKEINTRESOURCEW(D_TEXT),h,promptProc,(LPARAM)&p)==IDOK;}
struct Work{
    W title;std::function<void(Job&)> task;Job job;
    std::thread thread;W error;ULONGLONG start=0;
};
INT_PTR CALLBACK busyProc(HWND h,UINT m,WPARAM w,LPARAM l){
    Work* p=state<Work>(h,m,l);if(!p)return FALSE;
    auto& j=p->job;
    if(m==WM_INITDIALOG){
        SetWindowTextW(h,p->title.c_str());
        SendDlgItemMessageW(h,PROG,PBM_SETRANGE32,0,1000);
        j.ask=[h,&j](){
            W s;SendMessageW(h,QUERY_PASS,0,(LPARAM)&s);
            if(s.empty())j.cancel=true;
            return s;
        };
        p->start=GetTickCount64();SetTimer(h,1,100,nullptr);
        p->thread=std::thread([h,p]{
            CoInitializeEx(nullptr,COINIT_MULTITHREADED);
            try{p->task(p->job);}
            catch(const Failure& e){p->error=e.message;}
            catch(const fs::filesystem_error& e){p->error=L"无法访问文件或目录，请检查权限和剩余空间。\n"+e.path1().wstring();}
            catch(...){p->error=L"操作失败，请检查文件、路径和可用内存。";}
            CoUninitialize();PostMessageW(h,FINISHED,0,0);
        });
        return TRUE;
    }
    if(m==QUERY_PASS){
        Prompt pass{L"解压密码",L"此压缩包已加密，请输入密码",L"",true};
        if(!j.cancel&&prompt(h,pass))*reinterpret_cast<W*>(l)=std::move(pass.text);
        return TRUE;
    }
    if(m==WM_TIMER){
        W s;
        {std::lock_guard guard(j.lock);s=j.current;}
        if(!j.cancel&&!s.empty())set(h,NOTE,s);
        auto total=j.total.load(),done=j.done.load();
        auto ratio=total?int(std::min(1.,double(done)/total)*1000):0;
        SendDlgItemMessageW(h,PROG,PBM_SETPOS,ratio,0);
        W percent=total?to_wstring(ratio/10)+L"%     ":L"";
        set(h,DETAILS,percent+L"已用时 "+to_wstring((GetTickCount64()-p->start)/1000)+L" 秒");
        return TRUE;
    }
    if(m==FINISHED){KillTimer(h,1);p->thread.join();EndDialog(h,IDOK);return TRUE;}
    if(m==WM_CLOSE||(m==WM_COMMAND&&LOWORD(w)==IDCANCEL)){
        j.cancel=true;enable(h,IDCANCEL,false);set(h,NOTE,L"正在取消…");return TRUE;
    }
    return FALSE;
}
bool run(const W& name,std::function<void(Job&)> func){
    Work w{name,std::move(func)};
    if(DialogBoxParamW(app,MAKEINTRESOURCEW(D_BUSY),mainWin,busyProc,(LPARAM)&w)!=IDOK)return false;
    if(!w.error.empty()&&!w.job.cancel)info(mainWin,w.error,MB_ICONWARNING);
    return w.error.empty()&&!w.job.cancel;
}
void options(HWND h,int id,std::initializer_list<const wchar_t*> names,int active=0){
    for(auto n:names)SendDlgItemMessageW(h,id,CB_ADDSTRING,0,(LPARAM)n);
    SendDlgItemMessageW(h,id,CB_SETCURSEL,active,0);
}
int choice(HWND h,int id){return int(SendDlgItemMessageW(h,id,CB_GETCURSEL,0,0));}
struct Packing { Pack pack;W password; };
void listSources(HWND h,Pack& p,Paths paths){
    bool empty=p.sources.empty();
    for(const auto& path:paths){
        if(std::find(p.sources.begin(),p.sources.end(),path)!=p.sources.end())continue;
        p.sources.push_back(path);
        SendDlgItemMessageW(h,LIST,LB_ADDSTRING,0,(LPARAM)path.c_str());
    }
    if(empty&&!p.sources.empty()){
        Path first=p.sources.front();
        W stem=p.sources.size()>1?first.parent_path().filename().wstring():fs::is_directory(first)?first.filename().wstring():first.stem().wstring();
        if(stem.empty())stem=L"新建压缩包";
        set(h,TARGET,uniquePath(first.parent_path()/(stem+L"."+p.format)).wstring());
    }
    enable(h,IDOK,!p.sources.empty());
}
INT_PTR CALLBACK packProc(HWND h,UINT m,WPARAM w,LPARAM l)try{
    auto d=state<Packing>(h,m,l);if(!d)return FALSE;
    auto& p=d->pack;
    if(m==WM_INITDIALOG){
        options(h,FORMAT,{L"ZIP",L"7z"});
        options(h,LEVEL,{L"仅存储",L"快速压缩",L"标准压缩",L"最大压缩",L"极限压缩"},2);
        options(h,VOLUME,{L"不分卷",L"10 MB",L"25 MB",L"100 MB",L"500 MB",L"1 GB",L"2 GB",L"4 GB"});
        enable(h,VOLUME,false);enable(h,HIDEFILES,false);
        SendDlgItemMessageW(h,LIST,LB_SETHORIZONTALEXTENT,1800,0);
        DragAcceptFiles(h,TRUE);
        Paths initial;initial.swap(p.sources);listSources(h,p,std::move(initial));
        return TRUE;
    }
    if(m==WM_DROPFILES){listSources(h,p,dropList((HDROP)w));return TRUE;}
    if(m!=WM_COMMAND)return FALSE;
    switch(LOWORD(w)){
        case ADDITEM:case FOLDER:listSources(h,p,choose(h,LOWORD(w)==FOLDER,true));break;
        case REMOVEITEM:
            for(int i=int(p.sources.size())-1;i>=0;--i)if(SendDlgItemMessageW(h,LIST,LB_GETSEL,i,0)>0){
                p.sources.erase(p.sources.begin()+i);SendDlgItemMessageW(h,LIST,LB_DELETESTRING,i,0);
            }
            enable(h,IDOK,!p.sources.empty());break;
        case FORMAT:if(HIWORD(w)==CBN_SELCHANGE){
            bool seven=choice(h,FORMAT)==1;p.format=seven?L"7z":L"zip";
            enable(h,VOLUME,seven);enable(h,HIDEFILES,seven);
            CheckDlgButton(h,HIDEFILES,seven?BST_CHECKED:BST_UNCHECKED);
            Path old=value(h,TARGET);
            if(!old.empty())set(h,TARGET,uniquePath(old.replace_extension(p.format)).wstring());
        }break;
        case PICK:chooseDest(h,p.format);break;
        case REVEAL:reveal(h);break;
        case IDOK:{
            p.path=value(h,TARGET);
            if(!p.path.is_absolute()||!safeName(p.path.filename().wstring())){info(h,L"请选择完整的输出文件路径。");break;}
            if(lower(p.path.extension().wstring())!=L"."+p.format)p.path+=L"."+p.format;
            if(fs::exists(p.path)){info(h,L"目标已存在，请换一个文件名。");break;}
            static const int levels[]={0,1,5,7,9};
            static const U64 sizes[]={0,10,25,100,500,1024,2048,4096};
            p.level=levels[choice(h,LEVEL)];
            p.volume=p.format==L"7z"?sizes[choice(h,VOLUME)]*1048576:0;
            d->password=value(h,SECRET);p.hideNames=tick(h,HIDEFILES);
            EndDialog(h,IDOK);break;
        }
        case IDCANCEL:EndDialog(h,IDCANCEL);break;
        default:return FALSE;
    }
    return TRUE;
}catch(...){info(h,L"无法读取所选路径，请重新选择。",MB_ICONWARNING);return TRUE;}
struct Extracting{ExtractOptions opt;W name;bool after=true;};
INT_PTR CALLBACK extractProc(HWND h,UINT m,WPARAM w,LPARAM l)try{
    auto d=state<Extracting>(h,m,l);if(!d)return FALSE;
    auto& o=d->opt;
    if(m==WM_INITDIALOG){
        set(h,TARGET,o.dest.wstring());
        options(h,CONFLICT,{L"自动重命名",L"跳过已有文件",L"覆盖已有文件"});
        set(h,SUBDIR,L"创建子文件夹   "+d->name+L"\\");
        CheckDlgButton(h,SUBDIR,BST_CHECKED);
        CheckDlgButton(h,AFTER,BST_CHECKED);
        CheckDlgButton(h,SELONLY,o.ids.empty()?BST_UNCHECKED:BST_CHECKED);
        enable(h,SELONLY,!o.ids.empty());return TRUE;
    }
    if(m!=WM_COMMAND)return FALSE;
    switch(LOWORD(w)){
        case PICK:{auto files=choose(h,true);if(!files.empty())set(h,TARGET,files.front().wstring());break;}
        case IDOK:{
            Path dest=value(h,TARGET);
            if(!dest.is_absolute()){info(h,L"请选择完整的目标文件夹路径。");return TRUE;}
            o.conflict=Conflict(choice(h,CONFLICT));
            if(o.conflict==Conflict::Replace&&!confirm(h,L"同名文件将被替换，确定继续吗？"))return TRUE;
            o.dest=tick(h,SUBDIR)?dest/d->name:dest;
            if(!tick(h,SELONLY)){o.ids.clear();o.strip.clear();}
            d->after=tick(h,AFTER);EndDialog(h,IDOK);break;
        }
        case IDCANCEL:EndDialog(h,IDCANCEL);break;
        default:return FALSE;
    }
    return TRUE;
}catch(...){info(h,L"请选择有效的目标文件夹。");return TRUE;}
}
