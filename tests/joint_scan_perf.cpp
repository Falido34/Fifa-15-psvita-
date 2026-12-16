#include "../runtime/vitart/joint_scan.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>
#include <cstddef>
volatile unsigned sink;
int main(){
 std::mt19937 rng(184);unsigned cases=0;
 for(unsigned stride:{4,7,12,20,24,32,48,64})for(unsigned n:{1,3,4,5,17,99,511,3000})for(unsigned comps:{1,2,3,4}){
  std::vector<uint8_t>b(size_t(n)*stride+4);for(auto &v:b)v=rng()%228;
  assert(gxmperf::joint_max_u8(b.data()+1,stride,n,comps)==gxmperf::joint_max_u8_scalar(b.data()+1,stride,n,comps));cases++;
 }
 printf("exact comparisons: %u/%u\n",cases,cases);
 std::vector<uint8_t>b(5000*32);for(auto &v:b)v=rng()%228;
 auto bench=[&](bool fast){auto t=std::chrono::steady_clock::now();for(unsigned i=0;i<20000;i++){
  const auto* p=b.data()+(i&3);
  sink=fast?gxmperf::joint_max_u8(p,32,4999,4):gxmperf::joint_max_u8_scalar(p,32,4999,4);
 }return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();};
 for(int i=0;i<3;i++){double a=bench(false),b=bench(true);printf("scalar %.3f ms NEON %.3f ms speedup %.2fx\n",a,b,a/b);}
}