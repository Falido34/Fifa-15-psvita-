#include "../runtime/vitart/fifa_bh.h"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace fifa_bh;
namespace fs=std::filesystem;
static std::vector<uint8_t> read(const fs::path&p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
static void save(const fs::path&p,const std::vector<uint8_t>&b){std::ofstream f(p,std::ios::binary);f.write((const char*)b.data(),b.size());}
int main(int argc,char**argv){
 assert(argc==3);fs::path src=argv[1],temp=argv[2];fs::create_directories(temp);
 std::vector<uint8_t>o;std::string why;
 unsigned ok=0;
 for(int i=0;i<10;i++){std::string n="data"+std::to_string(i);assert(validate((src/(n+".bh")).string(),(src/(n+".big")).string(),o,why)==Status::unchanged);ok++;}
 const auto orig=read(src/"data0.bh");auto b=orig;
 const auto dest=temp/"test.bh";const std::string big=(src/"data0.big").string();
 for(uint32_t n:{0u,190u,192u,194u,0xffffffffu}){b=orig;putbe(b.data()+8,n);save(dest,b);assert(validate(dest.string(),big,o,why)==Status::repaired&&o==orig&&read(dest)==b);ok++;}
 b=orig;putbe(b.data()+8,194);putbe(b.data()+16,1234);save(dest,b);assert(validate(dest.string(),big,o,why)==Status::invalid&&o.empty());ok++;
 b=orig;b.pop_back();save(dest,b);assert(validate(dest.string(),big,o,why)==Status::invalid);ok++;
 b=orig;putbe(b.data()+8,194);save(dest,b);assert(validate(dest.string(),(src/"data1.big").string(),o,why)==Status::invalid);ok++;
 std::cout<<ok<<"/"<<ok<<" archive integrity tests passed\n";
}