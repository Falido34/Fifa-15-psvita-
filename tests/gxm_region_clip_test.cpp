#include "../runtime/vitart/gxm_region_clip.h"
#include <cassert>
#include <cstdio>
#include <vector>
int main(){
 using namespace gxmclip;
 unsigned cases=0;
 for(unsigned scale: {1u,2u,3u})for(uint32_t mode:{0u,0x40000000u,0x80000000u,0xc0000000u}){
  for(auto r: {Region{mode,32,32,95,63},Region{mode,0,0,127,95},Region{mode,120,90,255,255},Region{mode,70,70,10,10}}){
   uint32_t w=128*scale,h=96*scale;auto rs=rectangles(r,128,96,w,h);
   std::vector<unsigned char> a(w*h);
   for(unsigned i=0;i<rs.n;i++){auto q=rs.a[i];assert(q.x+q.w<=w&&q.y+q.h<=h);for(unsigned y=q.y;y<q.y+q.h;y++)for(unsigned x=q.x;x<q.x+q.w;x++)assert(++a[y*w+x]==1);}
   uint32_t lo_x=std::min(r.x0&~31u,128u)*scale,lo_y=std::min(r.y0&~31u,96u)*scale;
   uint32_t hi_x=std::min((r.x1+31)&~31u,128u)*scale,hi_y=std::min((r.y1+31)&~31u,96u)*scale;
   for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
    bool inside=r.x0<=r.x1&&r.y0<=r.y1&&x>=lo_x&&x<hi_x&&y>=lo_y&&y<hi_y;
    assert(bool(a[y*w+x])==(mode==0||(mode==0x80000000u&&inside)||(mode==0xc0000000u&&!inside)));
   }
   cases++;
  }
 }
 puts("GXM region clip coverage: 48/48 PASS (1x, 2x, 3x, all four modes, non-overlapping scissors)");
}