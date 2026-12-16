#include "../runtime/vitart/index_range.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>
volatile unsigned result;
template<class T> void check(unsigned& cases){
 std::mt19937 rng(397);
 for(bool restart:{false,true})for(unsigned n:{0,1,3,4,7,8,9,15,16,17,31,67,257,1024,5001})for(unsigned pattern=0;pattern<8;++pattern){
  std::vector<T>a(n+1);
  for(auto&x:a)x=pattern==0?std::numeric_limits<T>::max():pattern==1?0:pattern==2?T(1):T(rng());
  if(pattern>=3&&n)a[rng()%n]=std::numeric_limits<T>::max();
  auto p=gxmperf::index_scalar(a.data()+1,n,restart),q=gxmperf::index_range(a.data()+1,n,restart);
  assert(p.lo==q.lo&&p.hi==q.hi&&p.restarts==q.restarts);cases++;
 }
 std::vector<T>a(60000);for(auto &x:a)x=rng()%6000;
 auto bench=[&](bool fast){auto t=std::chrono::steady_clock::now();for(unsigned i=0;i<6000;++i){
  auto r=fast?gxmperf::index_range(a.data()+(i&3),59000,true):gxmperf::index_scalar(a.data()+(i&3),59000,true);
  result=r.lo+r.hi+r.restarts;
 }return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();};
 auto a0=bench(false),a1=bench(true);printf("U%zu scalar %.2f NEON %.2f ms speedup %.2fx\n",sizeof(T)*8,a0,a1,a0/a1);
}
int main(){unsigned n=0;check<uint16_t>(n);check<uint32_t>(n);printf("%u/%u exact range tests\n",n,n);}