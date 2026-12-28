#pragma once
#include <windows.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <filesystem>
#include <string>
#include <iterator>
#include "formats.hpp"

namespace ui {
enum class Handler { ZipSoft, Other, Unknown };

// Look at the effective handler, not just the presence of our registration.
inline Handler classifyHandler(const wchar_t* extension, const wchar_t* progId) {
    if(!progId || !*progId)return Handler::Unknown;
    auto own=std::wstring(L"ZipSoft")+extension;
    if(!_wcsicmp(progId,own.c_str()) || !_wcsicmp(progId,L"Applications\\ZipSoft.exe"))
        return Handler::ZipSoft;
    return Handler::Other;
}
struct FileDefaults {
    unsigned archives{},total{};
    Handler zip=Handler::Unknown;
    std::wstring ours,other,unknown;
    bool confirmed()const{return archives==archiveCount;}
};
inline FileDefaults queryDefaults(){
    FileDefaults result;
    IApplicationAssociationRegistration* reg=nullptr;
    CoCreateInstance(CLSID_ApplicationAssociationRegistration,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&reg));
    for(unsigned i=0;i<std::size(extensions);++i){
        PWSTR id=nullptr;
        Handler state=Handler::Unknown;
        if(reg && SUCCEEDED(reg->QueryCurrentDefault(extensions[i],AT_FILEEXTENSION,AL_EFFECTIVE,&id)))
            state=classifyHandler(extensions[i],id);
        CoTaskMemFree(id);
        if(!wcscmp(extensions[i],L".zip"))result.zip=state;
        auto& group=state==Handler::ZipSoft?result.ours:state==Handler::Other?result.other:result.unknown;
        if(!group.empty())group+=L"  ";
        group+=extensions[i];
        if(state==Handler::ZipSoft){
            ++result.total;
            if(i<archiveCount)++result.archives;
        }
    }
    if(reg)reg->Release();
    return result;
}
// Only use a sample when Windows itself routes ZIP files to its chooser.
// An unresolved COM query alone does not mean that no application owns ZIP.
inline bool offerZipExample(Handler zip, const std::wstring& handler,
                            const std::wstring& chooser, bool hasSample) {
    return zip==Handler::Unknown && hasSample && !chooser.empty() &&
        !_wcsicmp(handler.c_str(),chooser.c_str());
}
inline std::wstring zipExample(Handler zip){
    if(zip!=Handler::Unknown)return {};
    wchar_t command[MAX_PATH]{},sys[MAX_PATH]{},exe[32768]{};
    DWORD len=MAX_PATH;
    if(AssocQueryStringW(ASSOCF_NONE,ASSOCSTR_EXECUTABLE,L".zip",L"open",command,&len)!=S_OK)return {};
    UINT n=GetSystemDirectoryW(sys,MAX_PATH);
    DWORD count=GetModuleFileNameW(nullptr,exe,DWORD(std::size(exe)));
    if(!n||n>=MAX_PATH||!count||count>=std::size(exe))return {};
    auto sample=std::filesystem::path(exe).parent_path()/L"ZipSoft.zip";
    std::error_code error;
    bool present=std::filesystem::is_regular_file(sample,error);
    if(!offerZipExample(zip,command,std::wstring(sys)+L"\\OpenWith.exe",present))return {};
    return sample.wstring();
}
inline bool defaultSettings(HWND owner){
    for(auto uri:{L"ms-settings:defaultapps?registeredAppUser=ZipSoft",L"ms-settings:defaultapps"})
        if((INT_PTR)ShellExecuteW(owner,L"open",uri,nullptr,nullptr,SW_SHOWNORMAL)>32)return true;
    MessageBoxW(owner,L"请在 Windows 设置 → 应用 → 默认应用中搜索 ZipSoft，选择需要关联的格式。",
        L"无法打开默认应用设置",MB_OK|MB_ICONINFORMATION);
    return false;
}
inline bool confirmZip(HWND owner){
    auto d=queryDefaults();
    if(d.zip==Handler::ZipSoft){
        if(owner)MessageBoxW(owner,L"Windows 已将 ZipSoft 设为 ZIP 的默认应用。",L"ZIP 打开方式",MB_OK|MB_ICONINFORMATION);
        return true;
    }
    auto sample=zipExample(d.zip);
    if(!sample.empty()){
        SHELLEXECUTEINFOW se{sizeof(se)};
        se.hwnd=owner;
        se.fMask=SEE_MASK_NOASYNC|SEE_MASK_FLAG_NO_UI;
        se.lpFile=sample.c_str();
        se.lpVerb=L"open";
        se.nShow=SW_SHOWNORMAL;
        if(ShellExecuteExW(&se))return true;
    }
    return defaultSettings(owner);
}
}
