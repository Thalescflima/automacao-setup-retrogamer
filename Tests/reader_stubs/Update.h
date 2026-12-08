#pragma once
#include "Arduino.h"
#define U_FLASH 0
struct UpdateStub {bool running=false,failBegin=false,failWrite=false,failEnd=false;size_t size=0;std::vector<uint8_t> bytes;String md5;
 bool begin(size_t n,int){if(failBegin)return false;size=n;bytes.clear();running=true;return true;}
 size_t write(uint8_t*p,size_t n){if(!running||failWrite)return 0;bytes.insert(bytes.end(),p,p+n);return n;}
 bool setMD5(const char*p){md5=p;return true;}
 bool end(bool){if(!running||failEnd||bytes.size()!=size)return false;running=false;return true;}
 void abort(){running=false;}
};inline UpdateStub Update;
