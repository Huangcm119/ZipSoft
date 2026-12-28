#include "engine.hpp"
#include "Common/MyInitGuid.h"
#include "7zip/Archive/IArchive.h"
#include "7zip/IPassword.h"
#include <map>
#include <set>
#include <memory>
#include <bit>
#include <cwctype>
#include <array>
#include <utility>

namespace zip {
using std::to_wstring;
namespace {
W winerr(DWORD e=GetLastError()){
    wchar_t msg[512]{};
    FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,nullptr,e,0,msg,512,nullptr);
    return *msg?msg:L"Windows 错误 "+to_wstring(e);
}
void require(bool ok,const W& msg){if(!ok)fail(msg);}
void checked(HRESULT h,Job& j,const W& what){
    j.check();
    if(h!=S_OK)fail(j.error.empty()?what:j.error);
}
U64 number(FILETIME ft){return (U64(ft.dwHighDateTime)<<32)|ft.dwLowDateTime;}
struct Handle {
    HANDLE h=INVALID_HANDLE_VALUE;
    Handle()=default;
    explicit Handle(HANDLE v):h(v){}
    Handle(const Handle&)=delete;
    void close(){if(h!=INVALID_HANDLE_VALUE)CloseHandle(std::exchange(h,INVALID_HANDLE_VALUE));}
    ~Handle(){close();}
};
struct Temp {
    Path path;
    ~Temp(){if(!path.empty()) DeleteFileW(path.c_str());}
};
Path tempName(const Path& dir, W suffix=L".tmp"){
    GUID id{}; if(FAILED(CoCreateGuid(&id)))fail(L"无法生成临时文件名");
    wchar_t name[40];StringFromGUID2(id,name,40);
    return dir/(L".zs-"+W(name)+suffix);
}
struct Prop : PROPVARIANT {
    Prop(){PropVariantInit(this);}
    ~Prop(){PropVariantClear(this);}
    Prop(const Prop&)=delete;
    W str()const{return vt==VT_BSTR && bstrVal?W(bstrVal,SysStringLen(bstrVal)):L"";}
    U64 val()const{
        if(vt==VT_UI8)return uhVal.QuadPart;
        if(vt==VT_UI4)return ulVal;
        if(vt==VT_BOOL)return boolVal!=VARIANT_FALSE;
        if(vt==VT_UI2)return uiVal;
        return 0;
    }
};
HRESULT assign(PROPVARIANT* p,const W& s){
    p->vt=VT_BSTR;p->bstrVal=SysAllocStringLen(s.data(),UINT(s.size()));
    return p->bstrVal?S_OK:E_OUTOFMEMORY;
}
template<class T> struct Ptr {
    T* p=nullptr;
    explicit Ptr(T* t=nullptr):p(t){}
    Ptr(const Ptr&)=delete;
    T* operator->()const{return p;}
    void reset(T* v=nullptr){if(p)p->Release();p=v;}
    ~Ptr(){reset();}
};
#define COMREF(BASE,...) \
    std::atomic<ULONG> refs{1}; \
    ULONG STDMETHODCALLTYPE AddRef() noexcept override{return ++refs;} \
    ULONG STDMETHODCALLTYPE Release() noexcept override{auto n=--refs;if(!n)delete this;return n;} \
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** result) noexcept override{ \
      *result=nullptr; if(id==IID_IUnknown || id==IID_##BASE)*result=static_cast<BASE*>(this); \
      __VA_ARGS__ if(!*result)return E_NOINTERFACE; AddRef();return S_OK; }
#define ALSO(I) else if(id==IID_##I)*result=static_cast<I*>(this);
#define METHOD(name,...) HRESULT STDMETHODCALLTYPE name(__VA_ARGS__) noexcept override
#define PROGRESS \
    METHOD(SetTotal,UInt64 n){job.total=n;job.done=0;return job.cancel?E_ABORT:S_OK;} \
    METHOD(SetCompleted,const UInt64* n){if(n)job.done=*n;return job.cancel?E_ABORT:S_OK;}
template<class F> HRESULT protect(Job& job,F func) noexcept{
    try{job.check();func();return S_OK;}
    catch(const Failure& e){job.error=e.message;}
    catch(const fs::filesystem_error& e){job.error=L"文件系统错误\n"+e.path1().wstring()+L"\n"+winerr(e.code().value());}
    catch(...){job.error=L"处理文件时内存不足或数据异常";}
    return E_ABORT;
}
HRESULT password(Job& j,BSTR* out)noexcept{
    *out=nullptr;
    return protect(j,[&]{
        if(j.password.empty() && j.ask)j.password=j.ask();
        if(j.password.empty())fail(L"需要输入解压密码");
        *out=SysAllocString(j.password.c_str());
        if(!*out)fail(L"内存不足");
    });
}
W numbered(unsigned i){W s=to_wstring(i);while(s.size()<3)s=L"0"+s;return s;}
struct Reader final:IInStream {
    COMREF(IInStream,ALSO(ISequentialInStream))
    Handle file;
    Path name;
    U64 unit{},length{},pos{},stamp{};
    unsigned current=0;
    bool split{};
    Reader(const Path& path,bool volumes=false):name(path),split(volumes){
        openPart(0);
        BY_HANDLE_FILE_INFORMATION info{};
        if(!GetFileInformationByHandle(file.h,&info))fail(L"读取文件信息失败");
        stamp=number(info.ftLastWriteTime);
        unit=length=(U64(info.nFileSizeHigh)<<32)|info.nFileSizeLow;
        if(split){
            require(unit>0,L"首卷为空");
            for(unsigned i=1;i<100000;++i){
                Path part=partName(i);
                if(!fs::exists(part))break;
                U64 s=fs::file_size(part);
                require(s<=unit && length%unit==0,L"分卷大小异常，请检查是否缺卷");
                length+=s;
            }
        }
    }
    Path partName(unsigned i)const{return i?Path(name).replace_extension(numbered(i+1)):name;}
    void openPart(unsigned i){
        auto path=partName(i);file.close();
        file.h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(file.h==INVALID_HANDLE_VALUE)fail(L"无法读取 "+path.wstring()+L"\n"+winerr());
        BY_HANDLE_FILE_INFORMATION info{};
        if(!GetFileInformationByHandle(file.h,&info) || (info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))
            fail(L"不读取链接文件\n"+path.wstring());
        current=i;
    }
    METHOD(Read,void* data,UInt32 n,UInt32* got){
        if(got)*got=0;
        if(pos>=length||!n)return S_OK;
        if(split){
            unsigned i=unsigned(pos/unit);
            if(i!=current){try{openPart(i);}catch(...){return E_FAIL;}}
            LARGE_INTEGER p{};p.QuadPart=pos%unit;
            if(!SetFilePointerEx(file.h,p,nullptr,FILE_BEGIN))return E_FAIL;
            n=UInt32(std::min<U64>(n,unit-pos%unit));
        }
        DWORD r=0;
        if(!ReadFile(file.h,data,n,&r,nullptr))return HRESULT_FROM_WIN32(GetLastError());
        if(got)*got=r;
        pos+=r;return S_OK;
    }
    METHOD(Seek,Int64 off,UInt32 origin,UInt64* out){
        U64 base=origin==FILE_END?length:origin==FILE_CURRENT?pos:0;
        if(origin>2 || (off<0 && U64(0)-U64(off)>base))return HRESULT_FROM_WIN32(ERROR_NEGATIVE_SEEK);
        LARGE_INTEGER p{};p.QuadPart=base+off;
        if(p.QuadPart<0)return E_INVALIDARG;
        if(!split&&!SetFilePointerEx(file.h,p,nullptr,FILE_BEGIN))return HRESULT_FROM_WIN32(GetLastError());
        pos=p.QuadPart;if(out)*out=pos;return S_OK;
    }
};
struct Writer final:IOutStream {
    COMREF(IOutStream,ALSO(ISequentialOutStream))
    Handle file;Job& job;U64 budget;
    Writer(const Path& path,Job& j,U64 limit=~U64{}):job(j),budget(limit){
        file.h=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file.h==INVALID_HANDLE_VALUE)fail(L"无法新建文件 "+path.wstring()+L"\n"+winerr());
    }
    METHOD(Write,const void* data,UInt32 n,UInt32* done){
        if(done)*done=0;
        if(job.cancel)return E_ABORT;
        if(n>budget){job.error=L"解压数据超出空间限制";return E_ABORT;}
        DWORD count=0;
        if(!WriteFile(file.h,data,n,&count,nullptr)||count!=n){job.error=L"写入失败，请检查磁盘剩余空间和权限";return E_FAIL;}
        if(done)*done=count;
        budget-=count;return S_OK;
    }
    METHOD(Seek,Int64 off,UInt32 origin,UInt64* out){
        LARGE_INTEGER v{},p{};v.QuadPart=off;
        if(!SetFilePointerEx(file.h,v,&p,origin))return E_FAIL;
        if(out)*out=p.QuadPart;
        return S_OK;
    }
    METHOD(SetSize,UInt64 n){
        if(n>budget && budget<(1ULL<<60))return E_ABORT;
        UInt64 pos=0;
        return Seek(0,FILE_CURRENT,&pos)==S_OK && Seek(n,FILE_BEGIN,nullptr)==S_OK &&
            SetEndOfFile(file.h)?Seek(pos,FILE_BEGIN,nullptr):E_FAIL;
    }
};
struct Engine{
    HMODULE dll{};
    using Factory=HRESULT (WINAPI*)(const GUID*,const GUID*,void**);
    Factory make{};
    std::map<W,GUID> classes;
    Engine(){
        wchar_t exe[32768];GetModuleFileNameW(nullptr,exe,32768);
        auto path=Path(exe).parent_path()/L"7z.dll";
        dll=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        require(dll,L"无法加载同目录的 7z.dll，请重新安装 ZipSoft。");
        make=std::bit_cast<Factory>(GetProcAddress(dll,"CreateObject"));
        auto count=std::bit_cast<HRESULT (WINAPI*)(UInt32*)>(GetProcAddress(dll,"GetNumberOfFormats"));
        auto prop=std::bit_cast<HRESULT (WINAPI*)(UInt32,PROPID,PROPVARIANT*)>(GetProcAddress(dll,"GetHandlerProperty2"));
        UInt32 n=0;
        require(make&&count&&prop&&count(&n)==S_OK,L"压缩引擎版本不兼容");
        for(UInt32 i=0;i<n;++i){
            Prop name,id;
            prop(i,0,&name);prop(i,1,&id);
            if(id.vt==VT_BSTR&&SysStringByteLen(id.bstrVal)==sizeof(GUID))
                memcpy(&classes[lower(name.str())],id.bstrVal,sizeof(GUID));
        }
    }
    ~Engine(){if(dll)FreeLibrary(dll);}
    template<class T> T* get(const W& format,const GUID& iid){
        auto it=classes.find(format);
        T* obj=nullptr;
        if(it==classes.end()||make(&it->second,&iid,reinterpret_cast<void**>(&obj))!=S_OK)
            fail(L"引擎不支持该操作 "+format);
        return obj;
    }
};
Engine& engine(){static Engine instance;return instance;}

struct OpenCallback final:IArchiveOpenCallback,IArchiveOpenVolumeCallback,ICryptoGetTextPassword {
    COMREF(IArchiveOpenCallback,ALSO(IArchiveOpenVolumeCallback)ALSO(ICryptoGetTextPassword))
    Path path;Job& job;U64 size;
    OpenCallback(const Path& f,Job& j,U64 s):path(f),job(j),size(s){}
    METHOD(SetTotal,const UInt64*,const UInt64*){return job.cancel?E_ABORT:S_OK;}
    METHOD(SetCompleted,const UInt64*,const UInt64*){return job.cancel?E_ABORT:S_OK;}
    METHOD(CryptoGetTextPassword,BSTR* out){return password(job,out);}
    METHOD(GetProperty,PROPID id,PROPVARIANT* v){
        PropVariantInit(v);
        if(id==kpidName)return assign(v,path.filename().wstring());
        if(id==kpidSize){v->vt=VT_UI8;v->uhVal.QuadPart=size;}
        return S_OK;
    }
    METHOD(GetStream,const wchar_t* name,IInStream** out){
        *out=nullptr;
        try{
            W part=name;
            if(!safeName(part)||part.find_first_of(L"\\/")!=W::npos)return S_FALSE;
            auto file=path.parent_path()/part;
            if(!fs::is_regular_file(file))return S_FALSE;
            *out=new Reader(file);return S_OK;
        }catch(...){return S_FALSE;}
    }
};

void property(IUnknown* obj,const wchar_t* name,unsigned value,const W& text={},bool boolean=false){
    Ptr<ISetProperties> s;
    require(obj->QueryInterface(IID_ISetProperties,(void**)&s.p)==S_OK,L"该格式不支持设置参数");
    Prop v;
    if(boolean){v.vt=VT_BOOL;v.boolVal=value?VARIANT_TRUE:VARIANT_FALSE;}
    else if(!text.empty())assign(&v,text);
    else {v.vt=VT_UI4;v.ulVal=value;}
    require(s->SetProperties(&name,&v,1)==S_OK,L"无法应用压缩参数 "+W(name));
}
using Strings=std::vector<W>;
W guess(const Path& p){
    W ext=lower(p.extension().wstring());
    static const std::map<W,W> types={
        {L".zipx",L"zip"},{L".jar",L"zip"},{L".apk",L"zip"},{L".xpi",L"zip"},
        {L".tgz",L"gzip"},{L".gz",L"gzip"},{L".tbz",L"bzip2"},{L".tbz2",L"bzip2"},
        {L".bz2",L"bzip2"},{L".txz",L"xz"},{L".zst",L"zstd"},{L".tzst",L"zstd"},
        {L".lha",L"lzh"},{L".img",L"iso"},{L".deb",L"ar"},{L".msi",L"compound"},
        {L".001",L"7z"},{L".cbz",L"zip"},{L".cbr",L"rar"}};
    auto it=types.find(ext);
    return it==types.end()?ext.empty()?L"":ext.substr(1):it->second;
}
bool compound(const Path& p){
    auto name=lower(p.filename().wstring());
    for(auto tail:{L".tar.gz",L".tgz",L".tar.bz2",L".tbz2",L".tbz",L".tar.xz",L".txz",L".tar.zst",L".tzst"})
        if(name.ends_with(tail))return true;
    return false;
}
struct Opened {
    Temp inner;
    Ptr<IInArchive> ar;
    W format;
    U64 length{},stamp{};
    ~Opened(){close();}
    void close(){if(ar.p){ar->Close();ar.reset();}}
    void load(const Path& path,int cp,Job& job){
        auto ext=lower(path.extension().wstring());
        bool split=ext==L".001";
        Ptr<Reader> stream(new Reader(path,split));
        length=stream->length;stamp=stream->stamp;
        Ptr<OpenCallback> cb(new OpenCallback(path,job,length));
        W fmt=guess(path);
        Strings candidates{fmt,L"zip",L"7z",L"rar5",L"rar",L"gzip",L"bzip2",L"xz",L"tar",L"zstd",L"cab",L"iso",L"udf",L"lzh",L"nsis"};
        if(split&&lower(path.stem().extension().wstring())==L".zip")candidates[0]=L"zip";
        if(fmt==L"rar")candidates.insert(candidates.begin(),L"rar5");
        std::set<W> tried;
        for(const auto& name:candidates){
            if(!engine().classes.contains(name)||!tried.insert(name).second||name==L"pe")continue;
            job.check();stream->Seek(0,0,nullptr);
            Ptr<IInArchive> handler(engine().get<IInArchive>(name,IID_IInArchive));
            if(cp&&(name==L"zip"||name==L"tar"))property(handler.p,L"cp",cp);
            UInt64 check=ext==L".exe"? (16ULL<<20): (1ULL<<20);
            auto hr=handler->Open(stream.p,&check,cb.p);
            if(hr==S_OK){ar.reset(std::exchange(handler.p,nullptr));format=name;return;}
            if(hr==E_ABORT || !job.error.empty())checked(hr,job,L"打开操作已中止");
            if(hr!=S_FALSE&&hr!=E_NOTIMPL&&name==fmt)break;
        }
        job.check();
        fail(L"无法打开压缩包。请检查格式、密码、分卷和文件完整性。\n"+path.filename().wstring());
    }
    U64 info(PROPID id){Prop v;ar->GetArchiveProperty(id,&v);return v.val();}
    U64 num(UInt32 i,PROPID id){Prop v;ar->GetProperty(i,id,&v);return v.val();}
    W text(UInt32 i,PROPID id){Prop v;ar->GetProperty(i,id,&v);return v.str();}
    void open(const Path&,int,Job&);
};
void ensureFolder(const Path& target){
    Path path=target.root_path();
    for(auto& part:target.relative_path()){
        if(part.empty()||part==L".")continue;
        require(part!=L"..",L"目标目录无效");
        path/=part;
        DWORD a=GetFileAttributesW(path.c_str());
        if(a==INVALID_FILE_ATTRIBUTES){
            if(!CreateDirectoryW(path.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)
                fail(L"无法创建目录 "+path.wstring()+L"\n"+winerr());
            a=GetFileAttributesW(path.c_str());
        }
        if(a==INVALID_FILE_ATTRIBUTES||!(a&FILE_ATTRIBUTE_DIRECTORY)||(a&FILE_ATTRIBUTE_REPARSE_POINT))
            fail(L"目标路径有重名文件或链接，已停止写入\n"+path.wstring());
    }
}
W zone(const Path& path){
    Handle input(CreateFileW((path.wstring()+L":Zone.Identifier").c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr));
    if(input.h==INVALID_HANDLE_VALUE)return {};
    char data[4096]{};DWORD n=0;
    if(!ReadFile(input.h,data,sizeof(data),&n,nullptr))return {};
    std::string s(data,n);
    if(s.find("ZoneId=4")!=s.npos)return L"4";
    if(s.find("ZoneId=3")!=s.npos)return L"3";
    return {};
}
void mark(const Path& p,const W& id){
    if(id.empty())return;
    Handle f(CreateFileW((p.wstring()+L":Zone.Identifier").c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr));
    if(f.h==INVALID_HANDLE_VALUE)return;
    std::string s="[ZoneTransfer]\r\nZoneId="+std::string(id.begin(),id.end())+"\r\n";
    DWORD n;WriteFile(f.h,s.data(),DWORD(s.size()),&n,nullptr);
}
struct Unpack final:IArchiveExtractCallback,ICryptoGetTextPassword {
    COMREF(IArchiveExtractCallback,ALSO(IProgress)ALSO(ICryptoGetTextPassword))
    Job& job;
    PROGRESS
    METHOD(CryptoGetTextPassword,BSTR* out){return password(job,out);}
    const Archive* arc{};
    ExtractOptions opt;
    ExtractResult result;
    Temp temp;
    Ptr<Writer> writer;
    Path target,forced;
    W webZone;
    FILETIME mtime{};
    U64 used{};
    W item;
    explicit Unpack(Job& j):job(j){}
    METHOD(GetStream,UInt32 i,ISequentialOutStream** stream,Int32 mode){
        *stream=nullptr;
        if(mode!=0)return S_OK;
        return protect(job,[&]{
            writer.reset();target.clear();mtime={};
            if(!forced.empty()){target=forced;item=L"读取内部 TAR";}
            else{
                if(!arc||i>=arc->items.size())fail(L"压缩包索引无效");
                const Entry& e=arc->items[i];
                item=e.name;
                if(e.unsafe){++result.skipped;return;}
                W name=e.name;
                if(!opt.strip.empty()&&name.starts_with(opt.strip))name.erase(0,opt.strip.size());
                if(!safeName(name)){++result.skipped;return;}
                target=result.root/name;
                if(e.dir){ensureFolder(target);target.clear();return;}
                ensureFolder(target.parent_path());
                const DWORD a=GetFileAttributesW(target.c_str());
                if(a!=INVALID_FILE_ATTRIBUTES){
                    if(opt.conflict==Conflict::Skip){target.clear();++result.skipped;return;}
                    if(opt.conflict==Conflict::Rename)target=uniquePath(target);
                    else if((a&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))||fs::equivalent(arc->path,target))
                        fail(L"无法覆盖该文件\n"+target.wstring());
                }
                if(e.size>opt.limit-used)fail(L"解压后数据量超出限制或可用空间不足");
                mtime=e.time;
            }
            job.status(item);
            auto scratch=tempName(target.parent_path());
            writer.reset(new Writer(scratch,job,opt.limit-used));
            temp.path=scratch;
            writer->AddRef();*stream=writer.p;
        });
    }
    METHOD(PrepareOperation,Int32){return job.cancel?E_ABORT:S_OK;}
    METHOD(SetOperationResult,Int32 r){
        return protect(job,[&]{
            if(r!=0){
                const W message=r==1?L"不支持此压缩方法":r==9?L"密码错误":r==4||r==5?L"分卷缺失或文件不完整":L"校验失败，文件损坏或密码不正确";
                fail(message+L"\n"+item);
            }
            if(!writer.p)return;
            if(number(mtime))SetFileTime(writer->file.h,nullptr,nullptr,&mtime);
            writer.reset();
            used+=fs::file_size(temp.path);
            mark(temp.path,webZone);
            if(!MoveFileExW(temp.path.c_str(),target.c_str(),opt.conflict==Conflict::Replace?MOVEFILE_REPLACE_EXISTING:0))
                fail(L"保存文件失败 "+target.wstring()+L"\n"+winerr());
            temp.path.clear();
            ++result.files;
            if(result.written.size()<128)result.written.push_back(target);
        });
    }
};
void Opened::open(const Path& path,int cp,Job& job){
    load(path,cp,job);
    if(compound(path)&&format!=L"tar"){
        require(format==L"gzip"||format==L"bzip2"||format==L"xz"||format==L"zstd",L"复合包的外层格式不匹配");
        auto totalLength=length,origTime=stamp;
        Ptr<Unpack> cb(new Unpack(job));
        auto dir=fs::temp_directory_path();
        cb->forced=tempName(dir,L".tar");
        cb->opt.limit=std::min<U64>(fs::space(dir).available/2,64ULL<<30);
        UInt32 i=0;
        checked(ar->Extract(&i,1,0,cb.p),job,L"解开外层压缩失败");
        inner.path=cb->forced;
        close();load(inner.path,cp,job);
        require(format==L"tar",L"内层不是有效的 TAR 文件");
        length=totalLength;stamp=origTime;
    }
}
} // namespace
bool safeName(const W& path){
    if(path.empty()||path.size()>32000||path.find_first_of(L"<>:\"|?*/")!=W::npos)return false;
    size_t start=0;
    for(size_t i=0;i<=path.size();++i){
        if(i<path.size()&&path[i]!=L'\\'){if(path[i]<32)return false;continue;}
        if(i==start||i-start>255||path[i-1]==L'.'||path[i-1]==L' ')return false;
        W part=lower(path.substr(start,i-start));
        part.resize(std::min(part.size(),part.find(L'.')));
        while(!part.empty()&&part.back()==L' ')part.pop_back();
        if(part==L"con"||part==L"prn"||part==L"nul"||part==L"aux"||part==L"conin$"||part==L"conout$"||
           (part.size()==4&&(part.starts_with(L"com")||part.starts_with(L"lpt"))&&wcschr(L"0123456789¹²³",part[3])))return false;
        start=i+1;
    }
    return true;
}
W baseName(const Path& path){
    Path n=path.stem();
    if(lower(n.extension().wstring())==L".tar" || path.extension()==L".001")n=n.stem();
    return n.empty()?L"解压文件":n.wstring();
}
Path uniquePath(const Path& path,bool folder){
    Path p=path;
    for(unsigned i=2;GetFileAttributesW(p.c_str())!=INVALID_FILE_ATTRIBUTES;++i){
        require(i<100000,L"重名文件太多");
        p=path.parent_path()/((folder?path.filename():path.stem()).wstring()+L" ("+to_wstring(i)+L")"+(folder?L"":path.extension().wstring()));
    }
    return p;
}
Archive inspect(const Path& path,int cp,Job& j){
    j.status(L"读取文件列表…");
    Archive result;
    result.path=fs::absolute(path).lexically_normal(); result.cp=cp;
    Opened o;o.open(result.path,cp,j);
    result.bytes=o.length;result.stamp=o.stamp;result.format=o.format;
    UInt32 n=0;checked(o.ar->GetNumberOfItems(&n),j,L"无法读取文件列表");
    require(n<=2000000,L"文件条目过多，超出本版支持范围");
    Prop comment;o.ar->GetArchiveProperty(kpidComment,&comment);result.comment=comment.str();
    result.editable=o.format==L"zip"&&lower(path.extension().wstring())==L".zip"&&
        !o.info(kpidOffset)&&!o.info(kpidIsVolume)&&o.info(kpidNumVolumes)<2&&
        !o.info(kpidErrorFlags)&&!o.info(kpidWarningFlags)&&!cp&&result.comment.empty();
    result.items.reserve(n);
    j.total=n;j.done=0;
    for(UInt32 i=0;i<n;i++){
        j.check();
        auto& e=result.items.emplace_back();
        e.name=o.text(i,kpidPath);
        if(e.name.empty())e.name=path.stem().wstring();
        std::replace(e.name.begin(),e.name.end(),L'/',L'\\');
        e.dir=o.num(i,kpidIsDir);
        if(e.dir&&e.name.ends_with(L"\\"))e.name.pop_back();
        e.size=o.num(i,kpidSize);e.packed=o.num(i,kpidPackSize);
        e.encrypted=o.num(i,kpidEncrypted);
        Prop t;o.ar->GetProperty(i,kpidMTime,&t);
        if(t.vt==VT_FILETIME)e.time=t.filetime;
        auto attrs=o.num(i,kpidAttrib);
        e.unsafe=!safeName(e.name)||(attrs&FILE_ATTRIBUTE_REPARSE_POINT)||((attrs>>16)&0170000)==0120000||(o.num(i,kpidPosixAttrib)&0170000)==0120000||
            o.num(i,kpidIsAltStream)||!o.text(i,kpidSymLink).empty()||!o.text(i,kpidHardLink).empty();
        if(e.encrypted||e.unsafe||(result.editable&&!o.text(i,kpidComment).empty()))result.editable=false;
        j.done=i+1;
    }
    return result;
}
ExtractResult extract(const Archive& a,const ExtractOptions& opt,Job& j){
    Opened o;o.open(a.path,a.cp,j);
    require(o.length==a.bytes&&o.stamp==a.stamp&&o.format==a.format,L"压缩包已被修改，请刷新后重试。");
    Ptr<Unpack> cb(new Unpack(j));
    cb->arc=&a;cb->opt=opt;
    if(!opt.test){
        require(!opt.dest.empty(),L"请选择目标文件夹");
        Path dest=fs::absolute(opt.dest).lexically_normal();
        if(opt.smart&&a.items.size()>1){
            W top=a.items.front().name.substr(0,a.items.front().name.find(L'\\'));
            for(const auto& e:a.items)if(e.name!=top&&!e.name.starts_with(top+L"\\")){
                dest=uniquePath(dest/baseName(a.path),true);break;
            }
        }
        ensureFolder(dest);
        cb->result.root=dest;cb->webZone=zone(a.path);
        cb->opt.limit=std::min<U64>(opt.limit,fs::space(dest).available);
    }
    Ids ids=opt.ids;
    std::sort(ids.begin(),ids.end());ids.erase(std::unique(ids.begin(),ids.end()),ids.end());
    require(ids.empty()||ids.back()<a.items.size(),L"所选项目已失效");
    j.total=0;j.done=0;
    checked(o.ar->Extract(ids.empty()?nullptr:ids.data(),ids.empty()?UInt32(-1):UInt32(ids.size()),opt.test,cb.p),j,L"处理失败，请检查密码或分卷。");
    require(!o.info(kpidErrorFlags),L"压缩包有结构错误或缺失分卷");
    return std::move(cb->result);
}

namespace {
struct Source {
    W name;
    Path path;
    UInt32 old=UInt32(-1);
    bool renamed{},dir{};
    U64 size{};
    FILETIME time{};
    DWORD attr{};
};
using Sources=std::vector<Source>;
void collect(Sources& sources,const Paths& files,const W& folder,Job& j){
    j.status(L"正在统计文件…");
    auto add=[&](const Path& path,const W& name){
        j.check();
        WIN32_FILE_ATTRIBUTE_DATA info{};
        if(!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&info))fail(L"无法读取 "+path.wstring());
        require(!(info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT),L"不支持压缩链接或联接目录\n"+path.wstring());
        require(safeName(name),L"文件名无效\n"+name);
        auto& f=sources.emplace_back();
        f.path=path;f.name=name;f.attr=info.dwFileAttributes;
        f.dir=f.attr&FILE_ATTRIBUTE_DIRECTORY;
        f.time=info.ftLastWriteTime;
        f.size=(U64(info.nFileSizeHigh)<<32)|info.nFileSizeLow;
        return f.dir;
    };
    for(auto file:files){
        file=fs::absolute(file).lexically_normal();
        if(file.filename().empty())file=file.parent_path();
        if(add(file,folder+file.filename().wstring())){
            for(const auto& e:fs::recursive_directory_iterator(file))
                add(e.path(),folder+e.path().lexically_relative(file.parent_path()).wstring());
        }
    }
    std::set<W> seen;
    for(auto& s:sources)if(!seen.insert(lower(s.name)).second)fail(L"存在同名项目，请先改名\n"+s.name);
}
struct Update final:IArchiveUpdateCallback,ICryptoGetTextPassword2 {
    COMREF(IArchiveUpdateCallback,ALSO(IProgress)ALSO(ICryptoGetTextPassword2))
    Job& job;const Sources& src;
    Update(Job& j,const Sources& s):job(j),src(s){}
    PROGRESS
    METHOD(CryptoGetTextPassword2,Int32* defined,BSTR* out){
        *defined=!job.password.empty();*out=nullptr;
        return *defined?password(job,out):S_OK;
    }
    METHOD(GetUpdateItemInfo,UInt32 i,Int32* data,Int32* props,UInt32* index){
        if(i>=src.size())return E_INVALIDARG;
        const auto& s=src[i];
        bool fresh=s.old==UInt32(-1);
        if(data)*data=fresh;
        if(props)*props=fresh||s.renamed;
        if(index)*index=s.old;
        return job.cancel?E_ABORT:S_OK;
    }
    METHOD(GetProperty,UInt32 i,PROPID id,PROPVARIANT* v){
        if(i>=src.size())return E_INVALIDARG;
        const auto& f=src[i];PropVariantInit(v);
        switch(id){
            case kpidPath:return assign(v,f.name);
            case kpidIsDir:v->vt=VT_BOOL;v->boolVal=f.dir?VARIANT_TRUE:VARIANT_FALSE;break;
            case kpidSize:v->vt=VT_UI8;v->uhVal.QuadPart=f.size;break;
            case kpidAttrib:v->vt=VT_UI4;v->ulVal=f.attr;break;
            case kpidMTime:v->vt=VT_FILETIME;v->filetime=f.time;break;
            case kpidIsAnti:v->vt=VT_BOOL;v->boolVal=VARIANT_FALSE;break;
        }
        return S_OK;
    }
    METHOD(GetStream,UInt32 i,ISequentialInStream** s){
        *s=nullptr;
        return protect(job,[&]{
            const auto& f=src.at(i);
            job.status(f.name);
            if(f.dir)return;
            auto reader=new Reader(f.path);
            if(reader->length!=f.size||reader->stamp!=number(f.time)){
                reader->Release();fail(L"源文件已变更\n"+f.name);
            }
            *s=reader;
        });
    }
    METHOD(SetOperationResult,Int32 r){return r?E_FAIL:S_OK;}
};
void writeArchive(IOutArchive* out,const Path& file,const Sources& sources,Job& j,Temp& tmp){
    Ptr<Writer> stream(new Writer(file,j));
    tmp.path=file;
    Ptr<Update> cb(new Update(j,sources));
    j.total=0;j.done=0;
    checked(out->UpdateItems(stream.p,UInt32(sources.size()),cb.p),j,L"压缩失败，请检查文件权限和磁盘空间。");
    require(FlushFileBuffers(stream->file.h),L"无法将压缩包完整写入磁盘");
}
void packOptions(IOutArchive* out,const Pack& pack,Job& j){
    Ptr<ISetProperties> props;
    checked(out->QueryInterface(IID_ISetProperties,(void**)&props.p),j,L"无法设置压缩选项");
    const wchar_t* names[]{L"x",L"mt",pack.format==L"zip"?L"em":L"he"};
    PROPVARIANT v[3]{};
    v[0].vt=VT_UI4;v[0].ulVal=pack.level;
    v[1].vt=VT_UI4;v[1].ulVal=std::clamp(DWORD(GetActiveProcessorCount(ALL_PROCESSOR_GROUPS)),1ul,8ul);
    if(pack.format==L"zip")assign(v+2,L"AES256");
    else {v[2].vt=VT_BOOL;v[2].boolVal=pack.hideNames?VARIANT_TRUE:VARIANT_FALSE;}
    auto h=props->SetProperties(names,v,j.password.empty()?2:3);
    PropVariantClear(v+2);
    checked(h,j,L"无法设置压缩等级或加密方式");
}
Path splitArchive(Temp& tmp,const Pack& pack,Job& j){
    Ptr<Reader> input(new Reader(tmp.path));
    require(pack.volume>=1024*1024&&input->length/pack.volume<99998,L"分卷容量太小");
    auto part=[&](unsigned i){return Path(pack.path.wstring()+L"."+numbered(i));};
    unsigned count=unsigned((input->length+pack.volume-1)/pack.volume);
    for(unsigned i=1;i<=count+1;++i)require(!fs::exists(part(i)),L"同名分卷已存在，请更改输出名。");
    std::vector<std::unique_ptr<Temp>> parts;
    std::vector<BYTE> buf(1<<20);
    j.total=input->length;j.done=0;
    for(unsigned i=1;i<=count;++i){
        j.status(L"写入分卷 "+numbered(i));
        auto dest=part(i);
        auto& guard=parts.emplace_back(std::make_unique<Temp>());
        Ptr<Writer> output(new Writer(dest,j));
        guard->path=dest;
        for(U64 left=std::min(pack.volume,input->length-input->pos);left;){
            j.check();UInt32 n=0;
            checked(input->Read(buf.data(),UInt32(std::min<U64>(left,buf.size())),&n),j,L"读取分卷失败");
            require(n>0,L"分卷不完整");
            checked(output->Write(buf.data(),n,nullptr),j,L"写入分卷失败");
            left-=n;j.done+=n;
        }
    }
    for(auto& t:parts)t->path.clear();
    return part(1);
}
} // namespace
Path create(const Pack& pack,Job& j){
    require(!pack.sources.empty(),L"请添加文件或文件夹");
    require(!fs::exists(pack.path),L"目标已存在，请换一个压缩包名称。");
    require(pack.format==L"zip"||pack.format==L"7z",L"不支持的压缩格式");
    require(!pack.volume||pack.format==L"7z",L"分卷仅支持 7z");
    Sources sources;collect(sources,pack.sources,L"",j);
    auto dest=fs::absolute(pack.path);
    ensureFolder(dest.parent_path());
    Temp temp;
    {
        Ptr<IOutArchive> out(engine().get<IOutArchive>(pack.format,IID_IOutArchive));
        packOptions(out.p,pack,j);
        writeArchive(out.p,tempName(dest.parent_path()),sources,j,temp);
    }
    j.check();
    if(pack.volume)return splitArchive(temp,pack,j);
    if(!MoveFileExW(temp.path.c_str(),dest.c_str(),MOVEFILE_WRITE_THROUGH))fail(L"无法保存压缩包\n"+winerr());
    temp.path.clear();return dest;
}
void edit(const Archive& a,const Change& change,Job& j){
    require(a.editable,L"此压缩包只读。仅可编辑未加密、无分卷、无注释的普通 ZIP。");
    require(j.password.empty(),L"不能在编辑时设置密码");
    Temp tmp;
    Sources sources;
    std::set<unsigned> remove(change.remove.begin(),change.remove.end());
    Opened orig;orig.open(a.path,a.cp,j);
    require(orig.length==a.bytes&&orig.stamp==a.stamp&&orig.format==L"zip",L"源文件已更改，请刷新后重试");
    for(unsigned i=0;i<a.items.size();++i){
        if(remove.contains(i))continue;
        const auto& e=a.items[i];
        auto& s=sources.emplace_back();
        s.name=e.name;s.size=e.size;s.dir=e.dir;s.time=e.time;s.old=i;
        s.attr=DWORD(orig.num(i,kpidAttrib));
        if(!change.from.empty()&&(e.name==change.from||e.name.starts_with(change.from+L"\\"))){
            s.name=change.to+e.name.substr(change.from.size());s.renamed=true;
            require(safeName(s.name),L"名称包含不允许的符号");
        }
    }
    collect(sources,change.add,change.folder,j);
    {
        Ptr<IOutArchive> out;
        checked(orig.ar->QueryInterface(IID_IOutArchive,(void**)&out.p),j,L"引擎无法更新此压缩包");
        writeArchive(out.p,tempName(a.path.parent_path(),L".zip"),sources,j,tmp);
    }
    j.status(L"正在验证新压缩包…");
    auto check=inspect(tmp.path,0,j);
    require(check.items.size()==sources.size(),L"新压缩包条目数量错误，未替换原文件。");
    ExtractOptions opts;opts.test=true;extract(check,opts,j);
    mark(tmp.path,zone(a.path));
    orig.close();j.check();
    WIN32_FILE_ATTRIBUTE_DATA cur{};
    require(GetFileAttributesExW(a.path.c_str(),GetFileExInfoStandard,&cur)&&number(cur.ftLastWriteTime)==a.stamp&&
        ((U64(cur.nFileSizeHigh)<<32)|cur.nFileSizeLow)==a.bytes,L"压缩包已变动，未替换原文件。");
    if(!MoveFileExW(tmp.path.c_str(),a.path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        fail(L"无法替换压缩包，原件仍保留。\n"+winerr());
    tmp.path.clear();
}
} // namespace zip
