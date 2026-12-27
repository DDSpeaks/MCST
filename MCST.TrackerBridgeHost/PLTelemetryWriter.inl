// Fixed local path. Research signal calls do not initialize the legacy Bridge or use any MC internal API.
#include "../MCST.Shared/PLTelemetry.h"
#include <fstream>
#include <filesystem>
#include <map>
#include <mutex>
namespace plwriter {
constexpr wchar_t Folder[]=L"C:\\MCExtras\\PLTelemetryTest";
struct Stage { std::vector<std::string> rows; ULONGLONG started=0; };
static std::mutex guard;
static std::map<std::pair<int,std::string>,Stage> staged;
inline std::uint64_t Birth(HANDLE proc) {
    FILETIME a{},b{},c{},d{}; if(!GetProcessTimes(proc,&a,&b,&c,&d))return 0;
    return (static_cast<std::uint64_t>(a.dwHighDateTime)<<32)|a.dwLowDateTime;
}
inline std::string Bounded(const char* p,std::size_t max){
    if(!p)return {};
    std::size_t n=0;while(n<=max&&p[n])++n;return n>max?std::string{}:std::string(p,n);
}
inline bool LocalFolder(){
    if(!CreateDirectoryW(Folder,nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return false;
    const auto a=GetFileAttributesW(Folder);return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY)&&!(a&FILE_ATTRIBUTE_REPARSE_POINT);
}
inline int Write(int app,const std::string& label,const std::string& kind,const std::vector<std::string>& rows,std::uint64_t captureTick=0){
    const auto bytes=pltelemetry::Encode(GetCurrentProcessId(),Birth(GetCurrentProcess()),captureTick?captureTick:GetTickCount64(),app,kind,label,rows);
    if(bytes.empty()||!LocalFolder())return -1;
    pltelemetry::Frame f;if(!pltelemetry::Parse(bytes,f))return -1;
    const auto name=pltelemetry::FileName(f);
    std::filesystem::path path=std::filesystem::path(Folder)/std::wstring(name.begin(),name.end());
    auto temp=path;temp+=L".tmp-"+std::to_wstring(GetCurrentThreadId());
    {std::ofstream out(temp,std::ios::binary|std::ios::trunc);out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));out.close();if(!out){DeleteFileW(temp.c_str());return -1;}}
    if(!MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING)){DeleteFileW(temp.c_str());return -1;}
    return 1;
}
}
extern "C" __declspec(dllexport) int __stdcall MCBridge_PL_Frame(int app,const char* labelRaw,int phase,const char* rowRaw){
    try{
        const auto label=plwriter::Bounded(labelRaw,40),row=plwriter::Bounded(rowRaw,1024);
        if(app<=0||!pltelemetry::Label(label)||row.empty()||row.find('\r')!=std::string::npos||row.find('\n')!=std::string::npos)return -1;
        if(phase==1)return plwriter::Write(app,label,"CHART",{row});
        std::unique_lock<std::mutex> hold(plwriter::guard,std::try_to_lock);if(!hold.owns_lock())return -2;
        const auto key=std::make_pair(app,label);
        if(phase==2){
            const auto now=GetTickCount64();
            for(auto i=plwriter::staged.begin();i!=plwriter::staged.end();){if(now-i->second.started>15000)i=plwriter::staged.erase(i);else ++i;}
            if(plwriter::staged.size()>=128&&!plwriter::staged.count(key))return -1;
            plwriter::staged[key]={{row},now};return 1;
        }
        auto it=plwriter::staged.find(key);
        if(it==plwriter::staged.end())return -1;
        if(GetTickCount64()-it->second.started>15000||it->second.rows.size()>=pltelemetry::MaxRows){plwriter::staged.erase(it);return -1;}
        it->second.rows.push_back(row);
        if(phase==3)return 1;
        auto stage=std::move(it->second);plwriter::staged.erase(it);hold.unlock();
        return phase==4?plwriter::Write(app,label,"ACCOUNT",stage.rows,stage.started):-1;
    }catch(...){return -1;}
}
