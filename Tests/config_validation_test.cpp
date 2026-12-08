#define PROGMEM
#include "Arduino.h"
#include "../Firmware/SetupCore.h"
using namespace SetupCore;
#include "../Firmware/ConfigValidation.h"
#include "../Firmware/Defaults.h"
#include <cassert>
#include <iostream>
void valid(JsonDocument&d){auto error=validateConfig(d);if(error)std::cerr<<error<<"\n";assert(!error);}
void defaults(JsonDocument&d){assert(!deserializeJson(d,DEFAULT_CONFIG));}
void configure(JsonDocument&d,const char*model,bool vga){auto m=d["modules"][0];m["model"]=model;d["vgaEnabled"]=vga;auto ports=m["ports"].to<JsonArray>();for(int i=0;i<modelPorts(modelNumber(model))+int(vga);i++){auto p=ports.add<JsonObject>();p["name"]="Console";p["console"]="Personalizado";p["icon"]="";p["note"]="";p["p1"]=i+1;p["p2"]=i+51;p["excluded"]=p["paused"]=false;p["child"]=0;}}
int main(){JsonDocument d;defaults(d);valid(d);assert(strcmp(d["automationName"],"Thales Câmara")==0);std::cout<<"PASS validador real aceita padrao sem switch e nome do autor\n";
 for(const char*model:{"NONE","SCART6","SCART8","SCART10","GSCART","GCOMP","HDMI5"})for(bool vga:{false,true}){defaults(d);configure(d,model,vga);valid(d);}std::cout<<"PASS validador real aceita todos os modelos centrais e VGA opcional\n";
 defaults(d);d["automationName"]="Minha Sala";valid(d);d["automationName"]="   ";assert(validateConfig(d));d["automationName"]=nullptr;assert(validateConfig(d));std::cout<<"PASS nome editavel com rejeicao de vazio ou tipo invalido\n";
 defaults(d);d["version"]=1;assert(validateConfig(d));defaults(d);configure(d,"SCART10",true);d["modules"][0]["ports"][0]["p1"]=50;assert(validateConfig(d));defaults(d);d["modules"][0]["thresholdMv"]=3301;assert(validateConfig(d));std::cout<<"PASS backup pessoal, SVS fora da faixa e limiar invalido recusados\n";
}
