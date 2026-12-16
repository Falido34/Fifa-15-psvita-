#pragma once
#include <cstdint>
#include <cstring>
namespace vt {
// Preserve integer inputs exactly when a narrow Vulkan vertex format is unavailable.
inline bool narrow_vertex_integer(uint32_t fmt){return fmt>=10&&fmt<=13;}
inline uint32_t wide_vertex_integer(uint32_t fmt){return 14+(fmt&1);}
inline uint32_t widen_vertex_integer(const uint8_t* p,uint32_t fmt,uint32_t ch){
    if(fmt==10)return p[ch];
    if(fmt==11)return uint32_t(int32_t(int8_t(p[ch])));
    uint16_t u=0;std::memcpy(&u,p+2*ch,2);
    return fmt==12?uint32_t(u):uint32_t(int32_t(int16_t(u)));
}
inline uint32_t repack_source_size(uint32_t conversion,uint32_t bytes,uint32_t components){
    if(conversion==1)return bytes/4*3;
    if(conversion&0x30){const uint32_t f=conversion&15;return components*((f<=1||f==4||f==5||f==10||f==11)?1:(f==9||f>=14)?4:2);}
    return bytes;
}
}