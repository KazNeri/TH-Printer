#ifndef TCP_H
#define TCP_H

#include "esp_log.h"
#include <stdbool.h>

void tcpInit();
bool tcpSend(uint8_t* data,uint32_t len);
// void tcpClose();
// void tcpRestart();


#endif