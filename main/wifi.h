#ifndef WIFI_H
#define WIFI_H

#define WIFI_AP_ID wifi_ssid
#define WIFI_AP_PASSWORD wifi_password
#define WIFI_MAX_CONNECT_RETRY 10

#include "esp_err.h"
#include "esp_wifi.h"

void wifiInit();
//esp_err_t wifi_cancel();
//void wifi_connect();
void wifiScan(wifi_ap_record_t* ret, uint16_t* number);
void wifiChangeAuth();
char* print_auth_mode(int authmode);
//void wifi_restart();

#endif