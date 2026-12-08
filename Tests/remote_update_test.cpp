#include "../Firmware/ReaderRemoteUpdate.h"
#include <cassert>
#include <iostream>
using namespace RemoteUpdate;
Packet seal(Packet p){p.crc=checksum(p);return p;}
std::vector<uint8_t> image(uint8_t role){std::vector<uint8_t>b(216,0);b[0]=0xe9;b[1]=6;const char*m="ARPGEN01";for(int i=0;i<8;i++)b[200+i]=m[i];b[208]=role;return b;}
Packet begin(uint32_t id=1){Packet p;p.kind=Begin;p.role=4;p.session=id;p.value=216;return seal(p);}
Packet data(const std::vector<uint8_t>&b,size_t at,size_t n,uint32_t seq){Packet p;p.kind=Data;p.role=4;p.session=1;p.sequence=seq;p.value=at;p.length=n;memcpy(p.data,b.data()+at,n);return seal(p);}
Packet end(){Packet p;p.kind=End;p.role=4;p.session=1;p.sequence=3;p.value=216;p.length=32;memset(p.data,'0',32);return seal(p);}
void fill(ReaderRemoteUpdater&u,const std::vector<uint8_t>&b){assert(u.accept(begin(),4,0)==Ok);assert(u.accept(data(b,0,160,1),4,10)==Ok);assert(u.accept(data(b,160,56,2),4,20)==Ok);}
int main(){int n=0;auto pass=[&](const char*s){n++;std::cout<<"PASS "<<s<<"\n";};auto b=image(4);
 Packet p=begin();assert(sizeof(p)<=250&&valid(p));p.data[0]^=1;assert(!valid(p));pass("formato ESP-NOW e integridade de pacote");
 ImageGuard g;g.reset(4);for(auto x:b)g.add(&x,1);assert(g.complete(b.size()));g.reset(2);g.add(b.data(),b.size());assert(!g.complete(b.size()));pass("rodape identifica destino mesmo fragmentado byte a byte");
 ReaderRemoteUpdater u;Update=UpdateStub{};assert(u.accept(begin(),4,0)==Ok);auto first=data(b,0,160,1);assert(u.accept(first,4,10)==Ok);assert(Update.bytes.size()==160);assert(u.accept(first,4,20)==Ok&&Update.bytes.size()==160);pass("retransmissao idempotente nao duplica gravacao");
 auto wrong=data(b,160,56,7);assert(u.accept(wrong,4,30)==Sequence&&u.written==160);wrong=data(b,160,56,2);wrong.session=2;wrong=seal(wrong);assert(u.accept(wrong,4,30)==Expired&&u.active);pass("sequencia e sessao impedem mistura de transferencias");
 wrong=data(b,160,56,2);wrong.role=2;wrong=seal(wrong);assert(u.accept(wrong,4,30)==WrongRole);assert(u.accept(data(b,160,56,2),4,40)==Ok);assert(u.accept(end(),4,50)==Ok&&u.committed&&!u.active);assert(!u.shouldReboot(1549)&&u.shouldReboot(1550));assert(u.accept(end(),4,60)==Ok);pass("conclusao confirmada, ACK final repetivel e reinicio adiado");
 u=ReaderRemoteUpdater{};Update=UpdateStub{};assert(u.accept(begin(),4,0)==Ok);assert(!u.timedOut(14999));assert(u.timedOut(15000)&&!Update.running&&!u.committed);pass("interrupcao por timeout nao ativa imagem parcial");
 u=ReaderRemoteUpdater{};Update=UpdateStub{};fill(u,image(2));assert(u.accept(end(),4,30)==Integrity&&!u.committed&&!Update.running);pass("binario de outro tipo de leitor recusado antes de ativar");
 u=ReaderRemoteUpdater{};Update=UpdateStub{};auto bad=image(4);bad[12]=5;assert(u.accept(begin(),4,0)==Ok);assert(u.accept(data(bad,0,160,1),4,10)==Invalid&&!u.active);pass("imagem para chip diferente recusada");
 u=ReaderRemoteUpdater{};Update=UpdateStub{};p=begin();p.value=MaximumImage+1;p=seal(p);assert(u.accept(p,4,0)==Size&&!Update.running);p=begin();assert(u.accept(p,2,0)==WrongRole);pass("limites de particao e papel do destinatario");
 u=ReaderRemoteUpdater{};Update=UpdateStub{};fill(u,b);p=end();p.data[0]='z';p=seal(p);assert(u.accept(p,4,30)==Integrity&&!u.committed);pass("digest final precisa ter formato valido");
 u=ReaderRemoteUpdater{};Update=UpdateStub{};assert(u.accept(begin(),4,0)==Ok);Update.failWrite=true;assert(u.accept(data(b,0,160,1),4,10)==Flash&&!u.active);pass("falha de Flash cancela sem ativacao");
 u=ReaderRemoteUpdater{};Update=UpdateStub{};fill(u,b);Update.failEnd=true;assert(u.accept(end(),4,30)==Integrity&&!u.committed);pass("falha da verificacao interna nao reinicia no novo firmware");
 u=ReaderRemoteUpdater{};Update=UpdateStub{};assert(u.accept(begin(),4,0)==Ok);p=begin(2);assert(u.accept(p,4,1)==Busy);p=begin();p.kind=Abort;p.sequence=1;p=seal(p);assert(u.accept(p,4,2)==Ok&&!u.active);pass("transferencias simultaneas e cancelamento explicito");
 std::cout<<n<<" testes de atualizacao remota aprovados\n";
}
