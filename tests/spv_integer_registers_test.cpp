#include "spv_integer_registers.h"
#include <filesystem>
#include <fstream>
#include <iostream>
int main(int argc,char**argv){namespace fs=std::filesystem;fs::create_directories(argv[2]);unsigned changed=0,total=0;for(auto &e:fs::directory_iterator(argv[1])){if(e.path().extension()!=".spv")continue;std::ifstream in(e.path(),std::ios::binary|std::ios::ate);size_t n=in.tellg();std::vector<uint32_t> a(n/4);in.seekg(0);in.read((char*)a.data(),n);auto b=vt::spv_integer_registers(a.data(),a.size());++total;if(b.empty())continue;std::ofstream o(fs::path(argv[2])/e.path().filename(),std::ios::binary);o.write((char*)b.data(),b.size()*4);++changed;}std::cout<<changed<<" transformed / "<<total<<" shaders\n";}