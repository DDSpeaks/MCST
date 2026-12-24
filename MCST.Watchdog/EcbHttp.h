#pragma once
#ifdef _WIN32
#include <winhttp.h>
#pragma comment(lib,"winhttp.lib")
namespace mcst {
struct FxInternetHandle {
    HINTERNET value=nullptr;
    explicit FxInternetHandle(HINTERNET v):value(v){}
    ~FxInternetHandle(){if(value)WinHttpCloseHandle(value);}
    FxInternetHandle(const FxInternetHandle&)=delete;
    FxInternetHandle& operator=(const FxInternetHandle&)=delete;
};
inline std::string FetchEcbXml(const wchar_t* path,const std::atomic<bool>& stopped) {
    FxInternetHandle session(WinHttpOpen(L"MCST-Watchdog ECB reference rates/1.0",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0));
    if(!session.value||!WinHttpSetTimeouts(session.value,5000,5000,5000,5000))throw std::runtime_error("WinHTTP session");
    FxInternetHandle connection(WinHttpConnect(session.value,L"www.ecb.europa.eu",INTERNET_DEFAULT_HTTPS_PORT,0));
    if(!connection.value)throw std::runtime_error("WinHTTP connection");
    FxInternetHandle request(WinHttpOpenRequest(connection.value,L"GET",path,nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE));
    if(!request.value)throw std::runtime_error("WinHTTP request");
    DWORD redirect=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    if(!WinHttpSetOption(request.value,WINHTTP_OPTION_REDIRECT_POLICY,&redirect,sizeof(redirect)))throw std::runtime_error("WinHTTP redirect policy");
    if(stopped.load()||!WinHttpSendRequest(request.value,WINHTTP_NO_ADDITIONAL_HEADERS,0,WINHTTP_NO_REQUEST_DATA,0,0,0)||
       !WinHttpReceiveResponse(request.value,nullptr))throw std::runtime_error("ECB HTTPS request");
    DWORD status=0,size=sizeof(status);
    if(!WinHttpQueryHeaders(request.value,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,WINHTTP_HEADER_NAME_BY_INDEX,&status,&size,WINHTTP_NO_HEADER_INDEX)||status!=200)
        throw std::runtime_error("ECB HTTP status");
    std::string result;char buffer[32768];DWORD count=0;
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(60);
    do {
        if(stopped.load()||std::chrono::steady_clock::now()>deadline)throw std::runtime_error("ECB download stopped or timed out");
        if(!WinHttpReadData(request.value,buffer,sizeof(buffer),&count))throw std::runtime_error("ECB read");
        if(result.size()+count>16u*1024u*1024u)throw std::runtime_error("ECB response too large");
        result.append(buffer,count);
    }while(count);
    return result;
}
}
#elif defined(MCST_ECB_WORKER_TEST)
namespace mcst {
std::string FetchEcbXml(const wchar_t* path,const std::atomic<bool>& stopped);
}
#endif
