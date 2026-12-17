#pragma once
// Separate from the portable configuration, including its backup.
static String randomCode(){
 char out[33];
 for(int i=0;i<4;i++)snprintf(out+8*i,9,"%08x",unsigned(esp_random()));
 return String(out);
}
static void initAccess(){
 adminToken=randomCode();
 accessKey=prefs.getString("adminKey","");
 if(accessKey.length()!=32){accessKey=randomCode();prefs.putString("adminKey",accessKey);}
 Serial.println("Chave da central: "+accessKey);
 JsonDocument d;
 deserializeJson(d,prefs.getString("localNet","{}"));
 apName=d["ap"]|"Automacao-Setup";
 apPassword=d["pass"]|"Setup1234";
 hostName=d["host"]|"automacao-setup";
 pulse=d["pulse"]|true;
}
static void registerAccess(){
 web.on("/api/login",HTTP_POST,[]{
   static uint32_t lastFail=0;
   if(lastFail&&!elapsed(millis(),lastFail,1500)){errorReply("Aguarde 2 segundos",429);return;}
   JsonDocument d;
   if(web.header("Origin")!=String("http://")+web.hostHeader()||
      web.arg("plain").length()>160||deserializeJson(d,web.arg("plain"))||
      accessKey.length()!=32||accessKey!=String(d["key"]|"")){
     lastFail=millis();errorReply("Confira a chave da central",403);return;
   }
   d.clear();d["token"]=adminToken;
   web.sendHeader("Cache-Control","no-store");jsonReply(d);
 });
 web.on("/api/local",HTTP_POST,[]{
   if(!authorized())return;
   JsonDocument d;
   if(web.arg("plain").length()>600||deserializeJson(d,web.arg("plain"))||!d["pulse"].is<bool>()){
     errorReply("Dados inválidos");return;
   }
   String ap=d["ap"]|"",host=d["host"]|"",pass=d["pass"]|"";
   ap.trim();host.trim();host.toLowerCase();
   if(!pass.length())pass=apPassword;
   if(!ap.length()||ap.length()>32||pass.length()<8||pass.length()>63||
      !host.length()||host.length()>63||host.startsWith("-")||host.endsWith("-")){
     errorReply("Confira o nome da rede, a senha e o endereço local");return;
   }
   for(char c:host)if(!(c>='a'&&c<='z')&&!(c>='0'&&c<='9')&&c!='-'){
     errorReply("Use apenas letras sem acentos, números e hífen no endereço");return;
   }
   bool momentary=d["pulse"];
   d.clear();d["ap"]=ap;d["host"]=host;d["pass"]=pass;d["pulse"]=momentary;
   String json;serializeJson(d,json);
   if(prefs.putString("localNet",json)!=json.length()){errorReply("Falha ao salvar",500);return;}
   web.send(200,"application/json","{}");rebootPending=true;rebootAt=millis()+900;
 });
}
