#pragma once
#include <windows.h>
#include <shobjidl.h>
#include <shellapi.h>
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
inline bool defaultSettings(HWND owner){
    for(auto uri:{L"ms-settings:defaultapps?registeredAppUser=ZipSoft",L"ms-settings:defaultapps"})
        if((INT_PTR)ShellExecuteW(owner,L"open",uri,nullptr,nullptr,SW_SHOWNORMAL)>32)return true;
    MessageBoxW(owner,L"请在 Windows 设置 → 应用 → 默认应用中搜索 ZipSoft，选择需要关联的格式。",
        L"无法打开默认应用设置",MB_OK|MB_ICONINFORMATION);
    return false;
}
}
