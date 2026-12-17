// Exercises the actual generic reader with simulated GPIO, clock and radio.
#include "../Firmware/ReaderFirmware.h"
#include <cassert>
#include <iostream>
Message lastPacket(){Message m;memcpy(&m,sent.back().data.data(),sizeof(m));assert(m.crc==checksum(m));return m;}
void offer(const uint8_t*mac,uint8_t model,uint8_t id,bool high,uint16_t threshold){Message m;m.type=OFFER;m.model=model;m.assigned=id;m.channel=6;m.boot=high;m.mask=threshold;m.time=fakeNow;m.seq=fakeNow;m.crc=checksum(m);esp_now_recv_info_t info;memcpy(info.src_addr,mac,6);receive(&info,(uint8_t*)&m,sizeof(m));handleInbox();}
void testSignalMatrix(){
 const uint8_t pins[]={32,33,25,26,27,14,13,19,23,4};
 const int counts[]={0,6,8,10,8,8,5};
 for(int model=1;model<=6;++model){
  const int count=counts[model]; Hardware::Inputs inputs;
  bool encoded=model==4||model==5;
  for(int polarity=0;polarity<(encoded?1:2);++polarity){
   for(int code=0;code<(encoded?8:(1<<count));++code){
    uint16_t actual=0,expected=0;
    if(encoded){
     const int adc[]={36,39,34};
     for(int bit=0;bit<3;++bit)millivolts[adc[bit]]=(code&(1<<bit))?2700:100;
     for(int sample=0;sample<20;++sample){fakeNow+=10;actual=inputs.read(model,true);}
     expected=1U<<code;
    }else{
     for(int port=0;port<count;++port)levels[pins[port]]=bool(code&(1<<port))==bool(polarity)?HIGH:LOW;
     actual=inputs.read(model,polarity);
     if(code && !(code&(code-1)))expected=code;
    }
    assert(actual==expected);
    for(int slot:{0,1,8}){
     Engine engine;auto& m=engine.modules[slot];m.configured=true;m.count=count;
     for(int p=0;p<count;++p){m.ports[p].p1=p+1;m.ports[p].p2=p+51;}
     assert(engine.update(slot,1,1,actual,0,0,false));
     for(int mode:{1,2}){
      engine.mode=mode;auto selected=engine.select();int wanted=0;
      for(int p=0;p<count;++p)if(expected==(1U<<p))wanted=(slot+1)*100+p+(mode==1?1:51);
      assert(engine.profile(selected)==wanted);
     }
    }
   }
  }
 }
 PulseHold vga;assert(!vga.sample(false,0));assert(vga.sample(true,50));assert(vga.sample(false,249));assert(!vga.sample(false,250));
 Engine e;e.modules[1].configured=true;e.modules[1].count=1;e.update(1,2,7,1,0,0,false);e.modules[1].online=false;
 assert(!e.update(1,2,7,1,0,100,false));assert(!e.modules[1].online&&e.modules[1].lastSeen==0);
 std::cout<<"PASS matriz GPIO, sinais ambiguos, codigos ADC, perfis SVS, VGA e pacote repetido offline\n";
}
int main(){assert(!strcmp(modelName(3),"SCART10"));testSignalMatrix();for(auto pin:Hardware::DigitalPins)levels[pin]=LOW;fakeNow=0;firmwareSetup();assert(radioReady&&readerId==0&&readerModel==0&&readInput()==0);for(auto p:Hardware::DigitalPins)assert(modes[p]==INPUT);std::cout<<"PASS leitor inicia sem identidade inventada nem switch ativo\n";
 for(int model:{1,2,3,6}){readerModel=model;readerActiveHigh=true;for(int i=0;i<Hardware::ports(model);i++){levels[Hardware::DigitalPins[i]]=HIGH;assert(readInput()==(1U<<i));levels[Hardware::DigitalPins[i]]=LOW;}levels[32]=levels[33]=HIGH;assert(readInput()==0);levels[32]=levels[33]=LOW;}
 std::cout<<"PASS SCART6/8/10 e HDMI5 usam ordem padrao e rejeitam ambiguidade\n";
 readerModel=1;readerActiveHigh=false;for(auto p:Hardware::DigitalPins)levels[p]=HIGH;levels[Hardware::DigitalPins[2]]=LOW;assert(readInput()==4);for(auto p:Hardware::DigitalPins)levels[p]=LOW;readerActiveHigh=true;
 std::cout<<"PASS polaridade configuravel sem ativar pull-ups internos\n";
 readerModel=0;fakeNow=350;serviceReader();assert(lastPacket().type==HELLO&&lastPacket().id==0&&lastPacket().channel==4);
 const uint8_t mac[]={1,2,3,4,5,6},other[]={6,5,4,3,2,1};fakeNow=450;offer(mac,5,2,true,1650);assert(candidateFound&&!centralKnown);fakeNow=5450;serviceReader();assert(centralKnown);fakeNow=5550;offer(mac,5,2,true,1700);assert(readerId==2&&readerModel==5&&readerThreshold==1700&&linked&&currentChannel==6);
 offer(other,3,3,false,2000);assert(readerId==2&&readerModel==5);int writes=prefs.writes;offer(mac,5,2,true,1700);assert(prefs.writes==writes);
 std::cout<<"PASS descoberta, identidade, modelo e limiar definidos pela central vinculada\n";
 for(int bits=0;bits<8;bits++){hardwareInputs.reset(5);for(int i=0;i<3;i++)millivolts[Hardware::BinaryPins[i]]=(bits&(1<<i))?2700:100;uint16_t result=0;for(int n=0;n<20;n++){fakeNow+=10;result=readInput();}assert(result==(1U<<bits));}
 hardwareInputs.reset(5);for(int n=0;n<60;n++){millivolts[36]=(n%20<10)?2700:0;fakeNow+=10;readInput();}assert(readInput()==0);
 std::cout<<"PASS GComp: oito codigos e ausencia codificada em tres janelas\n";
 offer(mac,3,2,false,1650);assert(readerModel==3&&!readerActiveHigh);for(auto p:Hardware::DigitalPins)levels[p]=HIGH;levels[Hardware::DigitalPins[9]]=LOW;assert(readInput()==512);localMask=512;readerSend(true);assert(lastPacket().mask==512&&lastPacket().channel==4);
 std::cout<<"PASS troca GComp para SCART10 sem regravar a firmware\n";
 Message ack;ack.type=ACK;ack.boot=bootId;ack.seq=lastPacket().seq;ack.crc=checksum(ack);esp_now_recv_info_t info;memcpy(info.src_addr,mac,6);receive(&info,(uint8_t*)&ack,sizeof(ack));handleInbox();assert(!hasPending);
 std::cout<<"PASS estados e ACK conservam sessao e vinculo\n";
 Message request;request.type=REQUEST_HELLO;request.crc=checksum(request);memcpy(info.src_addr,other,6);receive(&info,(uint8_t*)&request,sizeof(request));handleInbox();assert(linked);
 memcpy(info.src_addr,mac,6);receive(&info,(uint8_t*)&request,sizeof(request));handleInbox();assert(!linked&&!synced&&!hasPending&&centralKnown);fakeNow+=350;serviceReader();assert(lastPacket().type==HELLO);offer(mac,5,2,true,1800);assert(linked&&readerModel==5&&readerThreshold==1800);
 std::cout<<"PASS reconfiguracao solicitada apenas pela central vinculada sem aguardar heartbeat longo\n";

}
