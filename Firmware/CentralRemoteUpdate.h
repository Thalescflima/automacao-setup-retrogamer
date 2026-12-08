#pragma once
#include <MD5Builder.h>
// Included after normal inbox processing, so heartbeats continue while waiting for OTA ACKs.
struct RemoteUploadState {
 bool active=false,ok=false;int id=0;uint8_t role=0,mac[6]={};uint32_t session=0,sequence=0,total=0,sent=0;
 String error;MD5Builder digest;
} remoteUpload;
bool sendRemotePacket(RemoteUpdate::Packet packet){
 packet.crc=RemoteUpdate::checksum(packet);
 RemoteUpdate::Packet ack;while(xQueueReceive(remoteAckQueue,&ack,0)==pdTRUE){}
 for(int attempt=0;attempt<4;attempt++){
  addPeer(remoteUpload.mac);esp_now_send(remoteUpload.mac,reinterpret_cast<const uint8_t*>(&packet),sizeof(packet));
  uint32_t start=millis();while(uint32_t(millis()-start)<350){
   handleInbox();
   while(xQueueReceive(remoteAckQueue,&ack,0)==pdTRUE){
    if(ack.session!=packet.session||ack.sequence!=packet.sequence||ack.role!=packet.role)continue;
    if(ack.value!=RemoteUpdate::Ok){
     switch(ack.value){
      case RemoteUpdate::WrongRole:remoteUpload.error="Arquivo destinado a outro tipo de leitor";break;
      case RemoteUpdate::Busy:remoteUpload.error="Leitor ocupado ou reiniciando; aguarde e tente novamente";break;
      case RemoteUpdate::Size:remoteUpload.error="Tamanho de arquivo incompativel com o leitor";break;
      case RemoteUpdate::Flash:remoteUpload.error="O leitor nao conseguiu gravar a atualizacao";break;
      case RemoteUpdate::Integrity:remoteUpload.error="O leitor recusou um arquivo incompleto ou incompativel";break;
      default:remoteUpload.error="Transferencia nao confirmada; verifique o leitor e tente novamente";break;
     }
     return false;
    }
    return true;
   }
   delay(1);
  }
 }
 remoteUpload.error="Leitor nao confirmou recebimento. Confira o retorno do dispositivo antes de repetir.";return false;
}
void abortRemoteUpload(){
 if(remoteUpload.active){RemoteUpdate::Packet p;p.kind=RemoteUpdate::Abort;p.role=remoteUpload.role;p.session=remoteUpload.session;p.sequence=remoteUpload.sequence+1;p.crc=RemoteUpdate::checksum(p);esp_now_send(remoteUpload.mac,reinterpret_cast<const uint8_t*>(&p),sizeof(p));}
 remoteUpload.active=false;
}
bool remoteUploadAuthorized(){String origin=web.header("Origin");return web.header("X-Setup-Token")==adminToken&&(!origin.length()||origin==String("http://")+web.hostHeader());}
void receiveRemoteUpload(){
 auto&upload=web.upload();
 if(upload.status==UPLOAD_FILE_START){
  abortRemoteUpload();remoteUpload.ok=false;remoteUpload.error="";remoteUpload.sent=remoteUpload.sequence=0;
  if(!remoteUploadAuthorized()){remoteUpload.error="Sessao ou origem invalida";return;}
  int id=web.arg("id").toInt();uint32_t size=web.arg("size").toInt();
  if(id<2||id>9||!moduleConfig(id)||!engine.modules[id-1].online||macEmpty(peerMac[id-1])){remoteUpload.error="Leitor indisponivel";return;}
  if(!readerOtaCapable[id-1]||readerFirmwareRole[id-1]<1||readerFirmwareRole[id-1]>3){remoteUpload.error="Este leitor precisa receber o suporte remoto por USB uma vez";return;}
  if(size<24||size>RemoteUpdate::MaximumImage){remoteUpload.error="Use somente a aplicacao .app.bin do leitor";return;}
  remoteUpload.id=id;remoteUpload.role=readerFirmwareRole[id-1];memcpy(remoteUpload.mac,peerMac[id-1],6);memcpy(remoteAckMac,remoteUpload.mac,6);remoteUpload.total=size;remoteUpload.session=esp_random();if(!remoteUpload.session)remoteUpload.session=1;
  remoteUpload.digest.begin();remoteUpload.active=true;
  RemoteUpdate::Packet p;p.kind=RemoteUpdate::Begin;p.role=remoteUpload.role;p.session=remoteUpload.session;p.value=size;
  if(!sendRemotePacket(p))abortRemoteUpload();else record("Atualizacao remota iniciada no modulo "+String(id));
 }else if(upload.status==UPLOAD_FILE_WRITE){
  if(!remoteUpload.active)return;
  for(size_t at=0;at<upload.currentSize;){
   size_t n=upload.currentSize-at;if(n>RemoteUpdate::Payload)n=RemoteUpdate::Payload;
   if(n>remoteUpload.total-remoteUpload.sent){remoteUpload.error="Tamanho do arquivo diferente do informado";abortRemoteUpload();return;}
   RemoteUpdate::Packet p;p.kind=RemoteUpdate::Data;p.role=remoteUpload.role;p.session=remoteUpload.session;p.sequence=++remoteUpload.sequence;p.value=remoteUpload.sent;p.length=n;memcpy(p.data,upload.buf+at,n);
   if(!sendRemotePacket(p)){abortRemoteUpload();return;}
   remoteUpload.digest.add(upload.buf+at,n);remoteUpload.sent+=n;at+=n;
  }
 }else if(upload.status==UPLOAD_FILE_END){
  if(!remoteUpload.active)return;
  if(remoteUpload.sent!=remoteUpload.total){remoteUpload.error="Arquivo incompleto";abortRemoteUpload();return;}
  remoteUpload.digest.calculate();String digest=remoteUpload.digest.toString();
  RemoteUpdate::Packet p;p.kind=RemoteUpdate::End;p.role=remoteUpload.role;p.session=remoteUpload.session;p.sequence=++remoteUpload.sequence;p.value=remoteUpload.total;p.length=32;memcpy(p.data,digest.c_str(),32);
  if(!sendRemotePacket(p)){abortRemoteUpload();return;}
  remoteUpload.ok=true;remoteUpload.active=false;record("Imagem verificada no leitor "+String(remoteUpload.id)+"; aguardando reinicio");
 }else if(upload.status==UPLOAD_FILE_ABORTED){remoteUpload.error="Envio interrompido";abortRemoteUpload();}
}
