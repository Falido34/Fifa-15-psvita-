#pragma once
#include <cstdint>
#include <cstring>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <string>
namespace vt {
// Preserve raw USSE register words as integers in Private storage. A float
// bank can expose packed U8/F16 words to float NaN/denorm canonicalization.
// Numeric operations keep their original F32 types and instruction sequence.
inline std::vector<uint32_t> spv_integer_registers(const uint32_t* p,size_t n){
 if(n<5||p[0]!=0x07230203)return {};
 uint32_t f=0,u=0,ptr=0,next=p[3];bool frag=false;
 std::unordered_set<uint32_t> banks,bankptrs;
 std::unordered_map<uint32_t,uint32_t> pointee,length;
 for(size_t i=5;i<n;){unsigned wc=p[i]>>16,op=p[i]&65535;if(!wc||i+wc>n)return {};auto a=p+i;
  if(op==15&&wc>=3&&a[1]==4)frag=true;
  if(op==22&&wc==3&&a[2]==32)f=a[1];
  if(op==21&&wc==4&&a[2]==32&&a[3]==0)u=a[1];
  if(op==28&&wc==4)length[a[1]]=a[3];
  if(op==32&&wc==4&&a[2]==6)pointee[a[1]]=a[3];
  if(op==5&&wc>=3){const char* s=(const char*)(a+2);size_t cap=(wc-2)*4;if(std::memchr(s,0,cap)){std::string name(s);if(name=="pa"||name=="sa"||name=="temp"||name=="out"||name=="fpi")banks.insert(a[1]);}}
  i+=wc;
 }
 if(!frag||!f||!u||banks.empty())return {};
 std::vector<uint32_t> out(p,p+5);auto emit=[&](uint32_t op,std::initializer_list<uint32_t> a){out.push_back((uint32_t(a.size()+1)<<16)|op);out.insert(out.end(),a.begin(),a.end());};
 std::unordered_map<uint32_t,uint32_t> arrays;
 for(size_t i=5;i<n;){unsigned wc=p[i]>>16,op=p[i]&65535;auto a=p+i;bool done=false;
  if(op==59&&wc==5&&banks.count(a[2])&&a[3]==6){auto it=pointee.find(a[1]);if(it==pointee.end()||!length.count(it->second))return {};uint32_t len=length[it->second];
   if(!ptr){ptr=next++;emit(32,{ptr,6,u});}
   uint32_t ar=next++,ap=next++,zero=next++;emit(28,{ar,u,len});emit(32,{ap,6,ar});emit(46,{ar,zero});emit(59,{ap,a[2],6,zero});done=true;
  }else if((op==65||op==66)&&wc>=5&&banks.count(a[3])){out.insert(out.end(),a,a+wc);out[out.size()-wc+1]=ptr;bankptrs.insert(a[2]);done=true;
  }else if(op==61&&wc==4&&bankptrs.count(a[3])){if(a[1]!=f)return {};uint32_t v=next++;emit(61,{u,v,a[3]});emit(124,{f,a[2],v});done=true;
  }else if(op==62&&wc==3&&bankptrs.count(a[1])){uint32_t v=next++;emit(124,{u,v,a[2]});emit(62,{a[1],v});done=true;}
  if(!done)out.insert(out.end(),a,a+wc);i+=wc;
 }
 if(bankptrs.empty())return {};out[3]=next;return out;
}
}