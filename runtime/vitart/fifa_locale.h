#pragma once
#include "fifa_bh.h"
#include <cctype>
#include <string_view>
namespace fifa_locale {
inline std::string trim(std::string s){
    size_t a=s.find_first_not_of(" \t\r\n"),b=s.find_last_not_of(" \t\r\n");
    return a==std::string::npos?std::string{}:s.substr(a,b-a+1);
}
inline std::string upper(std::string s){for(auto&c:s)c=char(std::toupper((unsigned char)c));return s;}
inline void putle(uint8_t*p,uint32_t n){p[0]=n;p[1]=n>>8;p[2]=n>>16;p[3]=n>>24;}
struct Repair { std::vector<uint8_t> toc,extra; uint64_t orig=0; };
inline bool repair(const std::string& path,Repair& out){
    using namespace fifa_bh;
    out={};
    std::ifstream f(path,std::ios::binary|std::ios::ate);
    if(!f)return false;
    auto end=f.tellg();if(end<16||end>64*1024*1024)return false;
    size_t len=size_t(end);f.seekg(0);
    uint8_t h[16];if(!f.read((char*)h,16)||memcmp(h,"BIG4",4)||le32(h+4)!=len)return false;
    uint32_t count=be32(h+8),tocEnd=be32(h+12);
    if(tocEnd<16||tocEnd>len||tocEnd>1024*1024||count>4096)return false;
    std::vector<uint8_t> toc(tocEnd);f.seekg(0);
    if(!f.read((char*)toc.data(),toc.size()))return false;
    size_t p=16,entry=0;uint32_t off=0,n=0;bool db=false,meta=false;
    for(uint32_t i=0;i<count;i++){
        if(p+8>=toc.size())return false;
        uint32_t a=be32(toc.data()+p),sz=be32(toc.data()+p+4);
        if(a<tocEnd||uint64_t(a)+sz>len)return false;
        auto z=std::find(toc.begin()+p+8,toc.end(),uint8_t(0));
        if(z==toc.end())return false;
        std::string name((char*)toc.data()+p+8,size_t(z-(toc.begin()+p+8)));
        if(name=="locale.ini"){if(entry)return false;entry=p;off=a;n=sz;}
        if(name=="data/loc/eng_us.db"&&sz)db=true;
        if(name=="data/loc/eng_us-meta.xml"&&sz)meta=true;
        p=size_t(z-toc.begin())+1;
    }
    if(!entry||!db||!meta||!n||n>1024*1024)return false;
    std::string ini(n,'\0');f.seekg(off);if(!f.read(ini.data(),n)||ini.find('\0')!=std::string::npos)return false;
    // Scope to the LOCALE section. Keep all existing values and line endings.
    size_t line=0,insert=std::string::npos,replace=std::string::npos,replaceEnd=0;
    bool inLocale=false;
    while(line<ini.size()){
        size_t stop=ini.find('\n',line),next=stop==std::string::npos?ini.size():stop+1;
        std::string t=trim(ini.substr(line,next-line));
        if(!t.empty()&&t[0]=='['){
            inLocale=upper(t)=="[LOCALE]";
            if(inLocale)insert=next;
        }else if(inLocale){
            size_t eq=t.find('=');
            if(eq!=std::string::npos&&upper(trim(t.substr(0,eq)))=="DEFAULT_LANGUAGE"){
                if(!trim(t.substr(eq+1)).empty())return false;
                replace=line;replaceEnd=next;
            }
        }
        line=next;
    }
    if(insert==std::string::npos)return false;
    const std::string value="DEFAULT_LANGUAGE = eng,us\r\n";
    if(replace!=std::string::npos)ini.replace(replace,replaceEnd-replace,value);
    else ini.insert(insert,value);
    // Keep original file data intact; append corrected INI on a 64-byte boundary,
    // update its TOC entry, and expose the new virtual length.
    size_t aligned=(len+63)&~size_t(63);
    out.orig=len;out.extra.resize(aligned-len,0);
    out.extra.insert(out.extra.end(),ini.begin(),ini.end());
    putbe(toc.data()+entry,uint32_t(aligned));putbe(toc.data()+entry+4,uint32_t(ini.size()));
    putle(toc.data()+4,uint32_t(len+out.extra.size()));
    out.toc=std::move(toc);return true;
}
}