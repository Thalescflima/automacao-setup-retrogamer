#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace RemoteUpdate {
constexpr uint32_t Magic=0x41524755,TimeoutMs=15000,MaximumImage=0x160000;
constexpr uint8_t Capability=0xa7;
constexpr bool acceptsReader(bool ota,uint8_t role){return ota && role==4;}
constexpr size_t Payload=160;
enum Kind:uint8_t {Begin=1,Data=2,End=3,Abort=4,Ack=5};
enum Result:uint32_t {Ok=0,Invalid=1,WrongRole=2,Busy=3,Sequence=4,Size=5,Flash=6,Integrity=7,Expired=8};
struct __attribute__((packed)) Packet {
 uint32_t magic=Magic;uint8_t version=1,kind=0,role=0,reserved=0;
 uint32_t session=0,sequence=0,value=0;uint16_t length=0;
 uint8_t data[Payload]={};uint32_t crc=0;
};
static_assert(sizeof(Packet)<=250,"ESP-NOW legacy packet limit");
inline uint32_t checksum(const Packet&p){uint32_t h=2166136261U;const uint8_t*b=reinterpret_cast<const uint8_t*>(&p);for(size_t i=0;i<offsetof(Packet,crc);i++)h=(h^b[i])*16777619U;return h;}
inline bool valid(const Packet&p){return p.magic==Magic&&p.version==1&&p.length<=Payload&&p.session&&p.crc==checksum(p);}
inline const char* roleMarker(uint8_t role){return role==4?"ARP_GENERIC_ESP32_READER":"ARP_FW_ROLE_INVALID";}
// Parse the actual image stream rather than trusting its filename or declared target.
// OTA files append a 16-byte target footer after the original ESP image digest.
// Checking its fixed position avoids matching strings embedded in program code.
struct ImageGuard {
 uint8_t header[24]={},tail[16]={},role=0;uint32_t received=0;
 void reset(uint8_t r){*this=ImageGuard{};role=r;}
 void add(const uint8_t*data,size_t n){for(size_t i=0;i<n;i++){if(received<sizeof(header))header[received]=data[i];tail[received%16]=data[i];received++;}}
 bool headerValid()const{if(received<24||header[0]!=0xe9||!header[1]||header[1]>16)return false;
  if(role!=0&&role!=4)return false;
  return header[12]==0&&header[13]==0;}
 bool complete(uint32_t size)const{
  if(received!=size||size<40||!headerValid())return false;
  const uint8_t magic[8]={'A','R','P','G','E','N','0','1'};
  for(int i=0;i<8;i++)if(tail[(received+i)%16]!=magic[i])return false;
  if(tail[(received+8)%16]!=role)return false;
  for(int i=9;i<16;i++)if(tail[(received+i)%16])return false;
  return true;
 }
};
inline bool md5Text(const uint8_t*data,size_t n){if(n!=32)return false;for(size_t i=0;i<n;i++)if(!((data[i]>='0'&&data[i]<='9')||(data[i]>='a'&&data[i]<='f')))return false;return true;}
}
