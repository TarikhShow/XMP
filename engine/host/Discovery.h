// MTA ASE master v0/v2 and EYE2 discovery wire formats.
// Adapted from pinned mtasa-blue CRemoteMasterServer/CQueryReceiver (GPL-3.0).
// Read-only discovery; multiplayer connections still use the original MTA engine.
#pragma once
#include "ServerBook.h"
#include <cstdint>
#include <stdexcept>
#include <set>
namespace XmpDiscovery {
struct Server {
 XmpDesktop::Endpoint endpoint;std::string name,mode,map,version;
 int players=-1,capacity=-1,ping=-1;bool password=false,passwordKnown=false,responding=true;bool details=false;
};
struct Reader {
 const std::vector<unsigned char>& data;size_t p=0,end;bool network=true;
 explicit Reader(const std::vector<unsigned char>& d,bool net=true):data(d),end(d.size()),network(net){}
 unsigned number(unsigned n){if(n>4||p+n>end)throw std::runtime_error("Truncated ASE response");unsigned v=0;for(unsigned i=0;i<n;++i){auto byte=unsigned(data[p++]);if(network)v=(v<<8)|byte;else v|=byte<<(i*8);}return v;}
 std::string text(bool eye=false){unsigned n=number(1);if(eye){if(!n)throw std::runtime_error("Invalid EYE2 string");--n;}if(p+n>end)throw std::runtime_error("Truncated ASE text");std::string s(data.begin()+p,data.begin()+p+n);p+=n;return s;}
};
inline std::string Clean(std::string s){auto zero=s.find('\0');if(zero!=std::string::npos)s.resize(zero);std::string out;for(size_t i=0;i<s.size();++i){if(s[i]=='#'&&i+6<s.size()&&s.substr(i+1,6).find_first_not_of("0123456789abcdefABCDEF")==std::string::npos){i+=6;continue;}if(static_cast<unsigned char>(s[i])>=32&&s[i]!=127)out+=s[i];}return out;}
inline std::string Address(Reader& r){std::string ip;for(unsigned i=0;i<4;++i){if(i)ip+='.';ip+=std::to_string(r.number(1));}return ip;}
inline std::vector<Server> Master(const std::vector<unsigned char>& data){
 Reader r(data);unsigned count=r.number(2),flags=0,version=0;
 if(!count){version=r.number(2);if(version!=2)throw std::runtime_error("Unsupported master format");flags=r.number(4);r.number(4);count=r.number(4);if(data.size()<20)throw std::runtime_error("Truncated master");Reader eof(data);eof.p=data.size()-4;if(eof.number(4)!=0x12345679)throw std::runtime_error("Invalid master trailer");r.end=data.size()-4;}
 if(count>20000)throw std::runtime_error("Master safety limit exceeded");
 std::vector<Server> result;std::set<std::string> seen;
 for(unsigned i=0;i<count;++i){Server s;size_t next=0,limit=r.end;
  if(version){unsigned bytes=r.number(2);if(bytes<8||bytes-2>r.end-r.p)throw std::runtime_error("Invalid server record");next=r.p+bytes-2;r.end=next;}
  if(version){auto ip=r.number(4);for(unsigned b=0;b<4;++b){if(b)s.endpoint.host+='.';s.endpoint.host+=std::to_string((ip>>(8*b))&255);}}else s.endpoint.host=Address(r);unsigned port=r.number(2);if(!version){if(port<=123)throw std::runtime_error("Invalid query port");port-=123;}if(!port)throw std::runtime_error("Invalid game port");s.endpoint.port=static_cast<unsigned short>(port);
  if(flags&4)s.players=int(r.number(2));if(flags&8)s.capacity=int(r.number(2));
  if(flags&16)r.text();if(flags&32)s.name=Clean(r.text());if(flags&64)s.mode=Clean(r.text());if(flags&128)s.map=Clean(r.text());if(flags&256)s.version=Clean(r.text());if(flags&512){s.password=r.number(1)!=0;s.passwordKnown=true;}if(flags&1024)r.number(1);
  if(flags&2048){unsigned n=r.number(2);for(unsigned j=0;j<n;++j)r.text();}
  if(flags&4096)s.responding=r.number(1)==0;
  if(flags&8192){unsigned restriction=r.number(4);if(restriction&4)s.players=-1;if(restriction&8)s.capacity=-1;if(restriction&32)s.name.clear();if(restriction&64)s.mode.clear();if(restriction&128)s.map.clear();if(restriction&256)s.version.clear();if(restriction&512)s.passwordKnown=false;if(restriction&0x2000)s.responding=false;}
  s.details=!s.name.empty();if(version){r.p=next;r.end=limit;}
  if(seen.insert(s.endpoint.text()).second&&s.responding)result.push_back(s);
 }
 return result;
}
inline Server Eye(const std::vector<unsigned char>& data,const XmpDesktop::Endpoint& endpoint,int elapsed){
 Reader r(data,false);if(r.number(4)!=0x32455945)throw std::runtime_error("Invalid EYE2 header");Server s;s.endpoint=endpoint;r.text(true);r.text(true);s.name=Clean(r.text(true));s.mode=Clean(r.text(true));auto map=r.text(true);s.map=Clean(map);s.version=Clean(r.text(true));s.password=r.number(1)!=0;s.passwordKnown=true;r.number(1);s.players=int(r.number(1));s.capacity=int(r.number(1));
 auto n=map.find('\0');if(n!=std::string::npos){auto counts=map.substr(n+1);auto slash=counts.find('/');if(slash!=std::string::npos){try{int a=std::stoi(counts.substr(0,slash)),b=std::stoi(counts.substr(slash+1));if(a>=0&&a<=65535&&b>=0&&b<=65535){s.players=a;s.capacity=b;}}catch(...){}}}
 s.ping=std::max(0,elapsed);s.details=true;return s;
}
inline std::vector<unsigned> Filter(const std::vector<Server>& rows,std::string search,int mode,int sort,const XmpDesktop::Book& saved){
 for(char& c:search)if(c>='A'&&c<='Z')c+=32;
 std::vector<unsigned> out;for(unsigned i=0;i<rows.size();++i){const auto& s=rows[i];bool favorite=false,recent=false;for(const auto& b:saved.rows)if(b.endpoint.text()==s.endpoint.text()){favorite=b.favorite;recent=b.recent;break;}
  if((mode==1&&!favorite)||(mode==2&&!recent)||(mode==3&&s.players<=0)||(mode==4&&(s.capacity<0||s.players<0||s.players>=s.capacity))||(mode==5&&(!s.passwordKnown||s.password)))continue;
  auto hay=s.name+' '+s.mode+' '+s.map+' '+s.endpoint.text();for(char& c:hay)if(c>='A'&&c<='Z')c+=32;if(hay.find(search)==std::string::npos)continue;out.push_back(i);
 }
 std::stable_sort(out.begin(),out.end(),[&](unsigned a,unsigned b){const auto& x=rows[a];const auto& y=rows[b];if(sort==1&&x.players!=y.players)return x.players>y.players;if(sort==2&&x.ping!=y.ping)return (x.ping<0?100000:x.ping)<(y.ping<0?100000:y.ping);return x.name==y.name?x.endpoint.text()<y.endpoint.text():x.name<y.name;});return out;
}
}
