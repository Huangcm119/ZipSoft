#pragma once
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

namespace zip {
namespace fs=std::filesystem;
using W=std::wstring;
using Path=fs::path;
using Paths=std::vector<Path>;
using Ids=std::vector<unsigned>;
using U64=uint64_t;
struct Failure { W message; };
[[noreturn]] inline void fail(const W& text){throw Failure{text};}
inline W lower(W s){
    if(!s.empty()) CharLowerBuffW(s.data(),(DWORD)s.size());
    return s;
}
struct Job {
    std::atomic_bool cancel{};
    std::atomic<U64> total{},done{};
    std::mutex lock;
    W current,error,password;
    std::function<W()> ask;
    void status(const W& s){std::lock_guard guard(lock); current=s;}
    void check()const{if(cancel)fail(L"操作已取消");}
    ~Job(){if(!password.empty()) SecureZeroMemory(password.data(),password.size()*sizeof(wchar_t));}
};
struct Entry {
    W name;
    U64 size{},packed{};
    FILETIME time{};
    bool dir{},encrypted{},unsafe{};
};
struct Archive {
    Path path;
    W format,comment;
    std::vector<Entry> items;
    U64 bytes{},stamp{};
    int cp{};
    bool editable{};
};
enum class Conflict { Rename, Skip, Replace };
struct ExtractOptions {
    Path dest;
    Ids ids; // empty means the whole archive
    W strip;
    Conflict conflict=Conflict::Rename;
    bool test{},smart{};
    U64 limit=U64(1)<<40;
};
struct ExtractResult {
    Path root;
    unsigned files{},skipped{};
    Paths written;
};
struct Pack {
    Path path;
    Paths sources;
    W format=L"zip";
    int level=5;
    U64 volume{};
    bool hideNames=true;
};
struct Change {
    Paths add;
    W folder;
    Ids remove;
    W from,to;
};
Path uniquePath(const Path& path,bool folder=false);
bool safeName(const W& name);
W baseName(const Path& path);
Archive inspect(const Path& path,int cp,Job& job);
ExtractResult extract(const Archive& arc,const ExtractOptions& opts,Job& job);
Path create(const Pack& pack,Job& job);
void edit(const Archive& arc,const Change& change,Job& job);
}
