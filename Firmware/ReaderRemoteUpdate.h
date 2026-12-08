#pragma once
#include <Update.h>
auto& readerFlash=Update;
#include "RemoteUpdateCore.h"
// Called from the loop only; radio callbacks merely enqueue packets.
struct ReaderRemoteUpdater {
 bool active=false,committed=false;uint32_t session=0,expected=1,total=0,written=0,lastAt=0,rebootAt=0;
 uint32_t lastSequence=0,lastResult=RemoteUpdate::Invalid;uint8_t lastKind=0;
 RemoteUpdate::ImageGuard guard;
 bool timedOut(uint32_t now){if(active&&uint32_t(now-lastAt)>=RemoteUpdate::TimeoutMs){readerFlash.abort();active=false;return true;}return false;}
 void stop(){if(active)readerFlash.abort();active=false;}
 uint32_t accept(const RemoteUpdate::Packet&p,uint8_t ownRole,uint32_t now){using namespace RemoteUpdate;
  timedOut(now);
  if(!valid(p))return Invalid;
  if(p.role!=ownRole)return WrongRole;
  if(p.session==session&&p.sequence==lastSequence&&p.kind==lastKind){lastAt=now;return lastResult;}
  uint32_t result=Ok;
  if(p.kind==Begin){
   if(committed||active)return Busy;
   if(p.sequence||p.length||p.value<24||p.value>MaximumImage)return Size;
   if(!readerFlash.begin(p.value,U_FLASH))return Flash;
   session=p.session;total=p.value;written=0;expected=1;active=true;guard.reset(ownRole);
  }else{
   if(p.session!=session||!active)return Expired;
   if(p.kind==Abort){stop();return Ok;}
   if(p.sequence!=expected)return Sequence;
   if(p.kind==Data){
    if(!p.length||p.value!=written||p.length>total-written){stop();result=Size;}
    else {guard.add(p.data,p.length);if(guard.received>=24&&!guard.headerValid()){stop();result=Invalid;}
     else if(readerFlash.write(const_cast<uint8_t*>(p.data),p.length)!=p.length){stop();result=Flash;}
     else {written+=p.length;expected++;}}
   }else if(p.kind==End){
    if(p.value!=total||written!=total||!guard.complete(total)||!md5Text(p.data,p.length)){stop();result=Integrity;}
    else {char digest[33];memcpy(digest,p.data,32);digest[32]=0;
     if(!readerFlash.setMD5(digest)||!readerFlash.end(false)){stop();result=Integrity;}
     else {active=false;committed=true;rebootAt=now+1500;expected++;}}
   }else result=Invalid;
  }
  lastAt=now;lastSequence=p.sequence;lastKind=p.kind;lastResult=result;return result;
 }
 bool shouldReboot(uint32_t now)const{return committed&&int32_t(now-rebootAt)>=0;}
};
