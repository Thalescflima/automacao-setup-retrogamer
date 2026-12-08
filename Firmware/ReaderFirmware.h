#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Preferences.h>
#include "SetupCore.h"
#include "RadioProtocol.h"
#include "ReaderRemoteUpdate.h"
using namespace SetupCore;
constexpr bool CENTRAL=false;
constexpr char READER_BUILD[]="generic-alpha3-reader";
// Mesmo circuito validado na central: selecionada HIGH, divisor externo para GND.
constexpr uint16_t SCART_ACTIVE_HIGH_MASK=0x3ff;
#include "HardwareInputs.h"
Hardware::Inputs hardwareInputs;
constexpr uint32_t OFFLINE_MS=5000;
// Limiar do GComp no pino. 1650 mV para linhas de 3,3 V; com divisor 10k/15k em linhas de 5 V,
// os 2,4 V do sketch do Nano viram ~1440 mV.
constexpr uint16_t GCOMP_MV=1650;
struct Inbox {Message message;uint8_t mac[6];};
struct OtaInbox {RemoteUpdate::Packet packet;uint8_t mac[6];};
QueueHandle_t rxQueue=nullptr,otaQueue=nullptr;
ReaderRemoteUpdater remoteUpdater;
Preferences prefs;
bool radioReady=false,rebootPending=false;
uint32_t bootId=0,sequence=0,lastHeartbeat=0,bootAt=0,rebootAt=0;
uint8_t centralMac[6]={};bool linked=false,centralKnown=false,synced=false;
uint8_t readerId=0,readerModel=0;bool readerActiveHigh=true;uint16_t readerThreshold=1650;
uint8_t candidateMac[6]={};bool candidateFound=false,ambiguousCentral=false;uint32_t discoveryAt=0;
uint32_t lastContact=0,lastProbe=0;uint8_t probeChannel=1;
int32_t timeOffset=0;uint32_t helloAt=0;
Message pending;bool hasPending=false;uint32_t pendingAt=0;
Debounce inputDebounce;
String recent[12];uint8_t eventCount=0;
uint16_t localMask=0;
const char* modelName(uint8_t n){switch(n){case 0:return "NONE";case 1:return "SCART6";case 2:return "SCART8";case 3:return "NONE";case 4:return "GSCART";case 5:return "GCOMP";case 6:return "HDMI5";}return "NONE";}
uint8_t modelPorts(uint8_t n){return Hardware::ports(n);}
void record(const String&t){for(int i=11;i>0;i--)recent[i]=recent[i-1];recent[0]=String(millis()/1000)+"s · "+t;if(eventCount<12)eventCount++;Serial.println(t);}
void receive(const esp_now_recv_info_t* info,const uint8_t*data,int len){
 if(len==sizeof(RemoteUpdate::Packet)&&otaQueue){OtaInbox item;memcpy(&item.packet,data,len);if(RemoteUpdate::valid(item.packet)){memcpy(item.mac,info->src_addr,6);xQueueSend(otaQueue,&item,0);}return;}
 if(!rxQueue||len!=sizeof(Message))return;Inbox item;memcpy(&item.message,data,sizeof(Message));if(item.message.magic!=GROUP||item.message.version!=1||item.message.crc!=checksum(item.message))return;memcpy(item.mac,info->src_addr,6);xQueueSend(rxQueue,&item,0);}
bool macEmpty(const uint8_t*mac){uint8_t b=0;for(int i=0;i<6;i++)b|=mac[i];return !b;}
void addPeer(const uint8_t*mac){if(esp_now_is_peer_exist(mac))return;esp_now_peer_info_t p={};memcpy(p.peer_addr,mac,6);p.channel=0;p.ifidx=WIFI_IF_STA;p.encrypt=false;esp_now_add_peer(&p);}
void sendMessage(const uint8_t*mac,Message m){if(!radioReady)return;addPeer(mac);m.crc=checksum(m);esp_now_send(mac,(uint8_t*)&m,sizeof(m));}
void serviceRemoteUpdate(){
 OtaInbox item;while(otaQueue&&xQueueReceive(otaQueue,&item,0)==pdTRUE){
  if(!centralKnown||memcmp(centralMac,item.mac,6))continue;
  uint32_t result=remoteUpdater.accept(item.packet,MODULE_ROLE,millis());
  RemoteUpdate::Packet ack;ack.kind=RemoteUpdate::Ack;ack.role=MODULE_ROLE;ack.session=item.packet.session;ack.sequence=item.packet.sequence;ack.value=result;ack.crc=RemoteUpdate::checksum(ack);
  addPeer(centralMac);esp_now_send(centralMac,reinterpret_cast<const uint8_t*>(&ack),sizeof(ack));
 }
 if(remoteUpdater.timedOut(millis()))record("Atualizacao remota cancelada por timeout");
 if(remoteUpdater.shouldReboot(millis()))ESP.restart();
}
void clearFactory(){remoteUpdater.stop();prefs.clear();record("Vinculo do leitor restaurado");rebootPending=true;rebootAt=millis()+700;}
void handleInbox(){if(!rxQueue)return;Inbox item;while(xQueueReceive(rxQueue,&item,0)==pdTRUE){auto&m=item.message;uint32_t now=millis();
  if(m.type==OFFER&&m.assigned>=2&&m.assigned<=9&&m.model>=1&&m.model<=6&&(!centralKnown||!memcmp(centralMac,item.mac,6))){
   if(!centralKnown){if(!candidateFound){memcpy(candidateMac,item.mac,6);candidateFound=true;discoveryAt=now;}else if(memcmp(candidateMac,item.mac,6))ambiguousCentral=true;continue;}
   if(m.channel<1||m.channel>13)continue;esp_wifi_set_channel(m.channel,WIFI_SECOND_CHAN_NONE);
   linked=true;lastContact=now;
   if(readerId!=m.assigned){readerId=m.assigned;prefs.putUChar("id",readerId);}
   if(readerModel!=m.model){readerModel=m.model;prefs.putUChar("model",readerModel);inputDebounce=Debounce{};localMask=0;hasPending=false;}
   bool high=m.boot!=0;uint16_t threshold=m.mask?m.mask:1650;
   if(readerActiveHigh!=high||readerThreshold!=threshold){readerActiveHigh=high;readerThreshold=threshold;prefs.putUChar("high",high);prefs.putUShort("threshold",threshold);hardwareInputs.reset(readerModel);inputDebounce=Debounce{};localMask=0;hasPending=false;}
   timeOffset=int32_t(m.time+uint32_t(now-m.seq)/2-now);synced=true;
  }else if(centralKnown&&!memcmp(item.mac,centralMac,6)){
   if(m.type==ACK&&m.boot==bootId){lastContact=now;linked=true;if(hasPending&&m.seq==pending.seq)hasPending=false;}
   if(m.type==REQUEST_HELLO){linked=synced=hasPending=false;lastProbe=0;}
   if(m.type==RESET_READER)clearFactory();
  }
}}
void readerSend(bool event){Message m;m.type=event?EVENT:STATE;m.id=readerId;m.model=readerModel;m.boot=bootId;m.seq=++sequence;m.time=millis()+timeOffset;m.mask=localMask;m.assigned=RemoteUpdate::Capability;m.channel=MODULE_ROLE;pending=m;hasPending=true;pendingAt=millis();sendMessage(centralMac,m);}
void serviceReader(){uint32_t now=millis();
 if(!centralKnown&&candidateFound&&elapsed(now,discoveryAt,5000)&&!ambiguousCentral){memcpy(centralMac,candidateMac,6);centralKnown=true;prefs.putBytes("central",centralMac,6);record("Central identificada; sincronizando");}

 if(linked&&elapsed(now,lastContact,OFFLINE_MS)){linked=false;synced=false;hasPending=false;}
 if(!linked&&elapsed(now,lastProbe,350)){lastProbe=now;esp_wifi_set_channel(probeChannel,WIFI_SECOND_CHAN_NONE);if(++probeChannel>13)probeChannel=1;uint8_t broadcast[6]={255,255,255,255,255,255};Message m;m.type=HELLO;m.assigned=RemoteUpdate::Capability;m.channel=MODULE_ROLE;m.id=readerId;m.model=readerModel;m.time=now;helloAt=now;sendMessage(centralKnown?centralMac:broadcast,m);}
 if(linked&&synced&&elapsed(now,helloAt,30000)){helloAt=now;Message h;h.type=HELLO;h.assigned=RemoteUpdate::Capability;h.channel=MODULE_ROLE;h.id=readerId;h.model=readerModel;h.time=now;sendMessage(centralMac,h);}
 if(linked&&synced){if(hasPending&&elapsed(now,pendingAt,200)){pendingAt=now;sendMessage(centralMac,pending);}if(!hasPending&&elapsed(now,lastHeartbeat,1000)){lastHeartbeat=now;readerSend(false);}}
}
uint16_t readInput(){return hardwareInputs.read(readerModel,readerActiveHigh,readerThreshold);}

void sampleInputs(){if(inputDebounce.sample(readInput(),millis())){localMask=inputDebounce.stable;if(linked)readerSend(true);}}
void firmwareSetup(){
 Serial.begin(115200);bootAt=millis();bootId=esp_random();prefs.begin("arpgen1",false);WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setSleep(false);
 rxQueue=xQueueCreate(20,sizeof(Inbox));otaQueue=xQueueCreate(6,sizeof(OtaInbox));radioReady=rxQueue&&otaQueue&&esp_now_init()==ESP_OK;if(radioReady)esp_now_register_recv_cb(receive);
 readerId=prefs.getUChar("id",readerId);readerModel=prefs.getUChar("model",readerModel);prefs.getBytes("central",centralMac,6);centralKnown=!macEmpty(centralMac);
 readerActiveHigh=prefs.getUChar("high",true);readerThreshold=prefs.getUShort("threshold",1650);Hardware::begin();
 esp_wifi_set_channel(6,WIFI_SECOND_CHAN_NONE);record(RemoteUpdate::roleMarker(MODULE_ROLE));record(String("Leitor iniciado · ")+READER_BUILD+" · "+modelName(readerModel)+" · modulo "+String(readerId));
}
void firmwareLoop(){handleInbox();serviceRemoteUpdate();sampleInputs();serviceReader();if(rebootPending&&int32_t(millis()-rebootAt)>=0)ESP.restart();delay(1);}
