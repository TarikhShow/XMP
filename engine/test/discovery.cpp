// SYNTHETIC protocol regression fixtures; never live/game evidence.
#include "../host/Discovery.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace XmpDiscovery;
 auto rows=Master({0,1,1,2,3,4,86,110});assert(rows.size()==1&&rows[0].endpoint.text()=="1.2.3.4:22003"&&rows[0].players==-1);
 bool rejected=false;try{Master({1,0,1});}catch(...){rejected=true;}assert(rejected);
 std::vector<unsigned char> eye={'E','Y','E','2'};auto text=[&](std::string value){eye.push_back(static_cast<unsigned char>(value.size()+1));eye.insert(eye.end(),value.begin(),value.end());};text("mta");text("22003");text("#abcdefReal server");text("race");text("map");text("1.6");eye.insert(eye.end(),{1,0,7,32});auto server=Eye(eye,rows[0].endpoint,42);assert(server.name=="Real server"&&server.players==7&&server.ping==42&&server.password);
 for(size_t i=0;i<eye.size();++i){bool failed=false;try{Eye({eye.begin(),eye.begin()+i},rows[0].endpoint,0);}catch(...){failed=true;}assert(failed);}
 // The pinned CBufferReadStream uses network byte order for the master.
 std::vector<unsigned char> v2={0,0,0,2,0,0,0,0x2c,0,0,0,1,0,0,0,1,0,14,4,3,2,1,0x55,0xf3,0,7,0,32,1,'A',0x12,0x34,0x56,0x79};
 auto extended=Master(v2);assert(extended.size()==1&&extended[0].endpoint.text()=="1.2.3.4:22003"&&extended[0].name=="A"&&extended[0].players==7);
 XmpDesktop::Book saved;saved.save(server.endpoint,true,true);rows.push_back(server);assert(Filter(rows,"race",1,1,saved).size()==1);assert(Filter(rows,"missing",0,1,saved).empty());assert(Filter(rows,"",5,1,saved).empty());rows[0].passwordKnown=true;assert(Filter(rows,"",5,1,saved).size()==1);
 auto bad=eye;bad[4]=255;rejected=false;try{Eye(bad,server.endpoint,5);}catch(...){rejected=true;}assert(rejected);
 std::cout<<"PASS synthetic ASE bounds, values, colors, filters; NOT live/game evidence\n";
}
