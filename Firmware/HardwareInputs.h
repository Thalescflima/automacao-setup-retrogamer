#pragma once
#include <Arduino.h>
#include "SetupCore.h"
namespace Hardware {
constexpr uint8_t DigitalPins[]={32,33,25,26,27,14,13,19,23,4};
constexpr uint8_t BinaryPins[]={36,39,34};
constexpr uint8_t VgaPin=16,ButtonPin=18,TxPin=17;
inline uint8_t ports(uint8_t model){return model==0?0:model==1?6:model==3?10:model==6?5:8;}
inline void begin(){for(auto p:DigitalPins)pinMode(p,INPUT);for(auto p:BinaryPins){pinMode(p,INPUT);analogSetPinAttenuation(p,ADC_11db);}pinMode(VgaPin,INPUT);}
struct Inputs {
 uint8_t model=255,counts[3]={},samples=0,offWindows=0;uint16_t last=0;uint32_t sampled=0;
 void reset(uint8_t m){*this=Inputs{};model=m;}
 uint16_t read(uint8_t m,bool activeHigh=true,uint16_t threshold=1650){
  if(model!=m)reset(m);if(!m)return 0;
  if(m==4||m==5){
   uint32_t now=millis();if(!SetupCore::elapsed(now,sampled,10))return last;sampled=now;
   for(int i=0;i<3;i++)if(analogReadMilliVolts(BinaryPins[i])>=threshold)counts[i]++;
   if(++samples<20)return last;uint8_t bits=0;bool middle=false;
   for(int i=0;i<3;i++){if(counts[i]>=16)bits|=1<<i;else if(counts[i]>5)middle=true;counts[i]=0;}samples=0;
   if(middle){if(offWindows<3)offWindows++;if(offWindows>=3)last=0;}else{offWindows=0;last=1U<<bits;}return last;
  }
  uint16_t raw=0;uint8_t count=ports(m);for(int i=0;i<count;i++)if(digitalRead(DigitalPins[i])==HIGH)raw|=1U<<i;
  return SetupCore::scartPresence(raw,count,activeHigh?((1U<<count)-1):0);
 }
};
}
