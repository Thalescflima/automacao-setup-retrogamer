#pragma once
#include <stdint.h>
#include <stddef.h>
constexpr uint32_t GROUP=0x41524731;
struct __attribute__((packed)) Message {uint32_t magic=GROUP;uint8_t version=1,type=0,id=0,model=0;uint32_t boot=0,seq=0,time=0;uint16_t mask=0;uint8_t assigned=0,channel=0;uint32_t crc=0;};
static_assert(sizeof(Message)==28,"Wire format changed");
enum {HELLO=1,OFFER=2,STATE=3,EVENT=4,ACK=5,RESET_READER=6,REQUEST_HELLO=7};
uint32_t checksum(const Message&m){const uint8_t*b=(const uint8_t*)&m;uint32_t h=2166136261UL;for(size_t i=0;i<offsetof(Message,crc);i++)h=(h^b[i])*16777619UL;return h;}
