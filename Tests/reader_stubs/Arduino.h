#pragma once
#include <cstdint>
#include <cctype>
#include <cstring>
#include <string>
#include <vector>
#include <deque>
#include <map>
#include <array>
#include <algorithm>
#define HIGH 1
#define LOW 0
#define INPUT 1
#define INPUT_PULLUP 2
#define ADC_11db 3
#define WIFI_STA 1
#define WIFI_IF_STA 0
#define WIFI_SECOND_CHAN_NONE 0
#define ESP_OK 0
#define pdTRUE 1
class String:public std::string {public:void trim(){auto start=find_first_not_of(" \t\r\n");if(start==npos){clear();return;}auto finish=find_last_not_of(" \t\r\n");*this=substr(start,finish-start+1);}using std::string::string;String():std::string(){}String(const std::string&s):std::string(s){}String(unsigned long v):std::string(std::to_string(v)){}String(unsigned int v):std::string(std::to_string(v)){}String(int v):std::string(std::to_string(v)){} };
inline String operator+(const String&a,const char*b){return String(static_cast<const std::string&>(a)+b);}
inline String operator+(const char*a,const String&b){return String(a+static_cast<const std::string&>(b));}
inline String operator+(const String&a,const String&b){return String(static_cast<const std::string&>(a)+static_cast<const std::string&>(b));}
inline uint32_t fakeNow=0;inline int levels[40]={},millivolts[40]={},modes[40]={};
inline uint32_t millis(){return fakeNow;}inline void delay(int){}inline uint32_t esp_random(){return 12345;}
inline int digitalRead(uint8_t p){return levels[p];}inline void pinMode(uint8_t p,int m){modes[p]=m;}inline void analogSetPinAttenuation(uint8_t,int){}inline int analogReadMilliVolts(uint8_t p){return millivolts[p];}
struct SerialStub {void begin(int){}void println(const String&){} };inline SerialStub Serial;
struct EspStub {bool restarted=false;void restart(){restarted=true;}};inline EspStub ESP;
struct WiFiStub {void persistent(bool){}void mode(int){}void setSleep(bool){} };inline WiFiStub WiFi;
class Preferences {public:int writes=0;std::map<std::string,std::vector<uint8_t>> values;void begin(const char*,bool){}void clear(){values.clear();}size_t putBytes(const char*k,const void*p,size_t n){auto b=static_cast<const uint8_t*>(p);values[k]={b,b+n};++writes;return n;}size_t getBytes(const char*k,void*p,size_t n){auto it=values.find(k);if(it==values.end())return 0;size_t count=std::min(n,it->second.size());memcpy(p,it->second.data(),count);return count;}uint8_t getUChar(const char*k,uint8_t def){auto it=values.find(k);return it==values.end()?def:it->second[0];}uint16_t getUShort(const char*k,uint16_t def){auto it=values.find(k);if(it==values.end()||it->second.size()!=2)return def;uint16_t result;memcpy(&result,it->second.data(),2);return result;}void putUShort(const char*k,uint16_t v){putBytes(k,&v,2);}void putUChar(const char*k,uint8_t v){putBytes(k,&v,1);} };
struct QueueStub {size_t size,capacity;std::deque<std::vector<uint8_t>> items;};using QueueHandle_t=QueueStub*;
inline QueueHandle_t xQueueCreate(int count,size_t n){return new QueueStub{n,size_t(count),{}};}inline int xQueueSend(QueueHandle_t q,const void*p,int){if(q->items.size()>=q->capacity)return 0;auto b=static_cast<const uint8_t*>(p);q->items.emplace_back(b,b+q->size);return pdTRUE;}inline int xQueueReceive(QueueHandle_t q,void*p,int){if(q->items.empty())return 0;memcpy(p,q->items.front().data(),q->size);q->items.pop_front();return pdTRUE;}
struct esp_now_recv_info_t {uint8_t src_addr[6];};struct esp_now_peer_info_t {uint8_t peer_addr[6]={};uint8_t channel=0;int ifidx=0;bool encrypt=false;};
struct Sent {std::array<uint8_t,6> mac;std::vector<uint8_t> data;};inline std::vector<Sent> sent;inline uint8_t currentChannel=0;inline std::vector<uint8_t> channels;
inline int esp_now_init(){return ESP_OK;}inline void esp_now_register_recv_cb(void(*)(const esp_now_recv_info_t*,const uint8_t*,int)){}inline bool esp_now_is_peer_exist(const uint8_t*){return true;}inline void esp_now_add_peer(const esp_now_peer_info_t*){}inline int esp_now_send(const uint8_t*mac,const uint8_t*data,size_t n){Sent s;std::copy(mac,mac+6,s.mac.begin());s.data.assign(data,data+n);sent.push_back(s);return ESP_OK;}inline void esp_wifi_set_channel(uint8_t channel,int){currentChannel=channel;channels.push_back(channel);}
