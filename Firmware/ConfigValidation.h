#pragma once
#include <ArduinoJson.h>
#include "Models.h"
const char* validateConfig(JsonDocument&d){
 if(d["version"].as<int>()!=2||!d["modules"].is<JsonArray>()||d["modules"].size()<1||d["modules"].size()>9)return "Formato de backup incompatível";
 if(!d["mode"].is<int>()||d["mode"].as<int>()<1||d["mode"].as<int>()>2)return "Modo inválido";
 for(const char*k:{"paused","oled","wake","button"})if(!d[k].is<bool>())return "Opção booleana inválida";
 if(d["modeNames"].size()!=2)return "Dois nomes de modo são necessários";
 for(JsonVariant n:d["modeNames"].as<JsonArray>())if(!n.is<const char*>()||!strlen(n.as<const char*>())||strlen(n.as<const char*>())>80)return "Nome do modo inválido";
 for(const char*k:{"brightness","sleep","startup"})if(!d[k].is<int>()||d[k].as<int>()<0)return "Temporização inválida";
 if(d["brightness"].as<int>()>255||d["sleep"].as<int>()>3600||d["startup"].as<int>()>30000)return "Temporização fora do limite";
 if(!d["automationName"].is<const char*>()||!strlen(d["automationName"]|"")||strlen(d["automationName"]|"")>240)return "Nome da automacao invalido";
 String checkedName=d["automationName"]|"";checkedName.trim();if(!checkedName.length())return "Nome da automacao vazio";
 if(!d["vgaEnabled"].is<bool>())return "Opcao VGA invalida";
 uint16_t ids=0;int parent[Modules];for(int&i:parent)i=-1;
 for(JsonObject m:d["modules"].as<JsonArray>()){
  if(!m["id"].is<int>())return "Identidade inválida";int id=m["id"];if(id<1||id>9||(ids&(1<<id)))return "Identidade repetida ou fora da faixa";ids|=1<<id;
  uint8_t model=modelNumber(m["model"]|"");if((!model&&strcmp(m["model"]|"","NONE"))||(!model&&id!=1))return "Modelo inválido";
  if(!m["name"].is<const char*>()||!strlen(m["name"]|"")||strlen(m["name"]|"")>120||!m["paused"].is<bool>())return "Nome/estado do módulo inválido";
  if(!m["activeHigh"].is<bool>()||!m["thresholdMv"].is<int>()||m["thresholdMv"].as<int>()<100||m["thresholdMv"].as<int>()>3300)return "Leitura eletrica invalida";
  if(!m["ports"].is<JsonArray>()||m["ports"].size()!=size_t(modelPorts(model)+(id==1&&(d["vgaEnabled"]|false)?1:0)))return "Quantidade de entradas inválida";
  for(JsonObject p:m["ports"].as<JsonArray>()){
   if(!p["p1"].is<int>()||!p["p2"].is<int>()||p["p1"].as<int>()<1||p["p1"].as<int>()>49||p["p2"].as<int>()<51||p["p2"].as<int>()>99)return "SVS fora da faixa";
   for(const char*k:{"name","console","icon","note"})if(!p[k].is<const char*>()||strlen(p[k]|"")>500)return "Texto da entrada inválido";
   for(const char*k:{"signal","description"})if(!p[k].isNull()&&(!p[k].is<const char*>()||strlen(p[k]|"")>500))return "Descrição inválida";
   if(!p["excluded"].is<bool>()||!p["paused"].is<bool>()||!p["child"].is<int>())return "Estado da entrada inválido";
   int child=p["child"];if(child<0||child>9)return "Cascata inválida";
   if(child){if(!(p["excluded"]|false)||child==1||parent[child-1]!=-1)return "Cascata deve ser excluída e ter um único caminho";parent[child-1]=id-1;}
  }
 }
 if(!(ids&2))return "Central ausente";
 for(int i=0;i<9;i++){int n=i;uint16_t visited=0;while(parent[n]>=0){if(visited&(1<<n))return "Ciclo na cascata";visited|=1<<n;n=parent[n];if(!(ids&(1<<(n+1))))return "Pai inexistente";}if(parent[i]>=0&&!(ids&(1<<(i+1))))return "Filho inexistente";}
 return nullptr;
}
