#include "associations.hpp"
#include <iostream>
#include <set>
using namespace ui;

int wmain(){
    const auto picker=L"C:\\Windows\\System32\\OpenWith.exe";
    if(!offerZipExample(Handler::Unknown,picker,picker,true)||
       offerZipExample(Handler::Unknown,L"Other.exe",picker,true)||
       offerZipExample(Handler::Unknown,picker,picker,false)||
       offerZipExample(Handler::Other,picker,picker,true)||
       offerZipExample(Handler::ZipSoft,picker,picker,true)||
       offerZipExample(Handler::Unknown,L"",L"",true))return 8;
    std::wstring filter;
    std::set<std::wstring> seen;
    for(auto ext:extensions){
        if(*ext!=L'.'||!ext[1]||!seen.insert(ext).second)return 1;
        if(!filter.empty())filter+=L";";
        filter+=L"*";filter+=ext;
    }
    if(filter!=formats||archiveCount>seen.size()||!seen.contains(L".zip")||
        !seen.contains(L".7z")||!seen.contains(L".rar"))return 2;
    if(classifyHandler(L".rar",L"ZIPSOFT.Rar")!=Handler::ZipSoft||
       classifyHandler(L".7z",L"Applications\\ZipSoft.exe")!=Handler::ZipSoft||
       classifyHandler(L".zip",L"CompressedFolder")!=Handler::Other||
       classifyHandler(L".zip",L"ZipSoft.rar")!=Handler::Other||
       classifyHandler(L".zip",nullptr)!=Handler::Unknown)return 3;
    FileDefaults mock;
    mock.archives=archiveCount-1;
    if(mock.confirmed())return 4;
    ++mock.archives;
    if(!mock.confirmed())return 5;
    if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 6;
    auto d=queryDefaults();
    CoUninitialize();
    std::wcout<<L"Current ZipSoft defaults: "<<d.total<<L"/"<<seen.size()<<L"\n";
    auto classified=d.ours+d.other+d.unknown;
    size_t count=0;
    for(auto c:classified)if(c==L'.')++count;
    return count==seen.size()?0:7;
}
