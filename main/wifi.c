#include "wifi.h"
#include "esp_err.h"
#include "esp_log.h"
#include <string.h>
#include "tcp.h"
#include "web_server.h"

#include "iic1602.h"

bool isConnect = false;
bool isInit    = false;
bool isGotIP   = false;
static wifi_config_t WifiCfg;
static esp_netif_t* StaNetif = NULL;
uint8_t wifi_ip[20];

void wifiSetConfig() 
{
    extern uint8_t wifi_ssid[];
    extern uint8_t wifi_password[];
    extern uint8_t device_name[];
    extern uint8_t wifi_authmode;
    esp_netif_set_hostname(StaNetif, (const char*)device_name);
    WifiCfg.sta.threshold.authmode = wifi_authmode;
    strcpy((char*)WifiCfg.sta.ssid,(const char*)wifi_ssid);
    strcpy((char*)WifiCfg.sta.password,(const char*)wifi_password);
    ESP_LOGI(__func__,"SSID: %s, Password: %s",wifi_ssid, wifi_password);
    esp_wifi_set_config(ESP_IF_WIFI_STA, &WifiCfg);
}


static void wifi_event_handler(void *arg, esp_event_base_t event_base,
    int32_t event_id, void *event_data) 
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        isInit = true;
        printConsoleAuto("wifi_sta start");
        esp_wifi_connect();

    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        isConnect = false;
        wifi_ip[0] = 0x00;
        isGotIP = false;
        httpServerStop();
        printConsoleAuto("wifi_sta disconnect");
        esp_wifi_connect();
        
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_STOP) {
        isInit = false;
        wifi_ip[0] = 0x00;
        isGotIP = false;
        printConsoleAuto("wifi_sta stop");
        httpServerStop();
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
    ip_event_got_ip_t *event = (ip_event_got_ip_t *) event_data;
        ESP_LOGI(__func__, "Got IP:" IPSTR, IP2STR(&event->ip_info.ip));
        uint8_t temp[20];
        sprintf((char*)temp,IPSTR,IP2STR(&event->ip_info.ip));
        strcpy((char*)wifi_ip,(char*)temp);
        isGotIP = true;
        printConsoleAuto("gotIP!");
        printConsoleAuto(IPSTR,IP2STR(&event->ip_info.ip));
        tcpInit();
        httpServerStart();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_CONNECTED) {
        isConnect = true;
        printConsoleAuto("wifi_sta connect");
    }

}

void wifiInit() 
{
    ESP_ERROR_CHECK(esp_netif_init());
    // esp_event_loop_create_default();
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    StaNetif = esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    wifiSetConfig();
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, 
        ESP_EVENT_ANY_ID, 
        &wifi_event_handler, 
        NULL, 
        NULL
    ));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT, 
        IP_EVENT_STA_GOT_IP, 
        &wifi_event_handler, 
        NULL, 
        NULL
    ));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_LOGI(__func__,"Wifi start");
    printConsoleAuto("wifi start");
}

void wifiChangeAuth() 
{
    ESP_ERROR_CHECK(esp_wifi_disconnect());
    wifiSetConfig();
    ESP_ERROR_CHECK(esp_wifi_connect());
}

void wifiScan(wifi_ap_record_t* ret, uint16_t* number) 
{
    if(!isInit) {
        *number = 0;
        return;
    } 
    if (!isGotIP) {
        ESP_ERROR_CHECK(esp_wifi_disconnect());
        ESP_ERROR_CHECK(esp_wifi_scan_start(NULL, true));
        ESP_ERROR_CHECK(esp_wifi_scan_get_ap_records(number, ret));
        ESP_ERROR_CHECK(esp_wifi_connect());
    } else {
        ESP_ERROR_CHECK(esp_wifi_scan_start(NULL, true));
        ESP_ERROR_CHECK(esp_wifi_scan_get_ap_records(number, ret));
    }
}

char* print_auth_mode(int authmode)
{
    switch (authmode) {
    case WIFI_AUTH_OPEN:
        return "OPEN"; 
        break;
    case WIFI_AUTH_OWE:
        return "OWE";
        break;
    case WIFI_AUTH_WEP:
        return "WEP";
        break;
    case WIFI_AUTH_WPA_PSK:
        return "WPA_PSK";
        break;
    case WIFI_AUTH_WPA2_PSK:
        return "WPA2_PSK";
        break;
    case WIFI_AUTH_WPA_WPA2_PSK:
        return "WPA_WPA2_PSK";
        break;
    case WIFI_AUTH_ENTERPRISE:
        return "AUTH_ENTERPRISE";
        break;
    case WIFI_AUTH_WPA3_PSK:
        return "WPA3_PSK";
        break;
    case WIFI_AUTH_WPA2_WPA3_PSK:
        return "WPA2_WPA3_PSK";
        break;
    case WIFI_AUTH_WPA3_ENT_192:
        return "WPA3_ENT_192";
        break;
    default:
        return "UNKNOWN";
        break;
    }
}