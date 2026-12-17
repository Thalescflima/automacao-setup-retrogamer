#include "../Firmware/SetupCore.h"
#include "../Firmware/RemoteUpdateCore.h"
#include <cassert>
#include <iostream>
int main(){using namespace SetupCore;
 for(unsigned role=0;role<256;role++){
  assert(!RemoteUpdate::acceptsReader(false,role));
  assert(RemoteUpdate::acceptsReader(true,role)==(role==4));
 }
 for(bool pulse:{false,true}){
  ProfileButton key;
  assert(!key.sample(false,true,0,pulse));
  int changes=0;
  for(unsigned t=100;t<=1000;t+=100){
   bool down=(t/100)%2;
   assert(!key.sample(down,true,t,pulse));
   changes+=key.sample(down,true,t+60,pulse);
  }
  assert(changes==(pulse?5:10));
  assert(!key.sample(true,false,1200,pulse));
  assert(!key.sample(true,true,1300,pulse));
 }
 Engine e;auto&m=e.modules[0];m.configured=m.online=true;m.count=11;for(int i=0;i<11;i++){m.ports[i].p1=i+1;m.ports[i].p2=i+51;}assert(e.update(0,1,1,1U<<10,0,0,false));auto chosen=e.select();assert(chosen.port==10);assert(e.profile(chosen)==111);e.mode=2;assert(e.profile(chosen)==161);m.paused=true;assert(e.select().module==-1);std::cout<<"PASS central SCART10 com VGA opcional tem onze entradas e pausa uniforme\n";
 m.paused=false;m.count=0;m.mask=0;assert(e.select().module==-1);auto&r=e.modules[1];r.configured=r.online=true;r.count=6;r.ports[2].p1=3;r.ports[2].p2=53;r.mask=4;assert(e.profile(e.select())==253);std::cout<<"PASS central sem switch coordena leitores normalmente\n";
 uint8_t image[40]={0xe9,1};memcpy(image+24,"ARPGEN01",8);image[32]=4;RemoteUpdate::ImageGuard guard;guard.reset(4);guard.add(image,40);assert(guard.complete(40));memcpy(image+24,"ARPFWOT1",8);guard.reset(4);guard.add(image,40);assert(!guard.complete(40));std::cout<<"PASS OTA da edicao pessoal recusada pelo rodape generico\n";
}
