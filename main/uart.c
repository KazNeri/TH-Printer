#include <stdio.h>  
#include <stdlib.h>  
#include <string.h>  
#include <stdbool.h> 
#include <regex.h>
#include "freertos/FreeRTOS.h"  
#include "freertos/task.h"  
#include "freertos/queue.h"  
#include "driver/uart.h" 
#include "esp_log.h"
#include "sys/time.h"

#include "uart.h"
#include "wifi.h"
#include "flash.h"
#include "tcp.h"

#include "iic1602.h"

static TaskHandle_t uartHandle = NULL;
QueueHandle_t UartQueue = NULL;
QueueHandle_t Uart1Queue = NULL;
// void uart1_recv_deamon()
// {
//     uint8_t recvBuf[64] = {0x00};
//     while (true)
//     {
//         int16_t size = uart_read_bytes(UART_NUM_0, recvBuf, 64, 50/portTICK_PERIOD_MS);
//     }
// }

// void uart1_init()
// {
//     uart_config_t uartConfig = {
//         .baud_rate = 115200,
//         .data_bits = UART_DATA_8_BITS,
//         .flow_ctrl = UART_HW_FLOWCTRL_CTS_RTS,
//         //.flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
//         .parity = UART_PARITY_DISABLE,
//         .stop_bits = UART_STOP_BITS_1,
//         .rx_flow_ctrl_thresh = 1,
//     };
//     ESP_ERROR_CHECK(uart_param_config(UART_NUM_0, &uartConfig));
//     uart_set_pin(UART_NUM_0, UART1_TXD, UART1_RXD, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
//     uart_driver_install(UART_NUM_0, 512, 512, 10, &UartQueue, 0);
//     uart_set_rx_timeout(UART_NUM_0,UART_TIMEOUT_CHAR);
// }
void uart1_send(uint8_t *data,uint32_t length)
{
    uart_write_bytes(UART_NUM_1, (const char *)data, length);
}


void uart1EventTask()
{
    uart_event_t UartEvent;
    uint8_t RecvBuf[256];
    size_t RecvLen = 0;
    while (true) {
        if (xQueueReceive(Uart1Queue,&UartEvent,portMAX_DELAY)) {
            switch (UartEvent.type) {
                case UART_DATA:
                    uart_get_buffered_data_len(UART_NUM_1,&RecvLen);
                    if (RecvLen > 0) {
                        RecvLen = uart_read_bytes(UART_NUM_1,RecvBuf,RecvLen,0);
                        RecvBuf[RecvLen] = 0;
                        tcpSend(RecvBuf, RecvLen);
                        //printConsoleAuto("\nRecv: %s", RecvBuf);
                    }
                    break;
                    default:
                    break;
            }
        }
    }
}

void uart1Init()
{
    extern uint32_t baudrate;
    uart_config_t uartConfig = {
        .baud_rate = baudrate,
        .data_bits = UART_DATA_8_BITS,
        .flow_ctrl = UART_HW_FLOWCTRL_CTS_RTS,
        //.flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .rx_flow_ctrl_thresh = 1,
    };
    ESP_ERROR_CHECK(uart_param_config(UART_NUM_1, &uartConfig));
    uart_set_pin(UART_NUM_1, UART1_TXD, UART1_RXD, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_driver_install(UART_NUM_1, 256, 129, 50, &Uart1Queue, 0);
    uart_set_rx_timeout(UART_NUM_1,UART_TIMEOUT_CHAR);
    xTaskCreate (uart1EventTask,"uart1EventTask",4096,NULL,22,NULL);
}


void uart0_send(uint8_t *data,uint32_t length)
{
    uart_write_bytes(UART_NUM_0, (const char *)data, length);
}

void uartDataCb(uint8_t *data, uint32_t length);
void uartEventTask(void* args) {
    uart_event_t UartEvent;
    uint8_t RecvBuf[260];
    size_t RecvLen = 0;
    while (true) {
        if (xQueueReceive(UartQueue,&UartEvent,portMAX_DELAY)) {
            switch (UartEvent.type) {
                case UART_DATA:
                    uart_get_buffered_data_len(UART_NUM_0,&RecvLen);
                    if (RecvLen > 0) {
                        RecvLen = uart_read_bytes(UART_NUM_0,RecvBuf,RecvLen,0);
                        RecvBuf[RecvLen] = 0;
                        uartDataCb(RecvBuf,RecvLen);
                    }
                    break;
                    default: 
                    break;
            }
        }
    }
}

void uartSettings(char* reg,char* data);
void uartDataCb(uint8_t *data, uint32_t length) {
    static regex_t Regex;
    static uint8_t isInit = 0;
    regmatch_t Regmatch[3];
    if (isInit == 0) {
        //const uint8_t Pattern[] = "^([^:]+?)::([^:]+?)$";
        //const char Pattern[] = "^([^:]+)::([^:]+)$";
        const char Pattern[] = "^([^:]*)(:{2}([^:]*))?$";  // 正则表达式
        int32_t ret = regcomp(&Regex,(const char*)Pattern,REG_EXTENDED);
        if (ret != 0) {
            ESP_LOGW(__func__,"E,%ld",ret);
            return;
        }
        isInit = 1;
    }
    if (regexec(&Regex,(const char*)data,3,Regmatch,0) == 0) {
        int32_t start1 = Regmatch[1].rm_so;
        int32_t end1 = Regmatch[1].rm_eo;
        char *str1 = calloc(end1-start1+1,1);
        snprintf(str1,end1-start1+1,"%s",data+start1);
        int32_t start2 = Regmatch[2].rm_so;
        int32_t end2 = Regmatch[2].rm_eo;
        char *str2 = calloc(end2-start2+1,1);
        snprintf(str2,end2-start2-1,"%s",data+start2+2);
        // printf("1:%s\n",str1);
        // printf("2:%s\n",str2);
        uartSettings(str1,str2);
        free(str1);
        free(str2);
    } else {
        return;
    }
}

void uart0Init()
{
    uart_config_t uartConfig = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .flow_ctrl = UART_HW_FLOWCTRL_CTS_RTS,
        //.flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .rx_flow_ctrl_thresh = 1,
    };
    ESP_ERROR_CHECK(uart_param_config(UART_NUM_0, &uartConfig));
    uart_set_pin(UART_NUM_0, UART0_TXD, UART0_RXD, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_driver_install(UART_NUM_0, 256, 256, 3, &UartQueue, 0);
    uart_set_rx_timeout(UART_NUM_0,UART_TIMEOUT_CHAR);
    xTaskCreate (uartEventTask,"uartEventTask",8192,NULL,20,NULL);
    uart1Init();
}

void uart0_send_string(const char *format, ...) {
    uint8_t SendBuf[256];
    va_list args;
    va_start(args, format);
    int len = vsnprintf((char*)SendBuf, sizeof(SendBuf), format, args);
    va_end(args);
    if (len < 0 || len >= sizeof(SendBuf)) {
        SendBuf[sizeof(SendBuf)-1] = '\0';
    }
    uart0_send(SendBuf, len);
}

void uartSettings(char* reg,char* data) {
    const char* command[] = {"read","scan","baudrate","name","help","port"};
    const char* wifiConfigCommand[] = {"exit","connect","scan","help"};
    static bool isWifiConfig = false;
    static uint8_t isConnect = 0;
    static wifi_ap_record_t WifiScanRet[16];
    static uint16_t WifiStaNum = 16;

    extern uint8_t wifi_ssid[64];
    extern uint8_t wifi_password[64];
    extern uint8_t device_name[16];
    extern uint8_t wifi_authmode;
    extern uint16_t tcp_port;
    extern uint32_t baudrate;

    int32_t search = 1;
    int8_t index = 0;
    if (isConnect == 1) { //输入密码
        if (strlen(reg) < 8 || strlen(reg) > 63) {
            uart0_send_string("?Invalid password\n");
        } else {
            strcpy((char*)wifi_password,reg);
            nvs_write_string("wifi_password",wifi_password);
            wifiChangeAuth();
            isConnect = 0;
            uart0_send_string("Done.\n");
            wifiChangeAuth();
        }
        return;
    }
    if (!isWifiConfig) {
        for (;index < sizeof(command)/sizeof(command[0]);index++) {
            search = strcmp((const char *)reg, command[index]);
            if (search == 0) {
                break;
            }
        }
        if (search != 0) {
            uart0_send_string("?Wrong command\n");
            return;
        }
        switch (index) {
            case 0: //read
                {extern uint8_t wifi_ip[];
                uart0_send_string("Wifi_SSID: %s\n",wifi_ssid);
                uart0_send_string("Wifi_Password: %s\n",wifi_password);
                uart0_send_string("Device_name: %s\n",device_name);
                uart0_send_string("TCP_port: %u\n",tcp_port);
                uart0_send_string("Baudrate: %lu\n",baudrate);
                if(wifi_ip[0] == 0x00) {
                    uart0_send_string("IP: DISCONNECT\n");
                } else {
                    uart0_send_string("IP: %s\n",wifi_ip);
                }
                break;}
            case 1: //scan
                {uart0_send_string("Wait...\n");
                isWifiConfig = true;
                break;}
            case 2: //baudrate
                {int32_t num = atoi(data);
                    if (data <= 0) {
                        uart0_send_string("?Invalid number\n");
                        return;
                    }
                    baudrate = num;
                    nvs_write_uint32("baudrate",baudrate);
                    esp_restart();
                break;}
            case 3: //name
                {
                    uint32_t Strlen = strlen(data);
                    if (Strlen == 0) {
                        uart0_send_string("?Input a name.\n");
                        return;
                    } else if (Strlen > 15) {
                        uart0_send_string("?Name too long.\n");
                        return;
                    }
                    strcpy((char*)device_name,data);
                    nvs_write_string("device_name",device_name);
                    wifiChangeAuth();
                break;}
            case 4: //help
                {
                    uart0_send_string("Input format:  <String>::<String> \n");
                    uart0_send_string("'read' : read device status.\n");
                    uart0_send_string("'baudrate::<Your baudrate>' : write the device baudrate\n");
                    uart0_send_string("'scan' : into wifi config page\n");
                    uart0_send_string("'name::<Your name> : write the device name'\n");
                break;}
            case 5: //port
            {
                int32_t num = atoi(data);
                if (num <= 0 || num >= 65534) {
                    uart0_send_string("Wrong number.\n");
                    return;
                }
                    tcp_port = num;
                    nvs_write_uint16("tcp_port",tcp_port);
                    esp_restart();
                break;
            }
            default:
                uart0_send_string("?Unknown command. Input 'help' to get more options.\n");
            break;
        }
    }
    if (isWifiConfig) {
        if (index == 1) { //启动扫描    
            index = 0;
            wifiScan(WifiScanRet,&WifiStaNum);
            for(uint8_t i = 0; i < WifiStaNum; i++) {
                uart0_send_string("%d\tRSSI: %d\tSSID: %s\tMode: %s\n",
                    i,
                    WifiScanRet[i].rssi,
                    (const char*)WifiScanRet[i].ssid,
                    print_auth_mode(WifiScanRet[i].authmode));
            }
            return;
        }
        for (;index < sizeof(wifiConfigCommand)/sizeof(wifiConfigCommand[0]);index++) {
            search = strcmp((const char *)reg, wifiConfigCommand[index]);
            if (search == 0) {
                break;
            }
        }
        if (search != 0) {
            uart0_send_string("?Wrong command. to exit, input 'exit'\n");
            return;
        };
        switch (index) {
            case 0: //exit
                {isWifiConfig = 0;
                return;
            break;}
            case 1: //connect
                {if (data[0] == 0x00) {
                    uart0_send_string("?Required number.\n");
                    return;
                } else {
                    int32_t num = atoi(data);
                    if (num >= WifiStaNum || num < 0) {
                        uart0_send_string("?Invalid number.\n");
                        return;
                    } else {
                        uint8_t authmode = WifiScanRet[num].authmode;
                        strcpy((char*)wifi_ssid,(const char*)WifiScanRet[num].ssid);
                        wifi_authmode = authmode;
                        nvs_write_string("wifi_ssid",wifi_ssid);
                        nvs_write_uint8("wifi_authmode",wifi_authmode);
                        if (authmode == WIFI_AUTH_OPEN) {
                            wifiChangeAuth();
                            return;
                        }
                        isConnect = 1;
                        uart0_send_string("Input password.\n");
                        return;
                    }
                }
            break;}
            case 2: //scan
                {uart0_send_string("Wait...\n");
                wifiScan(WifiScanRet,&WifiStaNum);
                for(uint8_t i = 0; i < WifiStaNum; i++) {
                    uart0_send_string("%d\tRSSI: %d\tSSID: %s\tMode: %s\n",
                        i,
                        WifiScanRet[i].rssi,
                        (const char*)WifiScanRet[i].ssid,
                        print_auth_mode(WifiScanRet[i].authmode));
                }
            break;}
            case 3: //help
            {
                uart0_send_string("Current page : wifi config.\n");
                uart0_send_string("Need back to last page, input'exit'.\n");
                uart0_send_string("'scan' : scan.\n");
                uart0_send_string("'connect::<index>' : choose which wifi you want to connect.\n");
                break;
            }
        }
    }
}
