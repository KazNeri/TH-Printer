#include <string.h>
#include <sys/param.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"

#include "lwip/err.h"
#include "lwip/sockets.h"
#include "lwip/sys.h"
#include <lwip/netdb.h>

#include "uart.h"

#include "iic1602.h"

int sock;
int listen_sock;
TaskHandle_t TcpServerTask = NULL;

bool tcpSend(uint8_t* data,uint32_t len);
static void tcp_server_task(void* pv) 
{
    char addr_str[24];
    extern uint16_t tcp_port;
    //uint16_t tcp_port = 5001;
    int ip_protocol = 0;
    int keepAlive = 1;
    int keepIdle = 5;
    int keepInterval = 5;
    int keepCount = 3;
    struct sockaddr_storage dest_addr;

    struct sockaddr_in *dest_addr_ip4 = (struct sockaddr_in *)&dest_addr;
    dest_addr_ip4->sin_addr.s_addr = htonl(INADDR_ANY);
    dest_addr_ip4->sin_family = AF_INET;
    dest_addr_ip4->sin_port = htons(tcp_port);
    ip_protocol = IPPROTO_IP;

    listen_sock = socket(AF_INET, SOCK_STREAM, ip_protocol);
    if (listen_sock < 0) {
        ESP_LOGE(__func__, "Unable to create socket: errno %d", errno);
        vTaskDelete(NULL);
        return;
    }
    int opt = 1;
    setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    ESP_LOGI(__func__, "Socket created");

    int err = bind(listen_sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
    if (err != 0) {
        ESP_LOGE(__func__, "Socket unable to bind: errno %d", errno);
        ESP_LOGE(__func__, "IPPROTO: %d", AF_INET);
        goto CLEAN_UP;
    }
    ESP_LOGI(__func__, "Socket bound, port %d", tcp_port);

    err = listen(listen_sock, 1);
    if (err != 0) {
        ESP_LOGE(__func__, "Error occurred during listen: errno %d", errno);
        goto CLEAN_UP;
    }
    
    while(true) {
        ESP_LOGI(__func__, "Socket listening");
        struct sockaddr_storage source_addr; // Large enough for both IPv4 or IPv6
        socklen_t addr_len = sizeof(source_addr);
        sock = accept(listen_sock, (struct sockaddr *)&source_addr, &addr_len);
        if (sock < 0) {
            ESP_LOGE(__func__, "Unable to accept connection: errno %d", errno);
            break;
        }
            // Set tcp keepalive option
        setsockopt(sock, SOL_SOCKET, SO_KEEPALIVE, &keepAlive, sizeof(int));
        setsockopt(sock, IPPROTO_TCP, TCP_KEEPIDLE, &keepIdle, sizeof(int));
        setsockopt(sock, IPPROTO_TCP, TCP_KEEPINTVL, &keepInterval, sizeof(int));
        setsockopt(sock, IPPROTO_TCP, TCP_KEEPCNT, &keepCount, sizeof(int));
            // Convert ip address to string
        if (source_addr.ss_family == PF_INET) {
            inet_ntoa_r(((struct sockaddr_in *)&source_addr)->sin_addr, addr_str, sizeof(addr_str) - 1);
        }

        int32_t len = 0;
        char rx_buffer[128];
        do {
            len = recv(sock, rx_buffer, sizeof(rx_buffer) - 1, 0);
            if (len < 0) {
                ESP_LOGE(__func__, "Error occurred during receiving: errno %d", errno);
            } else if (len == 0) {
                ESP_LOGW(__func__, "Connection closed");
            } else {
                rx_buffer[len] = 0; // Null-terminate whatever is received and treat it like a string
                ESP_LOGI(__func__, "Received %ld bytes: %s", len, rx_buffer);
                uart1_send((uint8_t*)rx_buffer,len);

            }
        } while(len > 0);
    }

CLEAN_UP:
    close(listen_sock);
    vTaskDelete(NULL);
    TcpServerTask = NULL;

}

void tcpClose()
{
    if (TcpServerTask == NULL) return;
    close(listen_sock);
    vTaskDelete(TcpServerTask);
    TcpServerTask = NULL;
}

void tcpInit() 
{
    xTaskCreate(tcp_server_task,"tcp_server_task",16384,NULL,22,&TcpServerTask);
}

void tcpRestart()
{
    if (TcpServerTask == NULL) return;
    tcpClose();
    tcpInit();
}

void tcpRecv() 
{
    int32_t len = 0;
    char rx_buffer[128];
    do {
        len = recv(sock, rx_buffer, sizeof(rx_buffer) - 1, 0);
        if (len < 0) {
            ESP_LOGE(__func__, "Error occurred during receiving: errno %d", errno);
        } else if (len == 0) {
            ESP_LOGW(__func__, "Connection closed");
        } else {
            rx_buffer[len] = 0; // Null-terminate whatever is received and treat it like a string
            ESP_LOGI(__func__, "Received %ld bytes: %s", len, rx_buffer);


        }
    } while(len > 0);
}

bool tcpSend(uint8_t* data,uint32_t len) {
    int written = send(sock,data, len, 0);
    if (written < 0) {
        ESP_LOGE(__func__, "Error occurred during sending: errno %d", errno);
        // Failed to retransmit, giving up
        return false;
    }
    return true;
}