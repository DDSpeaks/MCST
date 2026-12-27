// Test the actual exported writer with test-only Windows file/identity shims.
// The harness writes only under a newly created temporary directory.
#include <cstdint>
#include <filesystem>
#include <system_error>
#include <fstream>
#include <chrono>
#include <cassert>
#include <iostream>
using HANDLE=void*;using DWORD=std::uint32_t;using ULONGLONG=std::uint64_t;
struct FILETIME{DWORD dwLowDateTime=0,dwHighDateTime=0;};
#define __declspec(x)
#define __stdcall
constexpr DWORD ERROR_ALREADY_EXISTS=183,INVALID_FILE_ATTRIBUTES=0xffffffffu,FILE_ATTRIBUTE_DIRECTORY=16,FILE_ATTRIBUTE_REPARSE_POINT=1024,MOVEFILE_REPLACE_EXISTING=1;
static DWORD error=0;static std::uint64_t tick=1000;static bool moveFails=false;
inline DWORD GetCurrentProcessId(){return 55;}inline HANDLE GetCurrentProcess(){return nullptr;}inline DWORD GetCurrentThreadId(){return 1;}
inline bool GetProcessTimes(HANDLE,FILETIME* a,FILETIME*,FILETIME*,FILETIME*){a->dwLowDateTime=1234;return true;}
inline std::uint64_t GetTickCount64(){return tick;}
inline DWORD GetLastError(){return error;}
inline bool CreateDirectoryW(const wchar_t* name,void*){std::error_code e;auto created=std::filesystem::create_directory(name,e);if(!created)error=ERROR_ALREADY_EXISTS;return created;}
inline DWORD GetFileAttributesW(const wchar_t* name){auto p=std::filesystem::path(name);return std::filesystem::is_directory(p)?FILE_ATTRIBUTE_DIRECTORY:INVALID_FILE_ATTRIBUTES;}
inline bool DeleteFileW(const char* name){return std::filesystem::remove(name);}
inline bool MoveFileExW(const char* from,const char* to,DWORD){if(moveFails)return false;std::error_code e;std::filesystem::rename(from,to,e);return !e;}
#include "../MCST.TrackerBridgeHost/PLTelemetryWriter.inl"
int main(){
    namespace fs=std::filesystem;auto original=fs::current_path();
    const auto temp=fs::temp_directory_path()/("mcst-plt-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directory(temp));fs::current_path(temp);
    assert(MCBridge_PL_Frame(42,"TestA",1,"CHART|0|SPY|NYSE|USD|1|1")==1);
    auto chart=fs::path(plwriter::Folder)/"CHART-55-1234-42-TestA.pl2";
    auto account=fs::path(plwriter::Folder)/"ACCOUNT-55-1234-42-TestA.pl2";
    auto read=[](const auto& p){std::ifstream in(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(in),{});};
    pltelemetry::Frame f;assert(pltelemetry::Parse(read(chart),f)&&f.autoState==0);
    tick=1100;assert(MCBridge_PL_Frame(42,"TestA",1,"CHART|1|SPY|NYSE|USD|1|1")==1);
    assert(pltelemetry::Parse(read(chart),f)&&f.autoState==1&&f.tick==1100);
    moveFails=true;assert(MCBridge_PL_Frame(42,"TestA",1,"CHART|0|SPY|NYSE|USD|1|1")==-1);
    assert(pltelemetry::Parse(read(chart),f)&&f.autoState==1);moveFails=false;
    assert(MCBridge_PL_Frame(42,"../outside",1,"CHART|0|SPY|NYSE|USD|1|1")==-1);
    assert(MCBridge_PL_Frame(42,"TestA",2,"ACCOUNT|4|1|1|12345|0")==1);
    assert(!fs::exists(account));assert(MCBridge_PL_Frame(42,"TestA",3,"POSITION|1|SPY|SPY|20|435|15|1")==1);
    tick=1200;assert(MCBridge_PL_Frame(42,"TestA",4,"END|4|1|1")==1);
    assert(pltelemetry::Parse(read(account),f)&&f.accountComplete&&f.tick==1100);
    auto old=read(account);assert(MCBridge_PL_Frame(42,"TestA",2,"ACCOUNT|4|1|1|12345|0")==1);
    tick=20000;assert(MCBridge_PL_Frame(42,"TestA",4,"END|4|1|1")==-1&&read(account)==old);
    assert(MCBridge_PL_Frame(43,"TestB",4,"END|4|1|0")==-1);
    assert(MCBridge_PL_Frame(43,"TestB",2,"ACCOUNT|4|1|0|12345|0")==1);
    assert(MCBridge_PL_Frame(43,"TestB",4,"END|4|1|0")==1);
    fs::current_path(original);fs::remove_all(temp);
    std::cout<<"Actual PL writer mocked Win32: atomic replacement, isolated frames, capture tick, invalid label, timeout and failed write: PASS\n";
}
