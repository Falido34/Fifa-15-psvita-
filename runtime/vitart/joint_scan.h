#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#if defined(__aarch64__)
#include <arm_neon.h>
#endif
namespace gxmperf {
inline unsigned joint_max_u8_scalar(const uint8_t* p,uint32_t stride,uint32_t n,unsigned comps){
 unsigned m=0;
 for(uint32_t i=0;i<n;++i,p+=stride)
  for(unsigned k=0;k<comps;++k)m=std::max(m,unsigned(p[k]));
 return m;
}
// Exact maximum over four U8 indices per vertex; no cache, no stale guest geometry.
inline unsigned joint_max_u8(const uint8_t* p,uint32_t stride,uint32_t n,unsigned comps){
#if defined(__aarch64__)
 if(comps==4&&stride>=4){
  uint8x16_t m=vdupq_n_u8(0);
  while(n>=4){
   uint32_t a,b,c,d;
   memcpy(&a,p,4);memcpy(&b,p+stride,4);memcpy(&c,p+size_t(stride)*2,4);memcpy(&d,p+size_t(stride)*3,4);
   uint32x4_t v=vdupq_n_u32(a);
   v=vsetq_lane_u32(b,v,1);v=vsetq_lane_u32(c,v,2);v=vsetq_lane_u32(d,v,3);
   m=vmaxq_u8(m,vreinterpretq_u8_u32(v));
   p+=size_t(stride)*4;n-=4;
  }
  return std::max(unsigned(vmaxvq_u8(m)),joint_max_u8_scalar(p,stride,n,comps));
 }
#endif
 return joint_max_u8_scalar(p,stride,n,comps);
}
}