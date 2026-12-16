#include "spv_vertex_input.h"
#include <fstream>
#include <iostream>
#include <string>
int main(int argc,char**argv){
 if(argc!=2)return 2;
 const std::pair<const char*,unsigned> cases[]={{"4b861f8aa65c621d",2},{"1123cfb221cde90b",5},{"fef13ceb75de229c",5}};
 for(auto [name,loc]:cases){
  std::ifstream f(std::string(argv[1])+"/"+name+".spv",std::ios::binary|std::ios::ate);if(!f)return 3;
  auto n=f.tellg();if(n<20||n%4)return 4;std::vector<uint32_t>w(size_t(n)/4);f.seekg(0);if(!f.read(reinterpret_cast<char*>(w.data()),n))return 5;
  auto m=vt::spv_vertex_inputs(w);
  if(!m.count(loc)||m.at(loc)!=vt::SpvInputClass::Float)return 6;
  if(vt::spv_guest_vertex_format(m.at(loc),0,10)!=0)return 7;
  if(vt::spv_guest_vertex_format(m.at(loc),4,10)!=4)return 8;
  std::cout<<name<<" MatrixIndex location="<<loc<<" float contract PASS\n";
 }
 if(vt::spv_guest_vertex_format(vt::SpvInputClass::Unsigned,0,10)!=10)return 9;
 if(!vt::spv_vertex_inputs({0x07230203,0,0,0,0,0}).empty())return 10;
 return 0;
}