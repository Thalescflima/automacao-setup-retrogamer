#pragma once
#include <stdint.h>
#include <stddef.h>
namespace SetupCore {
constexpr int Modules=9,Ports=11;
inline bool newer(uint32_t a,uint32_t b){return int32_t(a-b)>0;}
inline bool elapsed(uint32_t now,uint32_t then,uint32_t ms){return uint32_t(now-then)>=ms;}
struct Policy {bool excluded=false,paused=false;uint8_t child=0,p1=1,p2=51;};
struct Module {bool configured=false,paused=false,online=false;uint8_t count=0;uint16_t mask=0;bool activationKnown[Ports]={};uint64_t activated[Ports]={};uint32_t lastSeen=0,session=0,seq=0;bool initialized=false;Policy ports[Ports];};
struct Selection {int8_t module=-1,port=-1;bool operator==(const Selection&o)const{return module==o.module&&port==o.port;}bool operator!=(const Selection&o)const{return !(*this==o);}};
struct Engine {
 Module modules[Modules];bool paused=false;uint8_t mode=1;uint64_t clock=0;uint32_t lastClock=0;
 void tick(uint32_t now){clock+=uint32_t(now-lastClock);lastClock=now;}
 bool path(int m,uint16_t visited=0)const {
  if(m<0||m>=Modules||(visited&(1<<m)))return false;
  const auto&x=modules[m];if(!x.configured||!x.online)return false;
  visited|=1<<m;
  for(int parent=0;parent<Modules;parent++)for(int p=0;p<modules[parent].count;p++)if(modules[parent].ports[p].child==m+1){
   if(!path(parent,visited)||modules[parent].paused||modules[parent].ports[p].paused||!(modules[parent].mask&(1<<p)))return false;
  }
  return true;
 }
 bool eligible(int m,int p)const {const auto&x=modules[m];return !paused&&p<x.count&&path(m)&&!x.paused&&!x.ports[p].excluded&&!x.ports[p].paused&&!x.ports[p].child&&(x.mask&(1<<p));}
 bool update(int m,uint32_t session,uint32_t seq,uint16_t mask,uint32_t when,uint32_t now,bool event){
  if(m<0||m>=Modules)return false;
  tick(now);auto&x=modules[m];
  bool restart=!x.initialized||x.session!=session;
  if(!restart&&!newer(seq,x.seq))return false;
  x.lastSeen=now;x.online=true;
  uint16_t rising=mask&~x.mask;x.mask=mask&((1U<<x.count)-1);
  if(!restart&&event)for(int p=0;p<x.count;p++)if(rising&(1<<p)){int32_t age=int32_t(now-when);x.activated[p]=age<=0?clock:(clock>=uint32_t(age)?clock-uint32_t(age):0);x.activationKnown[p]=true;}
  if(restart){for(int p=0;p<x.count;p++){x.activated[p]=0;x.activationKnown[p]=false;}}
  x.session=session;x.seq=seq;x.initialized=true;return true;
 }
 Selection select()const {Selection best;uint64_t rank=0;bool ranked=false;for(int m=0;m<Modules;m++)for(int p=0;p<modules[m].count;p++)if(eligible(m,p)){
  uint64_t t=modules[m].activated[p];bool known=modules[m].activationKnown[p];if(best.module<0||(known&&(!ranked||t>rank))){best={int8_t(m),int8_t(p)};rank=t;ranked=known;}
 }return best;}
 uint16_t profile(Selection s)const {if(s.module<0)return 0;const auto&p=modules[s.module].ports[s.port];return (s.module+1)*100+(mode==2?p.p2:p.p1);}
};
// Normaliza a polaridade de cada entrada SCART e rejeita selecao ambigua.
inline uint16_t scartPresence(uint16_t highLevels,uint8_t count,uint16_t activeHighMask=0){
 uint16_t used=(1U<<count)-1;
 uint16_t active=uint16_t(~(highLevels^activeHighMask))&used;
 return active&&(active&(active-1))?0:active;
}
struct Debounce {uint16_t stable=0,candidate=0;uint32_t since=0;bool ready=false;bool sample(uint16_t v,uint32_t now,uint32_t wait=80){if(v!=candidate){candidate=v;since=now;}if(elapsed(now,since,wait)&&(!ready||stable!=candidate)){stable=candidate;ready=true;return true;}return false;}};
// A posicao inicial ou a habilitacao nunca escolhem um perfil. Cada borda estabilizada alterna o modo atual.
inline uint8_t alternateMode(uint8_t mode){return mode==1?2:1;}
struct ProfileButton {
 Debounce debounce;bool initialized=false,enabled=false;
 bool sample(bool pressed,bool active,uint32_t now){
  if(!initialized||active!=enabled){initialized=true;enabled=active;debounce.stable=debounce.candidate=pressed?1:0;debounce.since=now;debounce.ready=true;return false;}
  return debounce.sample(pressed?1:0,now,50)&&enabled;
 }
};
// VGA: ativo enquanto houve nível alto nos últimos `hold` ms. Aceita nível de presença ou pulsos de sync,
// que amostrados a cada ~1 ms nunca ficariam 80 ms estáveis no Debounce.
struct PulseHold {uint32_t seen=0;bool ever=false;bool sample(bool high,uint32_t now,uint32_t hold=200){if(high){seen=now;ever=true;}return ever&&!elapsed(now,seen,hold);}};
// Teste serial temporario: NEW, CURRENT apos 300 ms, keepalive e retorno automatico.
struct SvsTest {
 bool active=false;uint16_t profile=0;uint8_t phase=0;uint32_t started=0,last=0;
 bool start(uint16_t p,uint32_t now){if(p<1||p>999)return false;profile=p;started=last=now;phase=0;active=true;return true;}
 void stop(){active=false;phase=0;}
 uint8_t tick(uint32_t now){
  if(!active)return 0;
  if(elapsed(now,started,60000)){stop();return 3;}
  if(!phase){phase=1;last=now;return 1;}
  if((phase==1&&elapsed(now,last,300))||(phase==2&&elapsed(now,last,2000))){phase=2;last=now;return 2;}
  return 0;
 }
};
struct WifiPolicy {uint32_t lost=0;bool wasOnline=false;bool wantsAp(uint32_t now,bool configured,bool online){if(online){wasOnline=true;lost=now;return false;}if(wasOnline){lost=now;wasOnline=false;}return !configured||elapsed(now,lost,20000);}};
// Autotravante: oito alternâncias em oito segundos armam a restauração.
// O gesto só arma a confirmação; exige outro ciclo de 2 alternâncias em 10 s.
struct ResetGesture {uint32_t started=0,armedAt=0;uint8_t changes=0,confirmChanges=0;bool armed=false;bool change(uint32_t now){if(armed){if(elapsed(now,armedAt,10000)){clear();return false;}return ++confirmChanges>=2;}if(!changes||elapsed(now,started,8000)){started=now;changes=0;}if(++changes>=8){armed=true;armedAt=now;}return false;}void clear(){changes=confirmChanges=0;armed=false;}};
}
