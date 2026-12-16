#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
#if defined(__aarch64__)
#include <arm_neon.h>
#endif
namespace gxmperf {
struct IndexRange { uint32_t lo=UINT32_MAX,hi=0,restarts=0; };
template<class T> inline IndexRange index_scalar(const T* p,uint32_t n,bool restart) {
 IndexRange r;for(uint32_t i=0;i<n;i++){
  if(restart&&p[i]==std::numeric_limits<T>::max()){++r.restarts;continue;}
  r.lo=std::min(r.lo,uint32_t(p[i]));r.hi=std::max(r.hi,uint32_t(p[i]));
 }return r;
}
inline IndexRange index_range(const uint16_t*p,uint32_t n,bool restart) {
#if defined(__aarch64__)
 uint16x8_t lo=vdupq_n_u16(UINT16_MAX),hi=vdupq_n_u16(0);
 uint32_t count=0,valid=0;
 for(;n>=8;n-=8,p+=8){
  auto v=vld1q_u16(p);lo=vminq_u16(lo,v);
  if(restart){auto mask=vceqq_u16(v,vdupq_n_u16(UINT16_MAX));count+=vaddvq_u16(vshrq_n_u16(mask,15));v=vbicq_u16(v,mask);}
  hi=vmaxq_u16(hi,v);valid+=8;
 }
 auto r=index_scalar(p,n,restart);r.restarts+=count;
 if(valid>count){r.lo=std::min(r.lo,uint32_t(vminvq_u16(lo)));r.hi=std::max(r.hi,uint32_t(vmaxvq_u16(hi)));}
 return r;
#else
 return index_scalar(p,n,restart);
#endif
}
inline IndexRange index_range(const uint32_t*p,uint32_t n,bool restart) {
#if defined(__aarch64__)
 uint32x4_t lo=vdupq_n_u32(UINT32_MAX),hi=vdupq_n_u32(0);
 uint32_t count=0,valid=0;
 for(;n>=4;n-=4,p+=4){
  auto v=vld1q_u32(p);lo=vminq_u32(lo,v);
  if(restart){auto mask=vceqq_u32(v,vdupq_n_u32(UINT32_MAX));count+=vaddvq_u32(vshrq_n_u32(mask,31));v=vbicq_u32(v,mask);}
  hi=vmaxq_u32(hi,v);valid+=4;
 }
 auto r=index_scalar(p,n,restart);r.restarts+=count;
 if(valid>count){r.lo=std::min(r.lo,vminvq_u32(lo));r.hi=std::max(r.hi,vmaxvq_u32(hi));}
 return r;
#else
 return index_scalar(p,n,restart);
#endif
}
}