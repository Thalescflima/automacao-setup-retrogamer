#ifndef MODULE_ROLE
#define MODULE_ROLE 0
#endif
#if MODULE_ROLE!=0
#include "ReaderFirmware.h"
#else
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Preferences.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <Update.h>
#include "SetupCore.h"
#include "RadioProtocol.h"
#include "RemoteUpdateCore.h"
#ifndef MODULE_ROLE
#define MODULE_ROLE 0
#endif
#include "Defaults.h"
#include "DeviceWeb.h"
#if MODULE_ROLE==0
#include "OledBitmaps.h"
#endif
using namespace SetupCore;
constexpr bool CENTRAL=MODULE_ROLE==0;
#include "HardwareInputs.h"
Hardware::Inputs hardwareInputs;
constexpr auto& SCART_PINS=Hardware::DigitalPins;
constexpr uint8_t GCOMP_PINS[]={36,39,34};
constexpr uint8_t BUTTON_PIN=Hardware::ButtonPin,VGA_PIN=Hardware::VgaPin;
// Seis fios ligados: selecionada HIGH, demais LOW. Divisores externos com resistor para GND.
constexpr uint16_t CENTRAL_SCART_ACTIVE_HIGH_MASK=0x3f;
constexpr uint32_t OFFLINE_MS=5000;
// Reenvia SVS CURRENT INPUT do perfil atual; cobre o RT4K ligado ou reiniciado depois do console. 0 desativa.
constexpr uint32_t KEEPALIVE_MS=2000;
// Limiar do GComp no pino. 1650 mV para linhas de 3,3 V; com divisor 10k/15k em linhas de 5 V,
// os 2,4 V do sketch do Nano viram ~1440 mV.
constexpr uint16_t GCOMP_MV=1650;
struct Inbox {Message message;uint8_t mac[6];};
QueueHandle_t rxQueue=nullptr,remoteAckQueue=nullptr;
bool readerOtaCapable[Modules]={};uint8_t readerFirmwareRole[Modules]={};
uint8_t remoteAckMac[6]={};
Preferences prefs;
Engine engine;
JsonDocument config;
WebServer web(80);
#include "WebResources.h"
Adafruit_SSD1306 screen(128,64,&Wire,-1);
bool oledReady=false,fsReady=false,apOn=false,radioReady=false,mdnsReady=false,savePending=false,rebootPending=false;
uint32_t bootId=0,sequence=0,lastHeartbeat=0,bootAt=0,lastConfigSave=0,saveAt=0,rebootAt=0;
uint8_t enrollmentTarget=0;
uint32_t enrollmentUntil=0,scanAt=0,lastNetworkTry=0,lastFrame=0,lastActivity=0;
String homeSsid,homePassword,adminToken;
WifiPolicy wifiPolicy;
uint8_t peerMac[Modules][6]={};
uint8_t centralMac[6]={};bool linked=false,centralKnown=false,synced=false;
uint8_t readerId=MODULE_ROLE==2?3:2,readerModel=MODULE_ROLE==2?5:3;
uint8_t candidateMac[6]={};bool candidateFound=false,ambiguousCentral=false;uint32_t discoveryAt=0;
uint32_t lastContact=0,lastProbe=0;uint8_t probeChannel=1;
int32_t timeOffset=0;uint32_t helloAt=0;
Message pending;bool hasPending=false;uint32_t pendingAt=0;
Debounce inputDebounce;
ProfileButton profileButton;
PulseHold vgaHold;
ResetGesture resetGesture;
SvsTest serialTest;
RemoteUpdate::ImageGuard centralImageGuard;bool centralUploadStarted=false,centralUploadValid=false;
Selection selected;
Selection txSelection;
uint8_t txMode=0;
uint16_t confirmedPreset=0;
uint32_t txSequence=0;
bool sendCurrent(uint16_t profile){
 char line[40];int n=snprintf(line,sizeof(line),"\rSVS CURRENT INPUT=%u\r\n",profile);
 if(Serial2.write((const uint8_t*)line,n)!=size_t(n))return false;
 Serial2.flush(true);
 txSelection=selected;txMode=engine.mode;confirmedPreset=profile;++txSequence;
 return true;
}
uint16_t queuedProfile=0,lastSentProfile=0,transmittingProfile=0;
uint32_t txAt=0,decisionAt=0;uint8_t txPhase=0;
String recent[12];uint8_t eventCount=0;
uint16_t localMask=0;bool configLoaded=false;uint8_t appliedModels[Modules]={255,255,255,255,255,255,255,255,255};bool appliedHigh=true,appliedVga=false;uint16_t appliedThreshold=1650;
#include "Models.h"

JsonObject moduleConfig(int id){for(JsonObject m:config["modules"].as<JsonArray>())if(m["id"].as<int>()==id)return m;return JsonObject();}
JsonObject portConfig(int id,int p){return moduleConfig(id)["ports"][p].as<JsonObject>();}
struct DiscoveredReader {uint8_t mac[6]={},role=0;uint32_t seen=0;};
DiscoveredReader discovered[8];
String macText(const uint8_t*mac){char b[18];snprintf(b,sizeof(b),"%02X:%02X:%02X:%02X:%02X:%02X",mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);return String(b);}
void rememberReader(const uint8_t*mac,uint8_t role){int slot=-1;for(int i=0;i<8;i++)if(!memcmp(discovered[i].mac,mac,6)){slot=i;break;}if(slot<0)for(int i=0;i<8;i++)if(!discovered[i].seen||elapsed(millis(),discovered[i].seen,30000)){slot=i;break;}if(slot>=0){memcpy(discovered[slot].mac,mac,6);discovered[slot].role=role;discovered[slot].seen=millis();}}
void record(const String&t){for(int i=11;i>0;i--)recent[i]=recent[i-1];recent[0]=String(millis()/1000)+"s · "+t;if(eventCount<12)eventCount++;Serial.println(t);}
void receive(const esp_now_recv_info_t* info,const uint8_t*data,int len){
 if(len==sizeof(RemoteUpdate::Packet)&&remoteAckQueue&&!memcmp(remoteAckMac,info->src_addr,6)){RemoteUpdate::Packet packet;memcpy(&packet,data,len);if(RemoteUpdate::valid(packet)&&packet.kind==RemoteUpdate::Ack)xQueueSend(remoteAckQueue,&packet,0);return;}
 if(!rxQueue||len!=sizeof(Message))return;Inbox item;memcpy(&item.message,data,sizeof(Message));if(item.message.magic!=GROUP||item.message.version!=1||item.message.crc!=checksum(item.message))return;memcpy(item.mac,info->src_addr,6);xQueueSend(rxQueue,&item,0);}
bool macEmpty(const uint8_t*mac){uint8_t b=0;for(int i=0;i<6;i++)b|=mac[i];return !b;}
void addPeer(const uint8_t*mac){if(esp_now_is_peer_exist(mac))return;esp_now_peer_info_t p={};memcpy(p.peer_addr,mac,6);p.channel=0;p.ifidx=WIFI_IF_STA;p.encrypt=false;esp_now_add_peer(&p);}
void sendMessage(const uint8_t*mac,Message m){if(!radioReady)return;addPeer(mac);m.crc=checksum(m);esp_now_send(mac,(uint8_t*)&m,sizeof(m));}
void scheduleSave(){savePending=true;saveAt=millis();}
void applyConfig(){
 engine.paused=config["paused"]|false;engine.mode=config["mode"]|1;
 for(int i=0;i<Modules;i++){auto&rt=engine.modules[i];rt.configured=false;}
 for(JsonObject m:config["modules"].as<JsonArray>()){
  int id=m["id"];if(id<1||id>Modules)continue;auto&rt=engine.modules[id-1];uint8_t newModel=modelNumber(m["model"]|"NONE");if(appliedModels[id-1]!=newModel){rt=Module{};appliedModels[id-1]=newModel;}rt.configured=true;rt.count=m["ports"].size();rt.paused=m["paused"]|false;
  int i=0;for(JsonObject p:m["ports"].as<JsonArray>()){rt.ports[i++]={p["excluded"]|false,p["paused"]|false,uint8_t(p["child"]|0),uint8_t(p["p1"]|1),uint8_t(p["p2"]|51)};}
 }
 if(engine.modules[0].configured){engine.modules[0].online=true;engine.modules[0].lastSeen=millis();}
 auto local=moduleConfig(1);uint8_t model=modelNumber(local["model"]|"NONE");bool high=local["activeHigh"]|true,vga=config["vgaEnabled"]|false;uint16_t threshold=local["thresholdMv"]|1650;
 if(hardwareInputs.model!=model||appliedHigh!=high||appliedThreshold!=threshold||appliedVga!=vga){hardwareInputs.reset(model);inputDebounce=Debounce{};vgaHold=PulseHold{};localMask=0;engine.modules[0].mask=0;appliedHigh=high;appliedThreshold=threshold;appliedVga=vga;}
 decisionAt=millis();
}
#include "ConfigValidation.h"

void loadConfig(){
 String text;File f=LittleFS.open("/config.json","r");if(f){text=f.readString();f.close();}
 if(!text.length()||deserializeJson(config,text)||validateConfig(config))deserializeJson(config,DEFAULT_CONFIG);
 applyConfig();configLoaded=true;
 for(int id=2;id<=9;id++){String key="peer"+String(id);prefs.getBytes(key.c_str(),peerMac[id-1],6);}
}
void persistConfig(){if(!fsReady){record("Falha: memória de arquivos indisponível");return;}File f=LittleFS.open("/config.new","w");if(!f)return;size_t expected=measureJson(config),written=serializeJson(config,f);f.flush();f.close();if(written==expected&&LittleFS.rename("/config.new","/config.json")){savePending=false;lastConfigSave=millis();}else record("Falha ao salvar configuração");}
void clearFactory(){
 savePending=false;
 if(CENTRAL){for(int id=2;id<=9;id++)if(!macEmpty(peerMac[id-1])){Message m;m.type=RESET_READER;sendMessage(peerMac[id-1],m);}LittleFS.remove("/config.json");LittleFS.remove("/config.new");}
 prefs.clear();record("Configuração de fábrica restaurada");rebootPending=true;rebootAt=millis()+700;
}
void handleInbox(){if(!rxQueue)return;Inbox item;while(xQueueReceive(rxQueue,&item,0)==pdTRUE){auto&m=item.message;uint32_t now=millis();
 if(CENTRAL){
  if(m.type==HELLO){if(m.assigned!=RemoteUpdate::Capability||m.channel!=4)continue;rememberReader(item.mac,m.channel);int id=0;for(int i=1;i<9;i++)if(!memcmp(peerMac[i],item.mac,6))id=i+1;
   if(!id&&int32_t(enrollmentUntil-now)>0&&enrollmentTarget>=2&&moduleConfig(enrollmentTarget)&&macEmpty(peerMac[enrollmentTarget-1]))id=enrollmentTarget;

   
   if(!id)continue;
   memcpy(peerMac[id-1],item.mac,6);String k="peer"+String(id);prefs.putBytes(k.c_str(),item.mac,6);
   readerOtaCapable[id-1]=m.assigned==RemoteUpdate::Capability;readerFirmwareRole[id-1]=readerOtaCapable[id-1]?m.channel:0;
   Message answer;answer.type=OFFER;answer.assigned=id;answer.model=modelNumber(moduleConfig(id)["model"]|"");answer.time=now;answer.seq=m.time;answer.channel=WiFi.channel();answer.boot=(moduleConfig(id)["activeHigh"]|true)?1:0;answer.mask=moduleConfig(id)["thresholdMv"]|1650;sendMessage(item.mac,answer);
  }else if((m.type==STATE||m.type==EVENT)&&m.id>=2&&m.id<=9&&!memcmp(peerMac[m.id-1],item.mac,6)){
   if(m.model!=modelNumber(moduleConfig(m.id)["model"]|""))continue;
   readerOtaCapable[m.id-1]=m.assigned==RemoteUpdate::Capability;readerFirmwareRole[m.id-1]=readerOtaCapable[m.id-1]?m.channel:0;
   uint32_t when=m.time;if(int32_t(when-now)>500||int32_t(now-when)>5000)when=now;
   auto& oldState=engine.modules[m.id-1];uint16_t oldMask=oldState.mask;uint32_t oldSession=oldState.session;bool wasOnline=oldState.online;
   bool accepted=engine.update(m.id-1,m.boot,m.seq,m.mask,when,now,m.type==EVENT);
   Message ack;ack.type=ACK;ack.seq=m.seq;ack.boot=m.boot;ack.time=now;sendMessage(item.mac,ack);
   if(accepted&&(oldMask!=m.mask||oldSession!=m.boot||!wasOnline)){decisionAt=now;record(String(modelName(m.model))+" · estado atualizado");}
  }
 }else{
  if(m.type==OFFER&&m.assigned>=2&&m.assigned<=9&&m.model>=1&&m.model<=5&&(!centralKnown||!memcmp(centralMac,item.mac,6))){
   if(!centralKnown){if(!candidateFound){memcpy(candidateMac,item.mac,6);candidateFound=true;discoveryAt=now;}else if(memcmp(candidateMac,item.mac,6))ambiguousCentral=true;continue;}
   memcpy(centralMac,item.mac,6);bool first=!centralKnown;centralKnown=true;linked=true;lastContact=now;
   readerId=m.assigned;readerModel=m.model;timeOffset=int32_t(m.time+uint32_t(now-m.seq)/2-now);synced=true;
   if(first){prefs.putBytes("central",centralMac,6);}prefs.putUChar("id",readerId);prefs.putUChar("model",readerModel);
  }else if(centralKnown&&!memcmp(item.mac,centralMac,6)){
   if(m.type==ACK&&m.boot==bootId){lastContact=now;linked=true;if(hasPending&&m.seq==pending.seq)hasPending=false;}
   if(m.type==RESET_READER)clearFactory();
  }
 }
}}
#include "CentralRemoteUpdate.h"
void readerSend(bool event){Message m;m.type=event?EVENT:STATE;m.id=readerId;m.model=readerModel;m.boot=bootId;m.seq=++sequence;m.time=millis()+timeOffset;m.mask=localMask;pending=m;hasPending=true;pendingAt=millis();sendMessage(centralMac,m);}
void serviceReader(){uint32_t now=millis();
 if(!centralKnown&&candidateFound&&elapsed(now,discoveryAt,5000)&&!ambiguousCentral){memcpy(centralMac,candidateMac,6);centralKnown=true;prefs.putBytes("central",centralMac,6);record("Central identificada; sincronizando");}

 if(linked&&elapsed(now,lastContact,OFFLINE_MS)){linked=false;synced=false;hasPending=false;}
 if(!linked&&elapsed(now,lastProbe,350)){lastProbe=now;esp_wifi_set_channel(probeChannel,WIFI_SECOND_CHAN_NONE);if(++probeChannel>13)probeChannel=1;uint8_t broadcast[6]={255,255,255,255,255,255};Message m;m.type=HELLO;m.id=readerId;m.model=readerModel;m.time=now;helloAt=now;sendMessage(centralKnown?centralMac:broadcast,m);}
 if(linked&&synced&&elapsed(now,helloAt,30000)){helloAt=now;Message h;h.type=HELLO;h.id=readerId;h.model=readerModel;h.time=now;sendMessage(centralMac,h);}
 if(linked&&synced){if(hasPending&&elapsed(now,pendingAt,200)){pendingAt=now;sendMessage(centralMac,pending);}if(!hasPending&&elapsed(now,lastHeartbeat,1000)){lastHeartbeat=now;readerSend(false);}}
}
uint16_t rawScartLevels(){uint16_t raw=0;uint8_t count=modelPorts(modelNumber(moduleConfig(1)["model"]|"NONE"));for(int i=0;i<count;i++)if(digitalRead(SCART_PINS[i])==HIGH)raw|=1U<<i;return raw;}
uint16_t readInput(){auto m=moduleConfig(1);uint8_t model=modelNumber(m["model"]|"NONE");uint16_t mask=hardwareInputs.read(model,m["activeHigh"]|true,m["thresholdMv"]|1650);if((config["vgaEnabled"]|false)&&vgaHold.sample(digitalRead(VGA_PIN)==HIGH,millis()))mask|=1U<<modelPorts(model);return mask;}

void sampleInputs(){if(inputDebounce.sample(readInput(),millis())){bool first=!engine.modules[0].initialized;localMask=inputDebounce.stable;
 if(CENTRAL){engine.update(0,bootId,++sequence,localMask,millis(),millis(),!first);decisionAt=millis();lastActivity=millis();}
 else if(linked)readerSend(true);
}}
void serviceButton(){if(!CENTRAL)return;
 bool enabled=config["button"]|false;
 if(profileButton.sample(digitalRead(BUTTON_PIN)==LOW,enabled,millis())){
  engine.mode=alternateMode(engine.mode);config["mode"]=engine.mode;scheduleSave();queuedProfile=0;decisionAt=millis();lastActivity=millis();record("Perfil alternado pelo botao");
  if(resetGesture.change(millis()))clearFactory();if(resetGesture.armed)record("Reset armado: alterne o botão mais duas vezes em 10 s para confirmar");
 }
 if(!enabled||(resetGesture.armed&&elapsed(millis(),resetGesture.armedAt,10000)))resetGesture.clear();
}
void serviceSelection(){uint32_t now=millis();engine.tick(now);
 for(int i=1;i<9;i++)if(engine.modules[i].online&&elapsed(now,engine.modules[i].lastSeen,OFFLINE_MS)){engine.modules[i].online=false;record("Leitor "+String(i+1)+" desconectado");decisionAt=now;}
 if(serialTest.active){confirmedPreset=0;uint8_t previousPhase=serialTest.phase;uint8_t command=serialTest.tick(now);
  if(command==1){Serial2.printf("\rSVS NEW INPUT=%u\r\n",serialTest.profile);record("Teste serial: SVS NEW INPUT="+String(serialTest.profile));}
  else if(command==2){Serial2.printf("\rSVS CURRENT INPUT=%u\r\n",serialTest.profile);lastSentProfile=serialTest.profile;if(previousPhase==1)record("Teste serial: SVS CURRENT INPUT="+String(serialTest.profile));}
  else if(command==3){queuedProfile=0;txPhase=0;transmittingProfile=0;lastSentProfile=0;decisionAt=now;record("Teste serial encerrado; automacao retomada");}
  return;
 }
 if(!elapsed(now,decisionAt,180))return;
 Selection next=engine.select();uint16_t profile=engine.profile(next);
 if(next!=selected||txMode!=engine.mode||profile!=confirmedPreset)confirmedPreset=0;
 if(next!=selected){selected=next;if(config["wake"]|true)lastActivity=now;queuedProfile=profile;}
 else if(profile&&profile!=lastSentProfile&&profile!=transmittingProfile)queuedProfile=profile;
 if(!profile){queuedProfile=0;txPhase=0;transmittingProfile=0;return;}
 if(!elapsed(now,bootAt,config["startup"]|1500))return;
 if(txPhase==1&&elapsed(now,txAt,300)){
  if(transmittingProfile==profile&&sendCurrent(profile)){lastSentProfile=profile;record("Perfil enviado · SVS "+String(profile));}
  txPhase=0;transmittingProfile=0;txAt=now;
 }
 if(!txPhase&&queuedProfile&&elapsed(now,txAt,300)){
  if(queuedProfile!=profile){queuedProfile=profile;return;}
  transmittingProfile=queuedProfile;queuedProfile=0;Serial2.printf("\rSVS NEW INPUT=%u\r\n",transmittingProfile);txPhase=1;txAt=now;
 }
 if(KEEPALIVE_MS&&!txPhase&&!queuedProfile&&lastSentProfile==profile&&elapsed(now,txAt,KEEPALIVE_MS)){sendCurrent(profile);txAt=now;}
}
void accessPoint(bool enabled){if(enabled==apOn)return;if(enabled){WiFi.mode(WIFI_AP_STA);WiFi.softAPConfig(IPAddress(192,168,4,1),IPAddress(192,168,4,1),IPAddress(255,255,255,0));apOn=WiFi.softAP("Automacao-Setup","Setup1234",6);}else{WiFi.softAPdisconnect(true);WiFi.mode(WIFI_STA);apOn=false;}record(enabled?"Wi-Fi de configuração disponível":"Wi-Fi próprio desativado");}
void serviceNetwork(){bool connected=WiFi.status()==WL_CONNECTED;bool scanning=WiFi.scanComplete()==WIFI_SCAN_RUNNING;
 bool want=wifiPolicy.wantsAp(millis(),homeSsid.length(),connected);if(!scanning)accessPoint(want);
 if(connected&&!mdnsReady){mdnsReady=MDNS.begin("automacao-setup");if(mdnsReady)MDNS.addService("http","tcp",80);}
 if(!connected&&homeSsid.length()&&!scanning&&elapsed(millis(),lastNetworkTry,30000)){lastNetworkTry=millis();WiFi.begin(homeSsid.c_str(),homePassword.c_str());}
}
String asciiText(const char*s){String normalized(s);const char*from[]={"á","à","â","ã","ä","Á","À","Â","Ã","Ä","é","ê","É","Ê","í","Í","ó","ô","õ","Ó","Ô","Õ","ú","ü","Ú","Ü","ç","Ç"};const char*to[]={"a","a","a","a","a","A","A","A","A","A","e","e","E","E","i","I","o","o","o","O","O","O","u","u","U","U","c","C"};for(size_t j=0;j<sizeof(from)/sizeof(from[0]);j++)normalized.replace(from[j],to[j]);s=normalized.c_str();String out;for(size_t i=0;s[i];i++){uint8_t c=s[i];if(c<128)out+=char(c);else if((c&0xc0)!=0x80)out+='?';}return out;}
void oledText(int y,const String&s){screen.setCursor(0,y);screen.print(s.substring(0,21));}
void serviceOled(){
#if MODULE_ROLE==0
 if(!oledReady||!elapsed(millis(),lastFrame,150))return;lastFrame=millis();bool enabled=config["oled"]|true;
 int sleep=config["sleep"]|0;bool off=!resetGesture.armed&&(!enabled||(sleep&&elapsed(millis(),lastActivity,uint32_t(sleep)*1000)));
 screen.ssd1306_command(off?SSD1306_DISPLAYOFF:SSD1306_DISPLAYON);if(off)return;
 screen.ssd1306_command(SSD1306_SETCONTRAST);screen.ssd1306_command(uint8_t(config["brightness"]|180));screen.clearDisplay();screen.setTextColor(SSD1306_WHITE);screen.setTextSize(1);
 if(resetGesture.armed){oledText(5,"RESET DE FABRICA");oledText(22,"Alterne +2 vezes");oledText(38,"10s para confirmar");}
 else if(millis()-bootAt<2000){oledText(8,"AUTOMACAO SETUP");oledText(25,asciiText(config["automationName"]|"Thales Câmara"));screen.drawRect(0,48,128,7,WHITE);screen.fillRect(2,50,(millis()-bootAt)*124/2000,3,WHITE);}
 else if(selected.module>=0){auto p=portConfig(selected.module+1,selected.port);const char*console=p["console"]|"";bool drawn=false;
  for(const auto&logo:LOGO_BITMAPS)if(logo.data&&!strcmp(logo.name,console)){screen.drawBitmap(0,0,logo.data,128,24,WHITE);drawn=true;break;}
  if(!drawn){screen.drawRect(50,3,28,16,WHITE);screen.drawFastHLine(55,11,8,WHITE);screen.drawFastVLine(59,7,8,WHITE);screen.drawCircle(71,10,2,WHITE);}
  oledText(27,asciiText(p["name"]|"Console"));oledText(38,asciiText(moduleConfig(selected.module+1)["name"]|""));oledText(49,asciiText(config["modeNames"][engine.mode-1]|"")+" "+String(engine.profile(selected)));oledText(57,engine.paused?"PAUSADO":"SVS enviado: "+String(lastSentProfile));
 }else{oledText(8,asciiText(config["automationName"]|"Thales Câmara"));oledText(25,"Em espera");oledText(39,"Nenhum console ativo");oledText(54,WiFi.status()==WL_CONNECTED?WiFi.localIP().toString():"Wi-Fi de configuracao");}
 screen.display();
#endif
}
void jsonReply(JsonDocument&doc,int status=200){String out;serializeJson(doc,out);web.send(status,"application/json; charset=utf-8",out);}
void errorReply(const char*message,int code=400){JsonDocument d;d["error"]=message;jsonReply(d,code);}
bool authorized(){if(web.header("X-Setup-Token")!=adminToken){errorReply("Sessão inválida. Atualize a página.",403);return false;}String origin=web.header("Origin");if(origin.length()&&origin!=String("http://")+web.hostHeader()){errorReply("Origem inválida",403);return false;}return true;}
void runtimeReply(){JsonDocument d;d["firmwareBuild"]="generic-alpha5-central";d["automationName"]=config["automationName"];d["preview"]=false;d["serialTestActive"]=serialTest.active;d["serialTestProfile"]=serialTest.profile;d["serialTestPhase"]=serialTest.phase;d["radioReady"]=radioReady;d["rawScartHigh"]=rawScartLevels();d["rawVgaHigh"]=digitalRead(VGA_PIN)==HIGH;d["scartActiveHighMask"]=(moduleConfig(1)["activeHigh"]|true)?((1U<<modelPorts(modelNumber(moduleConfig(1)["model"]|"NONE")))-1):0;d["filesystemReady"]=fsReady;d["mode"]=engine.mode;d["button"]=config["button"]|false;d["paused"]=engine.paused;d["selectedId"]=selected.module<0?0:selected.module+1;d["selectedPort"]=selected.port;d["lastSent"]=lastSentProfile;d["heap"]=ESP.getFreeHeap();d["uptime"]=millis();d["ap"]=apOn;d["connected"]=WiFi.status()==WL_CONNECTED;d["ip"]=WiFi.localIP().toString();d["ssid"]=homeSsid;d["resetArmed"]=resetGesture.armed;
 auto receipt=d["profileTx"].to<JsonObject>();
 receipt["sent"]=!serialTest.active&&!engine.paused&&confirmedPreset&&txSelection==selected&&txMode==engine.mode&&confirmedPreset==engine.profile(selected);
 receipt["module"]=txSelection.module+1;receipt["port"]=txSelection.port;receipt["mode"]=txMode;
 receipt["preset"]=confirmedPreset;receipt["seq"]=txSequence;receipt["boot"]=bootId;
 auto ms=d["modules"].to<JsonArray>();for(int i=0;i<9;i++)if(engine.modules[i].configured){auto m=ms.add<JsonObject>();m["id"]=i+1;m["online"]=engine.modules[i].online;m["mask"]=engine.modules[i].mask;m["paired"]=i==0||!macEmpty(peerMac[i]);m["supportsOta"]=i>0&&readerOtaCapable[i];m["firmwareRole"]=readerFirmwareRole[i];m["bootId"]=engine.modules[i].session;}
 auto ds=d["discovered"].to<JsonArray>();for(auto&r:discovered){if(!r.seen||elapsed(millis(),r.seen,30000))continue;bool paired=false;for(int i=1;i<9;i++)if(!memcmp(peerMac[i],r.mac,6))paired=true;if(!paired){auto x=ds.add<JsonObject>();x["mac"]=macText(r.mac);x["role"]=r.role;x["board"]="ESP32";}}
 auto es=d["events"].to<JsonArray>();for(int i=0;i<eventCount;i++)es.add(recent[i]);jsonReply(d);}
void setupWeb(){const char*headers[]={"X-Setup-Token","Origin","Accept-Encoding"};web.collectHeaders(headers,3);
 web.on("/api/config",HTTP_GET,[]{JsonDocument d;d["config"]=config;d["token"]=adminToken;jsonReply(d);});
 web.on("/api/config",HTTP_POST,[]{if(!authorized())return;if(web.arg("plain").length()>60000){errorReply("Backup muito grande",413);return;}JsonDocument next;if(deserializeJson(next,web.arg("plain"))){errorReply("JSON inválido");return;}if(auto err=validateConfig(next)){errorReply(err);return;}
 uint16_t changedReaders=0;for(JsonObject m:next["modules"].as<JsonArray>()){int id=m["id"]|0;if(id<2)continue;auto old=moduleConfig(id);if(!old||strcmp(old["model"]|"",m["model"]|"")||(old["activeHigh"]|true)!=(m["activeHigh"]|true)||(old["thresholdMv"]|1650)!=(m["thresholdMv"]|1650))changedReaders|=1U<<(id-1);}
 config.set(next);applyConfig();scheduleSave();persistConfig();if(savePending){errorReply("Não foi possível salvar",507);return;}
 for(int i=1;i<9;i++)if((changedReaders&(1U<<i))&&readerFirmwareRole[i]==4&&!macEmpty(peerMac[i])){engine.modules[i].mask=0;Message request;request.type=REQUEST_HELLO;sendMessage(peerMac[i],request);}runtimeReply();});
 web.on("/api/status",HTTP_GET,runtimeReply);
 web.on("/api/action",HTTP_POST,[]{if(!authorized())return;JsonDocument d;if(deserializeJson(d,web.arg("plain"))){errorReply("JSON inválido");return;}String a=d["action"]|"";
  if(a=="pair"){int id=d["id"]|0;String mac=d["mac"]|"";DiscoveredReader*found=nullptr;for(auto&r:discovered)if(r.seen&&!elapsed(millis(),r.seen,30000)&&mac==macText(r.mac))found=&r;
   if(id<2||id>9||!moduleConfig(id)||!macEmpty(peerMac[id-1])||!found){errorReply("Leitor indisponivel ou modulo ja vinculado");return;}
   memcpy(peerMac[id-1],found->mac,6);String key="peer"+String(id);prefs.putBytes(key.c_str(),found->mac,6);record("Leitor vinculado pela interface");
  }else if(a=="resend")queuedProfile=engine.profile(selected);
  else if(a=="testSvs"){if(!d["profile"].is<int>()||d["profile"].as<int>()<1||d["profile"].as<int>()>999){errorReply("Perfil de teste deve estar entre 1 e 999");return;}serialTest.start(d["profile"].as<uint16_t>(),millis());queuedProfile=0;txPhase=0;transmittingProfile=0;record("Teste SVS temporario por 60 s");}
  else if(a=="stopSvsTest"){serialTest.stop();queuedProfile=0;txPhase=0;transmittingProfile=0;lastSentProfile=0;decisionAt=millis();record("Teste serial interrompido; automacao retomada");}
  else if(a=="enroll"){int target=d["id"]|0;if(target&&(target<2||target>9||!moduleConfig(target))){errorReply("Módulo inválido");return;}enrollmentTarget=target;enrollmentUntil=millis()+120000;record("Cadastro aberto por 2 minutos");}
  else if(a=="replace"){int id=d["id"]|0;if(id<2||id>9){errorReply("Módulo inválido");return;}memset(peerMac[id-1],0,6);String k="peer"+String(id);prefs.remove(k.c_str());engine.modules[id-1].online=false;enrollmentTarget=id;enrollmentUntil=millis()+120000;}
  else if(a=="restart"){rebootPending=true;rebootAt=millis()+500;}
  else if(a=="factory"){if(strcmp(d["confirm"]|"","RESTAURAR")){errorReply("Confirme RESTAURAR");return;}clearFactory();}
  else if(a=="boot"){bootAt=millis();lastActivity=millis();}
  else {errorReply("Ação desconhecida");return;}runtimeReply();});
 web.on("/api/wifi/scan",HTTP_GET,[]{if(!authorized())return;int n=WiFi.scanComplete();JsonDocument d;if(n==WIFI_SCAN_FAILED){WiFi.scanNetworks(true,true);d["scanning"]=true;}else if(n==WIFI_SCAN_RUNNING)d["scanning"]=true;else{d["scanning"]=false;auto a=d["networks"].to<JsonArray>();for(int i=0;i<n&&i<30;i++){auto r=a.add<JsonObject>();r["ssid"]=WiFi.SSID(i);r["rssi"]=WiFi.RSSI(i);r["open"]=WiFi.encryptionType(i)==WIFI_AUTH_OPEN;}WiFi.scanDelete();}jsonReply(d);});
 web.on("/api/wifi",HTTP_POST,[]{if(!authorized())return;JsonDocument d;if(deserializeJson(d,web.arg("plain"))){errorReply("JSON inválido");return;}String ssid=d["ssid"]|"",pass=d["password"]|"";if(!ssid.length()||ssid.length()>32||pass.length()>63||(pass.length()&&pass.length()<8)){errorReply("Nome/senha inválidos");return;}
 prefs.putString("ssid",ssid);prefs.putString("password",pass);homeSsid=ssid;homePassword=pass;web.send(200,"application/json","{\"saved\":true}");lastNetworkTry=millis();WiFi.begin(homeSsid.c_str(),homePassword.c_str());});
 web.on("/api/readers/update",HTTP_POST,[]{if(!authorized())return;bool ok=remoteUpload.ok;remoteUpload.ok=false;if(!ok)abortRemoteUpload();JsonDocument d;d["updated"]=ok;d["id"]=remoteUpload.id;if(!ok)d["error"]=remoteUpload.error.length()?remoteUpload.error:"Atualizacao nao iniciada";jsonReply(d,ok?200:400);},receiveRemoteUpload);
 registerWebResources();

 web.on("/api/update",HTTP_POST,[]{
  if(!authorized())return;bool ok=centralUploadStarted&&centralUploadValid&&!Update.hasError();centralUploadStarted=false;
  web.send(ok?200:400,"application/json",ok?"{\"updated\":true}":"{\"error\":\"Use o arquivo atualizado .app.bin da central\"}");
  if(ok){rebootPending=true;rebootAt=millis()+700;}
 },[]{
  auto&upload=web.upload();
  if(upload.status==UPLOAD_FILE_START){centralUploadStarted=centralUploadValid=false;if(!remoteUploadAuthorized())return;centralImageGuard.reset(0);centralUploadStarted=true;centralUploadValid=Update.begin(UPDATE_SIZE_UNKNOWN,U_FLASH);}
  else if(upload.status==UPLOAD_FILE_WRITE&&centralUploadValid){
   centralImageGuard.add(upload.buf,upload.currentSize);
   if(centralImageGuard.received>RemoteUpdate::MaximumImage||(centralImageGuard.received>=24&&!centralImageGuard.headerValid())||Update.write(upload.buf,upload.currentSize)!=upload.currentSize){Update.abort();centralUploadValid=false;}
  }else if(upload.status==UPLOAD_FILE_END&&centralUploadValid){
   if(!centralImageGuard.complete(centralImageGuard.received)||!Update.end(true)){Update.abort();centralUploadValid=false;}
  }else if(upload.status==UPLOAD_FILE_ABORTED){Update.abort();centralUploadValid=centralUploadStarted=false;}
 });
 web.onNotFound([]{if(web.method()!=HTTP_GET){errorReply("Método inválido",405);return;}String uri=web.uri();if(uri=="/")uri="/index.html";if(uri.indexOf("..")>=0){errorReply("Caminho inválido");return;}String mime=uri.endsWith(".js")?"text/javascript":uri.endsWith(".css")?"text/css":uri.endsWith(".svg")?"image/svg+xml":"text/html; charset=utf-8";
  // Somente recursos publicados; configuração e credenciais nunca são arquivos públicos.
  if(!(uri=="/index.html"||uri=="/app.js"||uri=="/device.js"||uri=="/logos.js"||uri=="/style.css"||uri.startsWith("/assets/"))){errorReply("Não encontrado",404);return;}
  File f=LittleFS.open(uri+".gz","r");if(!f){web.send(503,"text/plain","Recursos Web ausentes. Grave a imagem LittleFS correspondente.");return;}web.sendHeader("Cache-Control","no-store");web.sendHeader("X-Content-Type-Options","nosniff");web.streamFile(f,mime);f.close();});web.begin();}
void firmwareSetup(){
 Serial.begin(115200);Serial.println("Automacao Setup central generic-alpha5-central");bootAt=lastActivity=millis();bootId=esp_random();adminToken=String(esp_random(),HEX)+String(esp_random(),HEX);prefs.begin("arpgen1",false);WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setSleep(false);
 rxQueue=xQueueCreate(20,sizeof(Inbox));remoteAckQueue=xQueueCreate(4,sizeof(RemoteUpdate::Packet));radioReady=rxQueue&&remoteAckQueue&&esp_now_init()==ESP_OK;if(radioReady)esp_now_register_recv_cb(receive);
 if(CENTRAL){fsReady=LittleFS.begin(true);loadConfig();Wire.begin(21,22);oledReady=screen.begin(SSD1306_SWITCHCAPVCC,0x3c,false,false);Serial2.begin(9600,SERIAL_8N1,-1,Hardware::TxPin);pinMode(BUTTON_PIN,INPUT_PULLUP);Hardware::begin();
  homeSsid=prefs.getString("ssid","");homePassword=prefs.getString("password","");WiFi.setHostname("automacao-setup");if(homeSsid.length())WiFi.begin(homeSsid.c_str(),homePassword.c_str());else accessPoint(true);setupWeb();record("Central iniciada");
 }else{
  readerId=prefs.getUChar("id",readerId);readerModel=prefs.getUChar("model",readerModel);prefs.getBytes("central",centralMac,6);centralKnown=!macEmpty(centralMac);for(auto pin:SCART_PINS)pinMode(pin,INPUT_PULLUP);for(auto pin:GCOMP_PINS){pinMode(pin,INPUT);analogSetPinAttenuation(pin,ADC_11db);}esp_wifi_set_channel(6,WIFI_SECOND_CHAN_NONE);record("Leitor iniciado");
 }
}
void firmwareLoop(){handleInbox();sampleInputs();if(CENTRAL){web.handleClient();serviceNetwork();serviceButton();serviceSelection();serviceOled();if(savePending&&elapsed(millis(),saveAt,500))persistConfig();}else serviceReader();if(rebootPending&&int32_t(millis()-rebootAt)>=0)ESP.restart();delay(1);}


#endif
