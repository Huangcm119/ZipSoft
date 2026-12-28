#include "engine.hpp"
#include <fstream>
#include <iostream>
using namespace zip;
void expect(bool v,W msg){if(!v)fail(msg);}
std::string read(const Path& p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int wmain(int argc,wchar_t** argv){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    SetConsoleOutputCP(CP_UTF8);
    try{
        const auto dir=fs::temp_directory_path()/(L"ZipSoftCheck-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
        expect(fs::create_directory(dir),L"cannot create independent test directory");
        struct Scratch {
            Path path;
            ~Scratch(){std::error_code error;fs::remove_all(path,error);}
        } scratch{dir};
        fs::create_directories(dir/L"输入"/L"资料");
        W fname=L"资料\\中文 空格.txt";
        auto text=dir/L"输入"/fname;
        std::ofstream(text)<<"hello zip";
        auto data=dir/L"输入"/"data.bin";
        std::ofstream(data,std::ios::binary)<<std::string(1300000,'X');
        std::ofstream(dir/L"add.txt")<<"new file";
        for(int i=0;i<5;++i){
            Job j;Pack p;
            p.sources={text.parent_path(),data};
            if(i==1||i>=3)p.format=L"7z";
            if(i==2||i==3)j.password=L"TestOnly783";
            if(i==4){p.volume=1048576;p.level=0;}
            p.path=dir/(std::to_wstring(i)+L"."+p.format);
            auto file=create(p,j);
            std::cout<<"Created "<<i<<std::endl;
            auto arc=inspect(file,0,j);
            expect(arc.items.size()==3,L"item count");
            ExtractOptions o;o.dest=dir/std::to_wstring(i);
            auto r=extract(arc,o,j);
            expect(r.files==2&&read(o.dest/fname)=="hello zip"&&read(o.dest/"data.bin")==read(data),L"verify content");
            if(i==2||i==3){
                Job wrong;wrong.password=L"WrongFixture";bool caught=false;
                try{o.test=true;extract(arc,o,wrong);}catch(Failure&){caught=true;}
                expect(caught,L"wrong password accepted");
            }
            if(!i){
                auto legacy=inspect(file,936,j);
                expect(legacy.items.size()==3,L"code page");
                ExtractOptions limited;limited.dest=dir/L"limited";limited.limit=3;
                bool stopped=false;
                try{extract(arc,limited,j);}catch(const Failure&){stopped=true;}
                expect(stopped&&!fs::exists(limited.dest/fname),L"output size limit");
                extract(arc,o,j);expect(read(o.dest/L"资料\\中文 空格 (2).txt")=="hello zip",L"conflict");
                Change c;c.add={dir/L"add.txt"};c.from=fname;c.to=L"资料\\renamed.txt";
                for(unsigned k=0;k<arc.items.size();++k)if(arc.items[k].name==L"data.bin")c.remove.push_back(k);
                auto before=read(file);
                Job cancelled;cancelled.cancel=true;bool aborted=false;
                try{edit(arc,c,cancelled);}catch(Failure&){aborted=true;}
                expect(aborted&&before==read(file),L"cancel preserves original");
                edit(arc,c,j);
                arc=inspect(file,0,j);o.dest=dir/"edited";extract(arc,o,j);
                expect(read(o.dest/L"资料\\renamed.txt")=="hello zip"&&read(o.dest/L"add.txt")=="new file"&&!fs::exists(o.dest/L"data.bin"),L"zip update");
            }
            std::cout<<"verified "<<i<<std::endl;
        }
        for(auto bad:{L"..\\x",L"\\abc",L"dir\\file:stream",L"COM1.exe",L"a\\LPT2",L"a \\x",L"x\\..\\x",L"C:\\dir"}) expect(!safeName(bad),L"bad path");
        for(int i=1;i<argc;++i){
            Job j;Path f=argv[i];
            std::cout<<"Fixture: "<<f.filename().string()<<std::endl;
            auto a=inspect(f,0,j);
            ExtractOptions o;o.test=true;extract(a,o,j);
            if(f.filename()==L"large.zip"){
                expect(a.items.size()==1&&a.items[0].size==4296015872ULL,L"ZIP64 size");
                std::cout<<"verified ZIP64 stream"<<std::endl;continue;
            }
            if(a.format==L"tar"&&f.filename().wstring().starts_with(L"others.")){
                auto cn=inspect(f,936,j);
                expect(std::any_of(cn.items.begin(),cn.items.end(),[](const Entry& e){
                    return e.name.ends_with(L"中文 空格.txt");}),L"CP936 TAR");
            }
            o.test=false;o.smart=true;o.dest=dir/("external-"+std::to_string(i));
            auto r=extract(a,o,j);
            std::cout<<"verified entries="<<a.items.size()<<" files="<<r.files<<" skipped="<<r.skipped<<std::endl;
        }
        std::cout<<"PASS"<<std::endl;
        CoUninitialize();return 0;
    }catch(const Failure& e){std::wcerr<<L"ERROR "<<e.message<<std::endl;OutputDebugStringW(e.message.c_str());return 2;}
    catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 3;}
}
