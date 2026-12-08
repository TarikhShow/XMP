// SIMULATED parsing/filtering model, not a live server query or GTA session.
#include "../host/ServerBook.h"
#include "../host/AcceptedConnection.h"
#include <cassert>
#include <iostream>
int main(){using namespace XmpDesktop;
 XmpNative::Response ack{};ack.result=XmpNative::Result::Queued;ack.revision=9;
 assert(ConnectRevision(ack,8)==0);ack.eventCount=2;
 ack.events[0].revision=8;ack.events[0].event=XmpNative::Event::ConnectRequested;
 ack.events[1].revision=9;ack.events[1].event=XmpNative::Event::Accepted;
 assert(ConnectRevision(ack,8)==0);ack.events[1].event=XmpNative::Event::ConnectRequested;
 assert(ConnectRevision(ack,8)==9);ack.result=XmpNative::Result::InvalidState;assert(ConnectRevision(ack,8)==0);
Endpoint e;assert(Parse("mtasa://EXAMPLE.org:22003",e));assert(e.text()=="example.org:22003");
 for(auto s:{"","bad host","a:0","a:65536","a:-1","a:22x","a?password=secret","a/path","a..b","a.-b","a-.b","[::1]:22003","a:1:2"})assert(!Parse(s,e));
 assert(Parse("127.0.0.1",e));Book b;assert(b.save(e,true));assert(b.filter("127",1).size()==1);assert(b.filter("",2).empty());assert(b.save(e,true,true));assert(b.rows.size()==1&&b.filter("",2).size()==1);assert(b.save(e,false));assert(b.filter("",1).empty());assert(Parse("example.org:1234",e));assert(b.save(e,false));assert(b.filter("EXAMPLE",0).size()==1);
 Book restored;Endpoint older,newer;assert(Parse("older.example",older));assert(Parse("newer.example",newer));
 assert(restored.restore(newer,false,true));assert(restored.restore(older,true,true));assert(!restored.restore(newer,true,false));
 assert(restored.rows[0].endpoint.text()==newer.text());assert(restored.rows[1].endpoint.text()==older.text());
 assert(restored.save(older,true,true));assert(restored.rows[0].endpoint.text()==older.text());
 std::cout<<"SIMULATED destination parsing, filtering, favorite/recent semantics; no live server data\n";
}
