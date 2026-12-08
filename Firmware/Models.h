#pragma once
#include <stdint.h>
#include <string.h>
#include "HardwareInputs.h"
const char* modelName(uint8_t n){switch(n){case 0:return "NONE";case 1:return "SCART6";case 2:return "SCART8";case 3:return "SCART10";case 4:return "GSCART";case 5:return "GCOMP";case 6:return "HDMI5";}return "SCART10";}
uint8_t modelNumber(const char*s){for(int i=0;i<=6;i++)if(!strcmp(s,modelName(i)))return i;return 0;}
uint8_t modelPorts(uint8_t n){return Hardware::ports(n);}
