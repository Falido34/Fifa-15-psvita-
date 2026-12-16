#pragma once
#include <cstdint>
#include <cstddef>
#include <map>
#include <vector>
namespace vt {
enum class SpvInputClass { Unknown, Float, Signed, Unsigned };
inline std::map<uint32_t,SpvInputClass> spv_vertex_inputs(const std::vector<uint32_t>& w) {
    std::map<uint32_t,SpvInputClass> scalar, out;
    std::map<uint32_t,uint32_t> vec, ptr, vars, loc;
    if(w.size()<5 || w[0]!=0x07230203u) return out;
    for(std::size_t i=5;i<w.size();) {
        uint32_t n=w[i]>>16, op=w[i]&65535;
        if(!n || n>w.size()-i) return {};
        if(op==22 && n==3) scalar[w[i+1]]=SpvInputClass::Float;
        if(op==21 && n==4) scalar[w[i+1]]=w[i+3]?SpvInputClass::Signed:SpvInputClass::Unsigned;
        if(op==23 && n==4) vec[w[i+1]]=w[i+2];
        if(op==32 && n==4 && w[i+2]==1) ptr[w[i+1]]=w[i+3];
        if(op==59 && n>=4 && w[i+3]==1) vars[w[i+2]]=w[i+1];
        if(op==71 && n==4 && w[i+2]==30) loc[w[i+1]]=w[i+3];
        i+=n;
    }
    for(auto [id,location]:loc) {
        auto v=vars.find(id); if(v==vars.end()) continue;
        auto p=ptr.find(v->second); if(p==ptr.end()) continue;
        auto t=p->second; auto a=vec.find(t); if(a!=vec.end()) t=a->second;
        auto s=scalar.find(t); if(s!=scalar.end()) out[location]=s->second;
    }
    return out;
}
inline uint32_t spv_guest_vertex_format(SpvInputClass cls,uint32_t guest,uint32_t proposed) {
    // Float SPIR-V input consumes the original normalized/scaled guest value,
    // not an integer VkFormat. The renderer already expands unsupported scaled formats.
    return cls==SpvInputClass::Float && proposed>=10 ? guest : proposed;
}
}