// SYNTHETIC protocol regression fixtures; never live/game evidence.
#include "../host/Discovery.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace XmpDiscovery;
 auto rows=Master({1,0,1,2,3,4,110,86});assert(rows.size()==1&&rows[0].endpoint.text()=="1.2.3.4:22003"&&rows[0].players==-1);
 bool rejected=false;try{Master({1,0,1});}catch(...){rejected=true;}assert(rejected);
 std::vector<unsigned char> eye={'E','Y','E','2'};auto text=[&](std::string value){eye.push_back(static_cast<unsigned char>(value.size()+1));eye.insert(eye.end(),value.begin(),value.end());};text("mta");text("22003");text("#abcdefReal server");text("race");text("map");text("1.6");eye.insert(eye.end(),{1,0,7,32});auto server=Eye(eye,rows[0].endpoint,42);assert(server.name=="Real server"&&server.players==7&&server.ping==42&&server.password);
 for(size_t i=0;i<eye.size();++i){bool failed=false;try{Eye({eye.begin(),eye.begin()+i},rows[0].endpoint,0);}catch(...){failed=true;}assert(failed);}
 XmpDesktop::Book saved;saved.save(server.endpoint,true,true);rows.push_back(server);assert(Filter(rows,"race",1,1,saved).size()==1);assert(Filter(rows,"missing",0,1,saved).empty());assert(Filter(rows,"",5,1,saved).size()==1);
 auto bad=eye;bad[4]=255;rejected=false;try{Eye(bad,server.endpoint,5);}catch(...){rejected=true;}assert(rejected);
 std::cout<<"PASS synthetic ASE bounds, values, colors, filters; NOT live/game evidence\n";
}
