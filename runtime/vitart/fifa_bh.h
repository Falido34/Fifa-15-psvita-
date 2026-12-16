#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <vector>
#include <string>
#include <utility>

namespace fifa_bh {
inline uint32_t be32(const uint8_t*p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];}
inline uint32_t le32(const uint8_t*p){return uint32_t(p[3])<<24|uint32_t(p[2])<<16|uint32_t(p[1])<<8|p[0];}
inline void putbe(uint8_t*p,uint32_t n){p[0]=n>>24;p[1]=n>>16;p[2]=n>>8;p[3]=n;}
enum class Status { unchanged, repaired, invalid };
// Only ViV4 index files. Repair count from actual records if the paired BIG4
// TOC independently confirms every record offset and stored size.
inline Status validate(const std::string& bh,const std::string& big,
                       std::vector<uint8_t>& overlay,std::string& why){
    overlay.clear();why.clear();
    std::ifstream f(bh,std::ios::binary|std::ios::ate);
    if(!f){why="BH indisponivel";return Status::invalid;}
    const auto end=f.tellg();
    if(end<16||end>16*1024*1024){why="tamanho BH invalido";return Status::invalid;}
    const size_t len=size_t(end);f.seekg(0);
    uint8_t h[16];if(!f.read(reinterpret_cast<char*>(h),16)){why="leitura BH incompleta";return Status::invalid;}
    if(memcmp(h,"ViV4",4)!=0)return Status::unchanged;
    const uint32_t declared=be32(h+8);
    if((len-16)%20||le32(h+4)!=len||be32(h+12)!=len){why="tamanho da tabela BH inconsistente";return Status::invalid;}
    const uint32_t count=uint32_t((len-16)/20);
    if(declared==count)return Status::unchanged;
    std::ifstream g(big,std::ios::binary|std::ios::ate);
    if(!g){why="BIG correspondente ausente";return Status::invalid;}
    const auto biglen=g.tellg();g.seekg(0);
    uint8_t b[16];
    if(biglen<16||!g.read(reinterpret_cast<char*>(b),16)||memcmp(b,"BIG4",4)||be32(b+8)!=count){
        why="contagem BIG nao confirma a tabela BH";return Status::invalid;}
    uint32_t tocEnd=be32(b+12);
    if(tocEnd<16||uint64_t(tocEnd)>uint64_t(biglen)||tocEnd>32*1024*1024){why="TOC BIG invalida";return Status::invalid;}
    std::vector<uint8_t> toc(tocEnd-16);
    if(!g.read(reinterpret_cast<char*>(toc.data()),toc.size())){why="TOC BIG incompleta";return Status::invalid;}
    std::vector<std::pair<uint32_t,uint32_t>> bigEntries,bhEntries;
    size_t p=0;
    for(uint32_t i=0;i<count;i++){
        if(p+8>=toc.size()){why="registro BIG incompleto";return Status::invalid;}
        uint32_t off=be32(toc.data()+p),n=be32(toc.data()+p+4);
        if(off<tocEnd||uint64_t(off)+n>uint64_t(biglen)){why="registro BIG fora do arquivo";return Status::invalid;}
        auto z=std::find(toc.begin()+p+8,toc.end(),uint8_t(0));
        if(z==toc.end()){why="nome BIG incompleto";return Status::invalid;}
        p=size_t(z-toc.begin())+1;bigEntries.emplace_back(off,n);
    }
    overlay.resize(len);f.seekg(0);
    if(!f.read(reinterpret_cast<char*>(overlay.data()),len)){overlay.clear();why="BH incompleto";return Status::invalid;}
    for(uint32_t i=0;i<count;i++){const uint8_t*e=overlay.data()+16+size_t(i)*20;bhEntries.emplace_back(be32(e),be32(e+4));}
    std::sort(bigEntries.begin(),bigEntries.end());std::sort(bhEntries.begin(),bhEntries.end());
    if(bigEntries!=bhEntries){overlay.clear();why="registros BIG/BH diferentes";return Status::invalid;}
    putbe(overlay.data()+8,count);
    why="contagem "+std::to_string(declared)+" -> "+std::to_string(count);
    return Status::repaired;
}
}