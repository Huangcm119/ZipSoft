#include "dialogs.hpp"
#include "associations.hpp"
#include "paint.hpp"
#include <map>
#include <set>
#include <array>
#include <optional>

namespace ui {
using std::min;
using std::max;
struct Row {
    W name,path,type;
    bool dir{};
    unsigned index{};
    int icon{};
    U64 size{},packed{},modified{};
};
std::vector<Row> rows;
Archive arc;
W folder,summary,lastNote;
int sortCol=0;
bool reverseOrder=false,refreshing=false;
HWND list,tree,search,address;
HIMAGELIST images;
std::map<W,HTREEITEM> branches;
std::map<W,std::pair<int,W>> types;
Paths commandFiles;
W startupCmd;
int clientW,clientH;
int codes[]={0,65001,936,950,932,949,1252,437};
const wchar_t* codeNames[]={L"自动（按格式识别）",L"UTF-8",L"简体中文  GBK / CP936",L"繁體中文  Big5 / CP950",L"日本語  Shift-JIS",L"한국어  CP949",L"西欧语言  Windows-1252",L"DOS  CP437"};
bool loaded(){return !arc.path.empty();}
HWND widget(int id){return GetDlgItem(mainWin,id);}
W title(){return arc.path.filename().wstring();}
int selectedCount(){return ListView_GetSelectedCount(list);}
void status(const W& message){
    lastNote=message;
    RECT r{0,clientH-px(31),clientW,clientH};InvalidateRect(mainWin,&r,FALSE);
}
std::pair<int,W> typeIcon(const W& name,bool directory){
    W key=directory?L"folder":lower(Path(name).extension().wstring());
    if(auto it=types.find(key);it!=types.end())return it->second;
    SHFILEINFOW t{};
    auto image=SHGetFileInfoW(directory?L"folder":(L"file"+key).c_str(),directory?FILE_ATTRIBUTE_DIRECTORY:FILE_ATTRIBUTE_NORMAL,&t,sizeof(t),
        SHGFI_SYSICONINDEX|SHGFI_SMALLICON|SHGFI_USEFILEATTRIBUTES|SHGFI_TYPENAME);
    if(!images)images=(HIMAGELIST)image;
    return types[key]={t.iIcon,directory?L"文件夹":*t.szTypeName?t.szTypeName:L"文件"};
}
W dateText(U64 v){
    if(!v)return L"";
    FILETIME t{DWORD(v),DWORD(v>>32)},local{};SYSTEMTIME sys{};
    if(!FileTimeToLocalFileTime(&t,&local)||!FileTimeToSystemTime(&local,&sys))return L"";
    wchar_t s[64];swprintf(s,64,L"%04d-%02d-%02d  %02d:%02d",sys.wYear,sys.wMonth,sys.wDay,sys.wHour,sys.wMinute);return s;
}
void place(int id,int x,int y,int width,int height){
    MoveWindow(widget(id),x,y,max(0,width),max(0,height),TRUE);
}
void layout(){
    RECT r{};GetClientRect(mainWin,&r);clientW=r.right;clientH=r.bottom;
    int x=px(8);
    for(auto id:toolbar){
        int width=px(id==SMART?81:64);
        place(id,x,px(4),width,px(62));x+=width+px(id==EXTRACT||id==DELARC?14:2);
    }
    int side=std::clamp(clientW/5,px(145),px(260));
    int cy=px(111),height=clientH-cy-px(30);
    place(UPBTN,px(9),px(76),px(33),px(28));
    place(LOC,px(47),px(76),clientW-px(260),px(28));
    place(SEARCHBOX,clientW-px(204),px(76),px(193),px(28));
    place(TREE,0,cy,side,height);
    place(LIST,side+1,cy,clientW-side-1,height);
    int center=px(70)+(clientH-px(100))/2;
    place(HOMEOPEN,clientW/2-px(184),center+px(41),px(176),px(46));
    place(HOMENEW,clientW/2+px(8),center+px(41),px(176),px(46));
    if(list)ListView_SetColumnWidth(list,0,max(px(176),clientW-side-px(495)));
    InvalidateRect(mainWin,nullptr,FALSE);
}
void paint(HWND h){
    PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);
    const int w=clientW,b=clientH-px(30);
    background(dc,ps.rcPaint,RGB(255,255,255));
    auto line=[&](int x1,int y1,int x2,int y2){background(dc,{x1,y1,x2,y2},RGB(220,227,235));};
    line(0,px(70),w,px(70)+1);
    for(int id:{EXTRACT,DELARC}){
        RECT t{};GetWindowRect(widget(id),&t);POINT p{t.right,t.top};ScreenToClient(h,&p);
        line(p.x+px(7),px(13),p.x+px(7)+1,px(57));
    }
    if(!loaded()){
        int center=px(70)+(clientH-px(100))/2;
        DrawIconEx(dc,w/2-px(38),center-px(121),logo,px(76),px(76),0,nullptr,DI_NORMAL);
        label(dc,{0,center-px(39),w,center+px(2)},L"ZipSoft",titleFont,ink);
        label(dc,{0,center+px(3),w,center+px(29)},L"拖入压缩包打开，或拖入文件和文件夹进行压缩",font,muted);
    }else{
        line(0,px(111)-1,w,px(111));
        RECT t{};GetWindowRect(tree,&t);
        line(t.right-t.left,px(111),t.right-t.left+1,b);
    }
    background(dc,{0,b,w,clientH},RGB(246,249,252));line(0,b,w,b+1);
    W left=lastNote.empty()?(loaded()?summary:L"就绪"):lastNote;
    W right=loaded()?L"压缩包大小  "+bytes(arc.bytes):L"ZipSoft  0.1.2  ·  x64";
    label(dc,{px(14),b,w-px(186),clientH},left,small,muted,DT_LEFT);
    label(dc,{w-px(184),b,w-px(14),clientH},right,small,muted,DT_RIGHT);
    EndPaint(h,&ps);
}
void commands(){
    bool open=loaded(),canEdit=open&&arc.editable;
    int n=selectedCount();
    auto active=[&](int id,bool yes){
        EnableMenuItem(GetMenu(mainWin),id,MF_BYCOMMAND|(yes?MF_ENABLED:MF_GRAYED));
        if(auto ctrl=widget(id))EnableWindow(ctrl,yes);
    };
    for(int id:{EXTRACT,HEREARC,SMART,TESTARC,REFRESHARC,SHOWINFO,CLOSEARC,FINDFILE,SELALL})active(id,open);
    active(CODEPAGE,open&&(arc.format==L"zip"||arc.format==L"tar"));
    active(ADDARC,canEdit);active(ADDDIR,canEdit);
    active(DELARC,canEdit&&n);active(RENAMEARC,canEdit&&n==1);active(COPYNAME,n==1);
    bool up=open&&(!folder.empty()||GetWindowTextLengthW(search)>0);
    active(UPDIR,up);active(UPBTN,up);
    if(!refreshing)status(n?L"已选择 "+to_wstring(n)+L" 项":L"");
}
void populateTree(){
    refreshing=true;SendMessageW(tree,WM_SETREDRAW,FALSE,0);TreeView_DeleteAllItems(tree);branches.clear();
    auto insert=[&](const W& p,const W& name,HTREEITEM parent){
        TVINSERTSTRUCTW node{};
        node.hParent=parent;node.hInsertAfter=TVI_LAST;
        auto& t=node.item;t.mask=TVIF_TEXT|TVIF_PARAM|TVIF_IMAGE|TVIF_SELECTEDIMAGE;
        auto it=branches.emplace(p,nullptr).first;
        t.pszText=const_cast<LPWSTR>(name.c_str());t.lParam=(LPARAM)&it->first;
        t.iImage=t.iSelectedImage=typeIcon(name,true).first;
        return it->second=TreeView_InsertItem(tree,&node);
    };
    auto root=insert(L"",title(),TVI_ROOT);
    for(auto& e:arc.items){
        W full=e.name+(e.dir?L"\\":L"");
        size_t begin=0,end;HTREEITEM parent=root;
        while((end=full.find(L'\\',begin))!=W::npos){
            W key=full.substr(0,end+1);
            auto it=branches.find(key);
            parent=it==branches.end()?insert(key,full.substr(begin,end-begin),parent):it->second;
            begin=end+1;
        }
    }
    TreeView_Expand(tree,root,TVE_EXPAND);
    if(!branches.contains(folder))folder.clear();
    TreeView_SelectItem(tree,branches[folder]);SendMessageW(tree,WM_SETREDRAW,TRUE,0);
    refreshing=false;
}
void refreshList(){
    refreshing=true;
    ListView_SetItemCountEx(list,0,0);rows.clear();
    auto filter=lower(getText(search));
    std::set<W> dirs;
    size_t files=0;U64 sum=0;
    for(unsigned i=0;i<arc.items.size();++i){
        auto& e=arc.items[i];
        W path,name;
        bool dir=e.dir;
        if(!filter.empty()){
            if(lower(e.name).find(filter)==W::npos)continue;
            path=name=e.name;
        }else{
            if(!e.name.starts_with(folder))continue;
            name=e.name.substr(folder.size());
            if(name.empty())continue;
            if(auto sep=name.find(L'\\');sep!=W::npos){dir=true;name.resize(sep);}
            path=folder+name;
        }
        if(dir&&!dirs.insert(path).second)continue;
        if(!dir){++files;sum+=e.size;}
        auto [icon,type]=typeIcon(name,dir);
        if(e.unsafe)type=L"受限路径";
        else if(!dir&&e.encrypted)type=L"加密 · "+type;
        U64 mt=e.name==path?(U64(e.time.dwHighDateTime)<<32)|e.time.dwLowDateTime:0;
        rows.push_back({name,path,type,dir,i,icon,dir?0:e.size,dir?0:e.packed,mt});
    }
    std::sort(rows.begin(),rows.end(),[](const Row& x,const Row& y){
        if(x.dir!=y.dir)return x.dir;
        int cmp=0;
        if(sortCol==3)cmp=StrCmpLogicalW(x.type.c_str(),y.type.c_str());
        else if(sortCol){
            U64 a=sortCol==1?x.packed:sortCol==2?x.size:x.modified,b=sortCol==1?y.packed:sortCol==2?y.size:y.modified;
            cmp=a<b?-1:a>b?1:0;
        }
        if(!cmp)cmp=StrCmpLogicalW(x.name.c_str(),y.name.c_str());
        return reverseOrder?cmp>0:cmp<0;
    });
    for(int i=0;i<5;++i){
        HDITEMW item{};item.mask=HDI_FORMAT;
        auto header=ListView_GetHeader(list);Header_GetItem(header,i,&item);
        item.fmt&=~(HDF_SORTUP|HDF_SORTDOWN);
        if(sortCol==i)item.fmt|=reverseOrder?HDF_SORTDOWN:HDF_SORTUP;
        Header_SetItem(header,i,&item);
    }
    ListView_SetItemCountEx(list,int(rows.size()),0);
    InvalidateRect(list,nullptr,TRUE);
    if(!rows.empty())ListView_EnsureVisible(list,0,FALSE);
    summary=to_wstring(files)+L" 个文件    "+to_wstring(dirs.size())+L" 个文件夹    "+bytes(sum);
    if(!arc.editable)summary+=L"     ·    只读";
    W loc=title()+L"  \\  "+folder;SetWindowTextW(address,loc.c_str());
    refreshing=false;commands();
}
void go(W path){
    refreshing=true;folder=std::move(path);
    SetWindowTextW(search,L"");
    if(branches.contains(folder))TreeView_SelectItem(tree,branches[folder]);
    refreshList();SetFocus(list);
}
void display(bool reset=true){
    refreshing=true;
    if(reset){folder.clear();SetWindowTextW(search,L"");}
    for(auto id:{TREE,LIST,SEARCHBOX,LOC,UPBTN})ShowWindow(widget(id),loaded()?SW_SHOW:SW_HIDE);
    for(auto id:{HOMEOPEN,HOMENEW})ShowWindow(widget(id),loaded()?SW_HIDE:SW_SHOW);
    SetWindowTextW(mainWin,loaded()?(title()+L"  -  ZipSoft").c_str():L"ZipSoft");
    if(loaded()){populateTree();refreshList();SetFocus(list);}
    else{ListView_SetItemCountEx(list,0,0);rows.clear();TreeView_DeleteAllItems(tree);branches.clear();SetFocus(widget(HOMEOPEN));}
    refreshing=false;commands();layout();
}
bool openArchive(const Path& path,int cp=0,bool reset=true){
    Archive next;
    if(!run(L"打开压缩包",[&](Job& j){next=inspect(path,cp,j);}))return false;
    arc=std::move(next);display(reset);return true;
}
int selection(){return ListView_GetNextItem(list,-1,LVNI_SELECTED);}
Ids selected(){
    std::set<W> dirs;std::set<unsigned> picked;
    for(int i=selection();i!=-1;i=ListView_GetNextItem(list,i,LVNI_SELECTED)){
        if(rows[i].dir)dirs.insert(rows[i].path);else picked.insert(rows[i].index);
    }
    if(!dirs.empty())for(unsigned i=0;i<arc.items.size();++i){
        W path=arc.items[i].name;
        while(true){
            if(dirs.contains(path)){picked.insert(i);break;}
            auto end=path.find_last_of(L'\\');
            if(end==W::npos)break;
            path.resize(end);
        }
    }
    return {picked.begin(),picked.end()};
}
void newArchive(Paths files){
    Packing d;d.pack.sources=std::move(files);
    if(DialogBoxParamW(app,MAKEINTRESOURCEW(D_PACK),mainWin,packProc,(LPARAM)&d)!=IDOK)return;
    Path file;Archive result;
    bool ok=run(L"正在压缩",[&](Job& j){
        j.password=std::move(d.password);
        file=create(d.pack,j);result=inspect(file,0,j);
    });
    if(ok){arc=std::move(result);display();status(L"已创建  "+file.wstring());}
}
void revise(const Change& change){
    Archive result;
    if(run(L"更新 ZIP 压缩包",[&](Job& j){edit(arc,change,j);result=inspect(arc.path,0,j);})){
        arc=std::move(result);display(false);status(L"已更新并验证压缩包");
    }
}
void unpack(bool smart,bool here=false){
    if(!loaded())return;
    Extracting d;d.name=baseName(arc.path);auto& opt=d.opt;
    opt.dest=arc.path.parent_path();opt.smart=smart;
    if(!smart&&!here){
        opt.ids=selected();if(getText(search).empty())opt.strip=folder;
        if(DialogBoxParamW(app,MAKEINTRESOURCEW(D_EXTRACT),mainWin,extractProc,(LPARAM)&d)!=IDOK)return;
    }
    ExtractResult result;
    if(run(L"正在解压",[&](Job& j){result=extract(arc,opt,j);})){
        W s=L"已解压 "+to_wstring(result.files)+L" 个文件";
        if(result.skipped){s+=L"，跳过 "+to_wstring(result.skipped)+L" 项（链接、受限路径或重名文件）";info(mainWin,s,MB_ICONWARNING);}
        status(s+L"    "+result.root.wstring());
        if(d.after&&!here)showDir(result.root);
    }
}
// Explorer already displays the destination. Keep only the progress window.
int extractHere(const Path& path){
    ExtractResult result;
    if(!run(L"解压到当前目录",[&](Job& j){
        auto source=inspect(path,0,j);
        ExtractOptions opt;
        opt.dest=source.path.parent_path();
        result=extract(source,opt,j);
    }))return 1;
    if(result.skipped)info(nullptr,L"已解压 "+to_wstring(result.files)+L" 个文件，跳过 "+
        to_wstring(result.skipped)+L" 项（链接或受限路径）。",MB_ICONWARNING);
    return 0;
}
void testArchive(){
    ExtractOptions opt;opt.test=true;
    if(run(L"正在测试压缩包",[&](Job& j){extract(arc,opt,j);})){
        info(mainWin,L"压缩包测试通过，未发现数据错误。\n\n"+title()+L"\n共 "+to_wstring(arc.items.size())+L" 项");
    }
}
void openItem(){
    int i=selection();if(i<0)return;
    auto row=rows[i];
    if(row.dir){go(row.path+L"\\");return;}
    if(arc.items[row.index].unsafe){info(mainWin,L"该条目为链接或包含受限路径。");return;}
    static const std::set<W> docs={L".txt",L".log",L".jpg",L".jpeg",L".gif",L".bmp",L".png",L".pdf",L".mp4",L".mp3",L".webp"};
    if(!docs.contains(lower(Path(row.path).extension().wstring()))){unpack(false);return;}
    if(!confirm(mainWin,L"用默认应用打开临时副本？请确认文件来源可信。\n临时副本的修改不会写回压缩包。\n\n"+row.path))return;
    GUID id{};if(FAILED(CoCreateGuid(&id)))return;
    wchar_t tmp[48];StringFromGUID2(id,tmp,48);
    ExtractOptions o;o.dest=fs::temp_directory_path()/(L"ZipSoft-"+W(tmp));o.ids={row.index};
    o.strip=row.path.substr(0,row.path.find_last_of(L'\\')+1);
    ExtractResult r;
    if(run(L"打开文件",[&](Job& j){r=extract(arc,o,j);})&&!r.written.empty())
        if((INT_PTR)ShellExecuteW(mainWin,L"open",r.written[0].c_str(),nullptr,nullptr,SW_NORMAL)<=32)showDir(r.root);
}
void copyName(){
    int i=selection();if(i<0||!OpenClipboard(mainWin))return;
    W path=rows[i].path;auto size=(path.size()+1)*sizeof(wchar_t);
    HGLOBAL buffer=GlobalAlloc(GMEM_MOVEABLE,size);
    if(buffer){
        if(auto data=GlobalLock(buffer)){
            memcpy(data,path.c_str(),size);GlobalUnlock(buffer);
            EmptyClipboard();if(!SetClipboardData(CF_UNICODETEXT,buffer))GlobalFree(buffer);
        }else GlobalFree(buffer);
    }
    CloseClipboard();
}
void addFiles(Paths items){
    if(items.empty()||!arc.editable)return;
    Change c;c.folder=folder;c.add=std::move(items);revise(c);
}
void dropped(Paths paths){
    if(paths.empty())return;
    if(paths.size()==1&&!fs::is_directory(paths.front())&&PathMatchSpecW(paths.front().c_str(),formats)){
        openArchive(paths.front());return;
    }
    if(arc.editable){
        int action=MessageBoxW(mainWin,L"添加到当前 ZIP 压缩包？\n选择“否”将新建压缩包。",L"ZipSoft",MB_YESNOCANCEL|MB_ICONQUESTION);
        if(action==IDYES){addFiles(std::move(paths));return;}
        if(action!=IDNO)return;
    }
    newArchive(std::move(paths));
}
void encoding(){
    auto menu=CreatePopupMenu();
    for(unsigned i=0;i<std::size(codes);++i)
        AppendMenuW(menu,MF_STRING|(arc.cp==codes[i]?MF_CHECKED:0),ENCMENU+i,codeNames[i]);
    RECT r;GetWindowRect(widget(CODEPAGE),&r);
    int id=TrackPopupMenu(menu,TPM_RETURNCMD,r.left,r.bottom,0,mainWin,nullptr);DestroyMenu(menu);
    if(id>=ENCMENU&&id<ENCMENU+int(std::size(codes)))openArchive(arc.path,codes[id-ENCMENU]);
}
void command(int id){
    switch(id){
    case EXITAPP:DestroyWindow(mainWin);return;
    case SETTINGS:defaultSettings(mainWin);return;
    case CONFIRMZIP:confirmZip(mainWin);return;
    case SHOWDEFAULTS:{
        auto d=queryDefaults();
        W text=L"默认使用 ZipSoft 打开（"+to_wstring(d.total)+L" / "+to_wstring(std::size(extensions))+L"）\n";
        text+=d.ours.empty()?L"暂无":d.ours;
        if(!d.other.empty())text+=L"\n\n使用其他应用\n"+d.other;
        if(!d.unknown.empty())text+=L"\n\n未设置或无法确认\n"+d.unknown;
        text+=L"\n\n可在“选项 → 默认打开方式”中更改。";
        info(mainWin,text);
        return;
    }
    case SHOWABOUT:info(mainWin,L"ZipSoft  0.1.2   ·   Windows x64 测试版\n\n轻量开源压缩文件管理器\n项目代码采用 MIT 许可。使用 7-Zip 26.06，许可详见安装目录 licenses 文件夹。\n\nhttps://github.com/Huangcm119/ZipSoft");return;
    case OPENARC:case HOMEOPEN:{
        auto p=choose(mainWin,false,false,true);if(!p.empty())openArchive(p.front());return;
    }
    case NEWARC:case HOMENEW:newArchive({});return;
    }
    if(!loaded())return;
    int i=selection();
    switch(id){
    case CLOSEARC:arc={};display();break;
    case EXTRACT:unpack(false);break;
    case HEREARC:unpack(false,true);break;
    case SMART:unpack(true);break;
    case TESTARC:testArchive();break;
    case OPENITEM:openItem();break;
    case CODEPAGE:encoding();break;
    case COPYNAME:copyName();break;
    case FINDFILE:SetFocus(search);SendMessageW(search,EM_SETSEL,0,-1);break;
    case SELALL:ListView_SetItemState(list,-1,LVIS_SELECTED,LVIS_SELECTED);SetFocus(list);commands();break;
    case REFRESHARC:openArchive(arc.path,arc.cp,false);break;
    case UPBTN:case UPDIR:
        if(!getText(search).empty()){SetWindowTextW(search,L"");SetFocus(list);}
        else if(!folder.empty()){
            W f=folder.substr(0,folder.size()-1);
            go(f.substr(0,f.find_last_of(L'\\')+1));
        }break;
    case SHOWINFO:{
        U64 size=0,files=0;bool enc=false;
        for(auto& e:arc.items){size+=e.size;files+=!e.dir;enc|=e.encrypted;}
        W desc=arc.path.wstring()+L"\n\n格式    "+arc.format+L"\n文件    "+to_wstring(files)+L"\n原始大小    "+bytes(size)+
            L"\n压缩包大小    "+bytes(arc.bytes)+L"\n编辑    "+(arc.editable?L"可编辑":L"只读");
        if(enc)desc+=L"\n包含加密文件";
        if(!arc.comment.empty())desc+=L"\n\n备注\n"+arc.comment.substr(0,1024);
        info(mainWin,desc);break;
    }
    case ADDDIR:case ADDARC:
        if(arc.editable)addFiles(choose(mainWin,id==ADDDIR,true));
        break;
    case DELARC:if(arc.editable&&i>=0){
        Change c;c.remove=selected();
        if(confirm(mainWin,L"从 "+title()+L" 中删除所选的 "+to_wstring(c.remove.size())+L" 个条目？\n此操作无法撤销。"))revise(c);
    }break;
    case RENAMEARC:if(arc.editable&&i>=0&&selectedCount()==1){
        Path path=rows[i].path;Prompt p{L"重命名",L"新名称",path.filename().wstring(),false};
        if(prompt(mainWin,p)&&p.text!=path.filename().wstring()){
            if(!safeName(p.text)||p.text.find(L'\\')!=W::npos){info(mainWin,L"请输入有效的文件名。");return;}
            Change c;c.from=rows[i].path;c.to=(path.parent_path()/p.text).wstring();revise(c);
        }
    }break;
    }
}
// Materialize only the selected entries for the duration of a shell copy.
// Dragging very large selections would require a second full copy on disk.
void dragSelection(){
    ExtractOptions o;o.ids=selected();
    if(o.ids.empty())return;
    if(getText(search).empty())o.strip=folder;
    o.limit=512ULL<<20;
    U64 total=0;
    for(auto id:o.ids){
        const auto& e=arc.items[id];
        if(e.encrypted||e.unsafe||e.size>o.limit-total){
            status(L"所选文件过大、已加密或包含受限路径，请使用“解压”按钮。");return;
        }
        total+=e.size;
    }
    GUID id{};if(FAILED(CoCreateGuid(&id)))return;
    wchar_t name[48];StringFromGUID2(id,name,48);
    o.dest=fs::temp_directory_path()/(L"ZipSoft-drag-"+W(name));
    if(!fs::create_directory(o.dest))return;
    struct Scratch {
        Path dir;
        ~Scratch(){std::error_code ec;fs::remove_all(dir,ec);}
    } scratch{o.dest};
    bool ok=run(L"准备拖放",[&](Job& j){extract(arc,o,j);});
    if(!ok||!(GetAsyncKeyState(VK_LBUTTON)&0x8000))return;
    std::vector<PIDLIST_ABSOLUTE> items;
    std::vector<PCUITEMID_CHILD> children;
    for(const auto& e:fs::directory_iterator(o.dest)){
        auto pidl=ILCreateFromPathW(e.path().c_str());
        if(pidl){items.push_back(pidl);children.push_back(ILFindLastID(pidl));}
    }
    auto parent=ILCreateFromPathW(o.dest.c_str());
    IDataObject* data=nullptr;
    if(parent&&!children.empty()&&SUCCEEDED(SHCreateDataObject(parent,UINT(children.size()),children.data(),nullptr,IID_PPV_ARGS(&data)))){
        DWORD effect=0;
        SHDoDragDrop(mainWin,data,nullptr,DROPEFFECT_COPY,&effect);
        data->Release();
    }
    CoTaskMemFree(parent);
    for(auto p:items)CoTaskMemFree(p);
}
void contextMenu(){
    if(!loaded())return;
    HMENU m=CreatePopupMenu();POINT pt{};GetCursorPos(&pt);
    auto add=[&](int i,const wchar_t* s,bool enabled=true){AppendMenuW(m,MF_STRING|(enabled?0:MF_GRAYED),i,s);};
    if(selectedCount())add(OPENITEM,L"打开");
    add(EXTRACT,selectedCount()?L"解压选中项目...":L"解压到...");
    add(HEREARC,L"解压整个压缩包到当前目录");
    add(SMART,L"智能解压整个压缩包");add(TESTARC,L"测试压缩包");
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    add(ADDARC,L"添加文件...",arc.editable);
    add(RENAMEARC,L"重命名\tF2",arc.editable&&selectedCount()==1);
    add(DELARC,L"删除\tDel",arc.editable&&selectedCount()>0);
    add(COPYNAME,L"复制路径\tCtrl+C",selectedCount()==1);
    int id=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,mainWin,nullptr);DestroyMenu(m);
    if(id)command(id);
}
void notify(NMHDR* n){
    if(n->hwndFrom==tree&&n->code==TVN_SELCHANGEDW&&!refreshing){
        auto item=reinterpret_cast<NMTREEVIEWW*>(n)->itemNew;
        if(item.lParam)go(*reinterpret_cast<W*>(item.lParam));
    }
    if(n->hwndFrom!=list)return;
    switch(n->code){
    case LVN_GETDISPINFOW:{
        auto& item=reinterpret_cast<NMLVDISPINFOW*>(n)->item;
        if(item.iItem<0||size_t(item.iItem)>=rows.size())return;
        const auto& r=rows[item.iItem];
        if(item.mask&LVIF_IMAGE)item.iImage=r.icon;
        if((item.mask&LVIF_TEXT)&&item.pszText){
            W text;
            switch(item.iSubItem){
            case 0:text=r.name;break;
            case 1:if(!r.dir&&r.packed)text=bytes(r.packed);break;
            case 2:if(!r.dir)text=bytes(r.size);break;
            case 3:text=r.type;break;
            case 4:text=dateText(r.modified);break;
            }
            lstrcpynW(item.pszText,text.c_str(),item.cchTextMax);
        }
        break;
    }
    case LVN_COLUMNCLICK:{
        int i=reinterpret_cast<NMLISTVIEW*>(n)->iSubItem;
        reverseOrder=sortCol==i?!reverseOrder:false;sortCol=i;refreshList();break;
    }
    case LVN_ITEMCHANGED:case LVN_ODSTATECHANGED:
        if(!refreshing)commands();
        break;
    case LVN_BEGINDRAG:dragSelection();break;
    case NM_DBLCLK:case NM_RETURN:
        if(selection()>=0)PostMessageW(mainWin,WM_COMMAND,OPENITEM,0);
        break;
    }
}
void applyFont(){
    for(auto id:{TREE,LIST,SEARCHBOX,LOC})SendMessageW(widget(id),WM_SETFONT,(WPARAM)font,TRUE);
}
void init(HWND h){
    mainWin=h;dpi=GetDpiForWindow(h);fonts();
    auto make=[&](const wchar_t* cls,int id,DWORD style,const wchar_t* text=L""){
        auto b=CreateWindowExW(0,cls,text,WS_CHILD|WS_VISIBLE|style,0,0,1,1,h,(HMENU)(INT_PTR)id,app,nullptr);
        if(style&WS_TABSTOP)SetWindowTheme(b,L"Explorer",nullptr);
        if(wcscmp(cls,L"BUTTON")==0)SetWindowSubclass(b,hoverBtn,1,0);
        return b;
    };
    for(int id:toolbar)make(L"BUTTON",id,BS_OWNERDRAW|WS_TABSTOP,id==SHOWINFO?L"信息":captions[id-OPENARC]);
    make(L"BUTTON",HOMEOPEN,BS_OWNERDRAW|WS_TABSTOP,L"打开压缩包");
    make(L"BUTTON",HOMENEW,BS_OWNERDRAW|WS_TABSTOP,L"新建压缩包");
    make(L"BUTTON",UPBTN,BS_OWNERDRAW|WS_TABSTOP,L"上一层");
    address=make(L"EDIT",LOC,ES_READONLY|ES_AUTOHSCROLL|WS_BORDER);
    search=make(L"EDIT",SEARCHBOX,ES_AUTOHSCROLL|WS_TABSTOP|WS_BORDER);
    SendMessageW(search,EM_SETCUEBANNER,TRUE,(LPARAM)L"在压缩包中搜索  (Ctrl+F)");
    SendMessageW(search,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(px(7),px(7)));
    SendMessageW(address,EM_SETMARGINS,EC_LEFTMARGIN,MAKELPARAM(px(8),0));
    list=make(WC_LISTVIEWW,LIST,WS_TABSTOP|LVS_REPORT|LVS_OWNERDATA|LVS_SHOWSELALWAYS|LVS_SHAREIMAGELISTS);
    tree=make(WC_TREEVIEWW,TREE,WS_TABSTOP|TVS_HASBUTTONS|TVS_LINESATROOT|TVS_SHOWSELALWAYS|TVS_FULLROWSELECT);
    typeIcon(L"",true);TreeView_SetImageList(tree,images,TVSIL_NORMAL);
    TreeView_SetItemHeight(tree,px(26));
    ListView_SetExtendedListViewStyle(list,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_LABELTIP|LVS_EX_HEADERDRAGDROP);
    ListView_SetImageList(list,images,LVSIL_SMALL);
    const wchar_t* headers[]={L"名称",L"压缩后大小",L"原始大小",L"类型",L"修改日期"};
    int widths[]={265,103,100,112,153};
    for(int i=0;i<5;++i){
        LVCOLUMNW col{};col.mask=LVCF_TEXT|LVCF_WIDTH|LVCF_FMT;
        col.pszText=const_cast<LPWSTR>(headers[i]);col.cx=px(widths[i]);
        col.fmt=(i==1||i==2)?LVCFMT_RIGHT:LVCFMT_LEFT;
        ListView_InsertColumn(list,i,&col);
    }
    applyFont();DragAcceptFiles(h,TRUE);display();
}
void startup(){
    if(commandFiles.empty())return;
    if(startupCmd==L"--add"||(startupCmd.empty()&&(commandFiles.size()>1||fs::is_directory(commandFiles.front())))){
        newArchive(commandFiles);return;
    }
    if(openArchive(commandFiles.front())){
        if(startupCmd==L"--extract-smart")unpack(true);
        else if(startupCmd==L"--extract")unpack(false);
        else if(startupCmd==L"--test")testArchive();
    }
}
LRESULT CALLBACK mainProc(HWND h,UINT msg,WPARAM w,LPARAM l)try{
    switch(msg){
    case WM_CREATE:init(h);return 0;
    case WM_SIZE:if(w!=SIZE_MINIMIZED&&list)layout();return 0;
    case WM_GETMINMAXINFO:{
        auto m=reinterpret_cast<MINMAXINFO*>(l);m->ptMinTrackSize={px(720),px(488)};return 0;
    }
    case WM_DPICHANGED:{
        dpi=HIWORD(w);fonts();applyFont();auto r=(RECT*)l;
        SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
        layout();return 0;
    }
    case WM_PAINT:paint(h);return 0;
    case WM_ERASEBKGND:return 1;
    case WM_DRAWITEM:paintButton(*(DRAWITEMSTRUCT*)l);return TRUE;
    case WM_COMMAND:
        if(LOWORD(w)==SEARCHBOX){if(HIWORD(w)==EN_CHANGE&&!refreshing&&loaded())refreshList();}
        else command(LOWORD(w));
        return 0;
    case WM_NOTIFY:notify((NMHDR*)l);return 0;
    case WM_CONTEXTMENU:if((HWND)w==list)contextMenu();return 0;
    case WM_DROPFILES:dropped(dropList((HDROP)w));return 0;
    case WM_APP+1:startup();return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(h,msg,w,l);
}catch(...){info(h,L"操作失败，请检查所选文件和目录。",MB_ICONWARNING);return 0;}
} // namespace ui
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int show){
    using namespace ui;
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32|LOAD_LIBRARY_SEARCH_APPLICATION_DIR);
    app=instance;OleInitialize(nullptr);
    Gdiplus::GdiplusStartupInput input;ULONG_PTR token{};
    Gdiplus::GdiplusStartup(&token,&input,nullptr);
    INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_WIN95_CLASSES|ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);
    int argc=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    for(int i=1;i<argc;++i){
        if(i==1&&W(argv[i]).starts_with(L"--"))startupCmd=argv[i];
        else commandFiles.emplace_back(argv[i]);
    }
    LocalFree(argv);
    if(startupCmd==L"--extract-here"||startupCmd==L"--setup-associations"||
       startupCmd==L"--confirm-zip"||startupCmd==L"--association-plan"){
        int rc=2;
        if(startupCmd==L"--setup-associations")
            rc=(queryDefaults().confirmed()||defaultSettings(nullptr))?0:1;
        else if(startupCmd==L"--association-plan"){
            auto d=queryDefaults();
            rc=d.confirmed()?0:zipExample(d.zip).empty()?10:11;
        }
        else if(startupCmd==L"--confirm-zip")rc=confirmZip(nullptr)?0:1;
        else if(commandFiles.size()==1)rc=extractHere(commandFiles.front());
        Gdiplus::GdiplusShutdown(token);OleUninitialize();return rc;
    }
    dpi=GetDpiForSystem();
    WNDCLASSEXW wc{sizeof(wc)};wc.lpszClassName=L"ZipSoft.Native";wc.hInstance=instance;
    wc.hIcon=LoadIconW(app,MAKEINTRESOURCEW(APPICON));wc.hIconSm=(HICON)LoadImageW(app,MAKEINTRESOURCEW(APPICON),IMAGE_ICON,px(16),px(16),0);
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpfnWndProc=mainProc;wc.lpszMenuName=MAKEINTRESOURCEW(MENUBAR);
    RegisterClassExW(&wc);
    RECT screen{};SystemParametersInfoW(SPI_GETWORKAREA,0,&screen,0);
    int width=std::min(px(990),int(screen.right-screen.left)),height=std::min(px(655),int(screen.bottom-screen.top));
    HWND h=CreateWindowExW(WS_EX_ACCEPTFILES,wc.lpszClassName,L"ZipSoft",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        (screen.left+screen.right-width)/2,(screen.top+screen.bottom-height)/2,width,height,nullptr,nullptr,app,nullptr);
    if(!h)return 1;
    ShowWindow(h,show);UpdateWindow(h);
    PostMessageW(h,WM_APP+1,0,0);
    auto accel=LoadAcceleratorsW(app,MAKEINTRESOURCEW(ACCEL));
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0){
        bool typing=GetFocus()==search||GetFocus()==address;
        if(msg.message==WM_KEYDOWN&&msg.wParam==VK_ESCAPE&&(typing||GetWindowTextLengthW(search))){SetWindowTextW(search,L"");SetFocus(list);continue;}
        bool global=msg.message==WM_KEYDOWN&&(GetKeyState(VK_CONTROL)&0x8000)&&msg.wParam!='A'&&msg.wParam!='C';
        if((!typing||global)&&TranslateAcceleratorW(h,accel,&msg))continue;
        if(msg.message==WM_KEYDOWN&&msg.wParam==VK_TAB&&IsDialogMessageW(h,&msg))continue;
        TranslateMessage(&msg);DispatchMessageW(&msg);
    }
    Gdiplus::GdiplusShutdown(token);OleUninitialize();return 0;
}
