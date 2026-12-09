// On-demand Windows discovery. HTTPS WinHTTP + original MTA ASE 'r' queries.
// No game files, embedded browser, periodic refresh or replacement game transport.
#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <winhttp.h>
#include <map>
#include <atomic>
#include <thread>
#include <mutex>
#include "Discovery.h"
#pragma comment(lib,"winhttp.lib")
#pragma comment(lib,"ws2_32.lib")
namespace XmpDiscovery {
struct HttpHandle {HINTERNET h=nullptr;explicit HttpHandle(HINTERNET v):h(v){}~HttpHandle(){if(h)WinHttpCloseHandle(h);}operator HINTERNET()const{return h;}};
inline std::vector<unsigned char> DownloadMaster(){
 HttpHandle session(WinHttpOpen(L"XMP-Native/0.16 MTA-compatible",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0));if(!session.h)throw std::runtime_error("HTTP unavailable");
 WinHttpSetTimeouts(session,5000,5000,5000,5000);
 HttpHandle connection(WinHttpConnect(session,L"master.multitheftauto.com",INTERNET_DEFAULT_HTTPS_PORT,0));if(!connection.h)throw std::runtime_error("Master connection unavailable");
 HttpHandle request(WinHttpOpenRequest(connection,L"GET",L"/ase/mta/",nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE));if(!request.h)throw std::runtime_error("Master request unavailable");
 DWORD redirects=WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;WinHttpSetOption(request,WINHTTP_OPTION_REDIRECT_POLICY,&redirects,sizeof(redirects));
 if(!WinHttpSendRequest(request,WINHTTP_NO_ADDITIONAL_HEADERS,0,WINHTTP_NO_REQUEST_DATA,0,0,0)||!WinHttpReceiveResponse(request,nullptr))throw std::runtime_error("Master unreachable; check network or proxy and retry");
 DWORD status=0,size=sizeof(status);WinHttpQueryHeaders(request,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,WINHTTP_HEADER_NAME_BY_INDEX,&status,&size,WINHTTP_NO_HEADER_INDEX);if(status!=200)throw std::runtime_error("Master HTTP status "+std::to_string(status));
 std::vector<unsigned char> data;unsigned char buffer[32768];DWORD read=0;auto start=GetTickCount64();
 do{if(!WinHttpReadData(request,buffer,sizeof(buffer),&read))throw std::runtime_error("Master transfer interrupted");if(data.size()+read>8*1024*1024||GetTickCount64()-start>15000)throw std::runtime_error("Master response exceeded safety limit");data.insert(data.end(),buffer,buffer+read);}while(read);
 return data;
}
class Browser {
 std::thread thread;std::mutex mutex;std::vector<Server> result;std::string detail;HWND target=nullptr;
 std::atomic<bool> cancel{false},active{false};
 void Publish(const std::vector<Server>& rows,const std::string& message){std::lock_guard<std::mutex> lock(mutex);result=rows;detail=message;PostMessageW(target,WM_APP+8,0,0);}
public:
 ~Browser(){Stop();}
 bool Busy()const{return active.load();}
 void Stop(){cancel=true;if(thread.joinable())thread.join();}
 void Read(std::vector<Server>& rows,std::string& message){std::lock_guard<std::mutex> lock(mutex);rows=result;message=detail;}
 void Inspect(HWND window,std::vector<Server> rows,unsigned index){
  if(index>=rows.size()||active.exchange(true))return;if(thread.joinable())thread.join();cancel=false;target=window;
  thread=std::thread([this,rows=std::move(rows),index]()mutable{
   WSADATA wsa{};if(WSAStartup(MAKEWORD(2,2),&wsa)!=0){active=false;return;}
   SOCKET s=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);bool replied=false;
   if(s!=INVALID_SOCKET){DWORD timeout=2000;setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,reinterpret_cast<const char*>(&timeout),sizeof(timeout));addrinfo hints{},*resolved=nullptr;hints.ai_family=AF_INET;hints.ai_socktype=SOCK_DGRAM;
    auto& row=rows[index];if(row.endpoint.port<=65412&&getaddrinfo(row.endpoint.host.c_str(),nullptr,&hints,&resolved)==0){auto destination=*reinterpret_cast<sockaddr_in*>(resolved->ai_addr);destination.sin_port=htons(static_cast<unsigned short>(row.endpoint.port+123));freeaddrinfo(resolved);auto start=GetTickCount64();
     if(sendto(s,"r",1,0,reinterpret_cast<sockaddr*>(&destination),sizeof(destination))==1){unsigned char bytes[4096];sockaddr_in peer{};int length=sizeof(peer);auto n=recvfrom(s,reinterpret_cast<char*>(bytes),sizeof(bytes),0,reinterpret_cast<sockaddr*>(&peer),&length);if(n>0&&peer.sin_addr.s_addr==destination.sin_addr.s_addr&&peer.sin_port==destination.sin_port){try{row=Eye(std::vector<unsigned char>(bytes,bytes+n),row.endpoint,int(GetTickCount64()-start));replied=true;}catch(...){}}}
    }closesocket(s);
   }WSACleanup();Publish(rows,replied?"Selected server replied; values measured from ASE":"Selected server did not reply; previous values unchanged");active=false;PostMessageW(target,WM_APP+8,0,0);
  });
 }
 void Refresh(HWND window){if(active.exchange(true))return;if(thread.joinable())thread.join();cancel=false;target=window;
  thread=std::thread([this]{std::vector<Server> rows;try{
   rows=Master(DownloadMaster());Publish(rows,"Master list received; querying server details");
   WSADATA wsa{};if(WSAStartup(MAKEWORD(2,2),&wsa)!=0)throw std::runtime_error("UDP unavailable");
   SOCKET socketHandle=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);if(socketHandle==INVALID_SOCKET){WSACleanup();throw std::runtime_error("UDP socket unavailable");}
   u_long nonblocking=1;ioctlsocket(socketHandle,FIONBIO,&nonblocking);
   struct Pending{unsigned index;ULONGLONG sent;};std::map<std::pair<unsigned long,unsigned short>,Pending> pending;
   size_t next=0;unsigned answered=0;auto start=GetTickCount64(),lastSend=start-40,lastPublish=start;
   while(!cancel&&GetTickCount64()-start<45000&&(next<rows.size()||!pending.empty())){
    auto now=GetTickCount64();if(next<rows.size()&&now-lastSend>=40&&pending.size()<96){auto& row=rows[next];sockaddr_in address{};address.sin_family=AF_INET;address.sin_port=htons(static_cast<unsigned short>(row.endpoint.port+123));
     if(row.endpoint.port<=65412&&inet_pton(AF_INET,row.endpoint.host.c_str(),&address.sin_addr)==1){auto v=ntohl(address.sin_addr.s_addr);unsigned a=v>>24,b=(v>>16)&255;
      // A master response must not redirect background traffic into private/LAN space.
      if(a&&a!=10&&a!=127&&a<224&&!(a==169&&b==254)&&!(a==172&&b>=16&&b<=31)&&!(a==192&&b==168)&&!(a==100&&b>=64&&b<=127)){
       if(sendto(socketHandle,"r",1,0,reinterpret_cast<sockaddr*>(&address),sizeof(address))==1)pending[{address.sin_addr.s_addr,address.sin_port}]={static_cast<unsigned>(next),now};
      }
     }++next;lastSend=now;
    }
    for(unsigned n=0;n<64;++n){unsigned char buf[4096];sockaddr_in peer{};int bytes=sizeof(peer);int size=recvfrom(socketHandle,reinterpret_cast<char*>(buf),sizeof(buf),0,reinterpret_cast<sockaddr*>(&peer),&bytes);if(size<0)break;
     auto at=pending.find({peer.sin_addr.s_addr,peer.sin_port});if(at==pending.end())continue;
     try{auto value=Eye(std::vector<unsigned char>(buf,buf+size),rows[at->second.index].endpoint,int(now-at->second.sent));rows[at->second.index]=value;++answered;pending.erase(at);}catch(...){}
    }
    for(auto it=pending.begin();it!=pending.end();)if(now-it->second.sent>2500)it=pending.erase(it);else ++it;
    if(now-lastPublish>=750){Publish(rows,"Querying servers: "+std::to_string(next)+" / "+std::to_string(rows.size())+"; replies "+std::to_string(answered));lastPublish=now;}
    Sleep(15);
   }
   closesocket(socketHandle);WSACleanup();Publish(rows,cancel?"Discovery paused; refresh to update":"Discovery complete; unavailable values are not estimated");
  }catch(const std::exception& e){Publish(rows,e.what());}active=false;PostMessageW(target,WM_APP+8,0,0);});
 }
 void Pause(){cancel=true;}
};
}
