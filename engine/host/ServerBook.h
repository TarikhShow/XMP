// Local user-entered destinations. Never a fabricated master list. GPL-3.0-only.
#pragma once
#include <string>
#include <vector>
#include <algorithm>
namespace XmpDesktop {
struct Endpoint {std::string host;unsigned short port=22003;std::string text()const{return host+":"+std::to_string(port);} };
inline bool Parse(std::string text,Endpoint& out){
 if(text.compare(0,8,"mtasa://")==0)text.erase(0,8);
 if(text.empty()||text.size()>260)return false;
 auto colon=text.find(':');if(colon!=std::string::npos&&text.find(':',colon+1)!=std::string::npos)return false;
 std::string host=text.substr(0,colon);unsigned port=22003;
 if(host.empty()||host.size()>253||host.front()=='.'||host.front()=='-'||host.back()=='.'||host.back()=='-')return false;
 unsigned label=0;char previous=0;
 for(char& c:host){if(c>='A'&&c<='Z')c=char(c-'A'+'a');if(c=='.'){if(!label||previous=='-')return false;label=0;}else{if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-')||(!label&&c=='-')||++label>63)return false;}previous=c;}
 if(colon!=std::string::npos){auto digits=text.substr(colon+1);if(digits.empty()||digits.size()>5)return false;port=0;for(char c:digits){if(c<'0'||c>'9')return false;port=port*10+unsigned(c-'0');}if(!port||port>65535)return false;}
 out={host,static_cast<unsigned short>(port)};return true;
}
struct Saved {Endpoint endpoint;bool favorite=false,recent=false;};
class Book {
public:
 std::vector<Saved> rows;
 bool restore(const Endpoint& endpoint,bool favorite,bool recent){
  for(const auto& row:rows)if(row.endpoint.text()==endpoint.text())return false;
  if(rows.size()>=64)return false;
  rows.push_back({endpoint,favorite,recent});return true; // Disk already records most-recent-first order.
 }
 bool save(const Endpoint& endpoint,bool favorite,bool connected=false){
  for(size_t i=0;i<rows.size();++i)if(rows[i].endpoint.text()==endpoint.text()){auto r=rows[i];r.favorite=favorite;r.recent=r.recent||connected;if(connected){rows.erase(rows.begin()+i);rows.insert(rows.begin(),r);}else rows[i]=r;return true;}
  if(rows.size()>=64)return false;
  if(connected)rows.insert(rows.begin(),{endpoint,favorite,true});else rows.push_back({endpoint,favorite,false});return true;
 }
 std::vector<unsigned> filter(std::string search,int mode)const{
  for(char& c:search)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
  std::vector<unsigned> result;for(unsigned i=0;i<rows.size();++i){const auto& r=rows[i];if((mode==1&&!r.favorite)||(mode==2&&!r.recent))continue;if(r.endpoint.text().find(search)!=std::string::npos)result.push_back(i);}return result;
 }
};
}
