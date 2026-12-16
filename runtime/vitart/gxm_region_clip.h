#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
namespace gxmclip {
struct Rect {uint32_t x,y,w,h;};
struct Region {uint32_t mode=0,x0=0,y0=0,x1=0,y1=0;};
struct Rects {std::array<Rect,4> a{};unsigned n=0;};
inline Rects rectangles(const Region& r,uint32_t gw,uint32_t gh,uint32_t hw,uint32_t hh) {
 Rects out;
 if(!gw||!gh||!hw||!hh||r.mode==0x40000000u)return out;
 auto push=[&](uint32_t x,uint32_t y,uint32_t w,uint32_t h){if(w&&h)out.a[out.n++]={x,y,w,h};};
 if(r.mode!=0x80000000u&&r.mode!=0xc0000000u){push(0,0,hw,hh);return out;}
 // GXM regions are expressed in 32x32 tiles; coordinates are inclusive.
 // Match reference renderer: align the minimum down and maximum up, then
 // use a half-open rectangle in Vulkan. Saturate to the guest target.
 auto low=[](uint32_t p,uint32_t lim){return std::min(p&~31u,lim);};
 auto high=[](uint32_t p,uint32_t lim){return uint32_t(std::min<uint64_t>((uint64_t(p)+31u)&~uint64_t(31),uint64_t(lim)));};
 auto scale=[](uint32_t p,uint32_t guest,uint32_t host){return uint32_t(uint64_t(p)*host/guest);};
 uint32_t x0=scale(low(r.x0,gw),gw,hw),y0=scale(low(r.y0,gh),gh,hh);
 uint32_t x1=scale(high(r.x1,gw),gw,hw),y1=scale(high(r.y1,gh),gh,hh);
 if(r.x0>r.x1||r.y0>r.y1||x1<=x0||y1<=y0){if(r.mode==0xc0000000u)push(0,0,hw,hh);return out;}
 if(r.mode==0x80000000u){push(x0,y0,x1-x0,y1-y0);return out;}
 // Exclude the rectangle: four disjoint scissors avoid repeated blending.
 push(0,0,hw,y0);push(0,y1,hw,hh-y1);push(0,y0,x0,y1-y0);push(x1,y0,hw-x1,y1-y0);
 return out;
}
}