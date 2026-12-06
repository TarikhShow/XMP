// Bounded valid UTF-8 for native labels; never pass server markup to CEGUI.
// GPL-3.0-only.
#pragma once
#include <string>
namespace XmpNative {
inline std::string SafeText(const std::string& input) {
    std::string out;out.reserve(input.size()<256?input.size():256);
    for(std::size_t i=0;i<input.size()&&out.size()<256;) {
        const auto c=static_cast<unsigned char>(input[i]);
        if(c<128){out+=c<32||c==127||c=='['||c==']'?' ':static_cast<char>(c);++i;continue;}
        unsigned n=c>=0xc2&&c<=0xdf?2:c>=0xe0&&c<=0xef?3:c>=0xf0&&c<=0xf4?4:0;
        bool valid=n&&i+n<=input.size();
        if(valid)for(unsigned j=1;j<n;++j)if((static_cast<unsigned char>(input[i+j])&0xc0)!=0x80)valid=false;
        if(valid){auto b=static_cast<unsigned char>(input[i+1]);if((c==0xe0&&b<0xa0)||(c==0xed&&b>=0xa0)||(c==0xf0&&b<0x90)||(c==0xf4&&b>=0x90))valid=false;}
        if(!valid){out+='?';++i;continue;}
        if(out.size()+n>256)break;
        out.append(input,i,n);i+=n;
    }
    return out;
}
}
