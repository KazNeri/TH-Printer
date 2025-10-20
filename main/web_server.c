#include <string.h>
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_ota_ops.h"
#include "esp_flash_partitions.h"
#include "esp_partition.h"
#include "esp_app_format.h"


#include "uart.h"
#include "cJSON.h"
#include "wifi.h"

#include "iic1602.h"

static httpd_handle_t Server = NULL;

//static const char SendData[] = "URI POST Response";
const char* WebDataUrl = "/spiflash/web.htm";

void httpSendChunk(httpd_req_t *r)
{

    FILE *File = fopen(WebDataUrl,"rb");
    if (File == NULL) {
        ESP_LOGE(__func__,"Failed to open file");
        return;
    }
    uint8_t Buffer[384];
    int32_t ReadBytes = 0;
    while ((ReadBytes = fread(Buffer, 1, sizeof(Buffer), File)) > 0) {
        httpd_resp_send_chunk(r, (const char*)Buffer, ReadBytes);
    } 
    httpd_resp_send_chunk(r, NULL, 0);
    fclose(File);
}

// uint8_t Content[131072];
// esp_err_t httpPostHandler(httpd_req_t *r)
// {
//     int32_t RecvSize = ((r->content_len > sizeof(Content)) ? sizeof(Content) : r->content_len);
//     int32_t Ret = httpd_req_recv (r, (char*)Content, RecvSize);
//     if (Ret <= 0) {
//         if (Ret == HTTPD_SOCK_ERR_TIMEOUT) {
//             httpd_resp_send_408(r);
//         }
//         return ESP_FAIL;
//     }
//     ESP_LOGI(__func__,"len:%ld",RecvSize);
//     uart1_send(Content,RecvSize);
//     if (RecvSize != sizeof(Content))
//     httpd_resp_sendstr(r, NULL);
//     //httpSendChunk(r);
//     //httpd_resp_send(r, SendData, HTTPD_RESP_USE_STRLEN);
//     return ESP_OK;
// }

#define CHUNK_SIZE 1024
esp_err_t httpPostHandler(httpd_req_t *r) {
    uint8_t buffer[CHUNK_SIZE];
    int32_t remaining = r->content_len;
    int32_t total = remaining;
    while (remaining > 0) {
        int32_t to_read = (remaining > CHUNK_SIZE) ? CHUNK_SIZE : remaining;
        int32_t ret = httpd_req_recv(r, (char*)buffer, to_read);
        if (ret <= 0) {
            if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
                httpd_resp_send_408(r);
            }
            return ESP_FAIL;
        }

        uart1_send(buffer, ret);
        remaining -= ret;
        printConsoleAuto("\n%.1f",(1.0 * (total - remaining) / total) * 100.0);
    }
    printConsoleAuto("\nLen: %d", total);
    // 流式响应（例如返回处理进度）
    const char *response = "{\"status\":\"success\"}";
    httpd_resp_send_chunk(r, response, HTTPD_RESP_USE_STRLEN);
    httpd_resp_send_chunk(r, NULL, 0);  // 结束分块传输
    return ESP_OK;
}

esp_err_t httpGetHandler(httpd_req_t *r)
{
    httpSendChunk(r);
    //httpd_resp_send(r, SendData, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

esp_err_t statusGetHandler(httpd_req_t *r)
{
    extern uint8_t wifi_ssid[];
    extern uint8_t wifi_ip[];
    int64_t RunningTime = esp_timer_get_time();
    RunningTime /= 1000000;
    uint8_t RunningTimeText[24];
    sprintf((char*)RunningTimeText, "%lld", RunningTime);

    cJSON* Root = cJSON_CreateObject();
    if (!Root) {
        return ESP_FAIL;
    }
    cJSON_AddStringToObject(Root, "wifiName", (const char*)wifi_ssid);
    cJSON_AddStringToObject(Root, "wifiIp", (const char*)wifi_ip);
    cJSON_AddStringToObject(Root, "runningTime", (const char*)RunningTimeText);
    
    uint8_t* JsonStr = (uint8_t*)cJSON_Print(Root);
    ESP_LOGI("send","%s",JsonStr);
    //httpd_resp_set_type(r, "application/json"); 
    httpd_resp_send_chunk(r, (const char*)JsonStr, strlen((const char*)JsonStr));
    httpd_resp_send_chunk(r, NULL, 0);
    return ESP_OK;
}

esp_err_t wifiScanGetHandler(httpd_req_t *r)
{
    wifi_ap_record_t Ret[16];
    uint8_t StringBuf[8];
    uint16_t ApNumber = 16;
    cJSON* Root = cJSON_CreateObject();
    wifiScan(Ret, &ApNumber);
    cJSON_AddNumberToObject(Root, "number", ApNumber);
    for (uint16_t Index = 0; Index < ApNumber; Index++) {
        cJSON* Unit = cJSON_CreateObject();
        cJSON_AddStringToObject(Unit, "ssid", (const char*)Ret[Index].ssid);
        cJSON_AddNumberToObject(Unit, "rssi", Ret[Index].rssi);
        cJSON_AddStringToObject(Unit, "authmode", print_auth_mode(Ret[Index].authmode));
        sprintf((char*)StringBuf, "%d", Index);
        cJSON_AddItemToObject(Root,(const char*)StringBuf, Unit);
        free(Unit);
    }
    uint8_t* JsonStr = (uint8_t*)cJSON_Print(Root);
    httpd_resp_send_chunk(r, (const char*)JsonStr, strlen((const char*)JsonStr));
    httpd_resp_send_chunk(r, NULL, 0);
    return ESP_OK;
}

esp_err_t firmwarePostHandler(httpd_req_t *r)
{
    esp_err_t Err;
    uint8_t buffer[CHUNK_SIZE];
    int32_t remaining = r->content_len;
    int32_t total = remaining;
    ESP_LOGI(__func__,"Total data len:%ld", remaining);
    printConsoleAuto("firmware got.");
    printConsoleAuto("\nlen: %ld", remaining);
    bool ImageHeaderChecked = false;
    const esp_partition_t* UpdatePartition = esp_ota_get_next_update_partition(NULL);
    /* update handle : set by esp_ota_begin(), must be freed via esp_ota_end() */
    esp_ota_handle_t UpdateHandle = 0;
    while(remaining > 0) {
        int32_t to_read = (remaining > CHUNK_SIZE) ? CHUNK_SIZE : remaining;
        int32_t ret = httpd_req_recv(r, (char*)buffer, to_read);
        if (ret <= 0) {
            if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
                httpd_resp_send_408(r);
            }
            return ESP_FAIL;
        }
        if (!ImageHeaderChecked) {
            esp_app_desc_t NewAppInfo;
            if (to_read > sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t) + sizeof(esp_app_desc_t)) {
                // 忽略了部分检查
            }
            Err = esp_ota_begin(UpdatePartition, OTA_WITH_SEQUENTIAL_WRITES, &UpdateHandle);
            if (Err != ESP_OK) {
                ESP_LOGE(__func__,"Start failed");
                esp_ota_abort(UpdateHandle);
                return ESP_FAIL;
            }
            ImageHeaderChecked = true;
        }
        Err = esp_ota_write(UpdateHandle, buffer, ret);
        if (Err != ESP_OK) {
            ESP_LOGE(__func__,"Update failed");
            esp_ota_abort(UpdateHandle);
            return ESP_FAIL;
        }
        remaining -= ret;
        printConsoleAuto("\n%.1f", (1.0 * (total - remaining) / total) * 100.0);
    }
    Err = esp_ota_end(UpdateHandle);
    if (Err) {
        ESP_LOGE(__func__,"End failed");
        printConsoleAuto("\nEND FAIL");
        esp_ota_abort(UpdateHandle);
        return ESP_FAIL;
    }
    Err = esp_ota_set_boot_partition(UpdatePartition);
    if (Err) {
        ESP_LOGE(__func__,"Set boot failed");
        printConsoleAuto("\nSET BOOT FAIL");
        esp_ota_abort(UpdateHandle);
        return ESP_FAIL;
    }
    esp_restart();
    printConsoleAuto("\nDONE!");
    return ESP_OK;
}

esp_err_t webUpdateHandler(httpd_req_t *r)
{
    return ESP_OK;
}

httpd_uri_t WebUpdate = {
    .uri = "/web",
    .method = HTTP_POST,
    .handler = webUpdateHandler,
    .user_ctx = NULL
};

httpd_uri_t FirmwareUpdate = {
    .uri = "/firmware",
    .method = HTTP_POST,
    .handler = firmwarePostHandler,
    .user_ctx = NULL
};

httpd_uri_t WifiScan = {
    .uri = "/scan",
    .method = HTTP_GET,
    .handler = statusGetHandler,
    .user_ctx = NULL
};

httpd_uri_t StatusGet = {
    .uri = "/status",
    .method = HTTP_GET,
    .handler = statusGetHandler,
    .user_ctx = NULL
};

httpd_uri_t UriPost = {
    .uri = "/text",
    .method = HTTP_POST,
    .handler = httpPostHandler,
    .user_ctx = NULL
};

httpd_uri_t UriGet = {
    .uri = "/",
    .method = HTTP_GET,
    .handler = httpGetHandler,
    .user_ctx = NULL
};

void httpServerStart()
{
    if (Server != NULL) return;
    httpd_config_t Config = HTTPD_DEFAULT_CONFIG();
    // 增加Header大小限制（单位：字节）
    Config.max_uri_handlers = 2;          // 最大URI处理器数量（默认足够）
    Config.max_open_sockets = 2;           // 最大并发连接数
    Config.recv_wait_timeout = 5;          // 接收超时（秒）
    Config.send_wait_timeout = 5;          // 发送超时（秒）
    Config.max_uri_handlers = 10;
    // 关键修改：增加Header和URI大小限制
    Config.lru_purge_enable = true;        // 启用LRU清理（可选）
    //config.max_uri_len = 16 * 1024;        // 最大URI长度（默认约4KB~8KB）
    
    // config.max_resp_headers = 8;           // 最大响应头数量（默认足够）
    // config.max_open_sockets = 8;           // 确保足够连接数

    // 启动服务器
    if (httpd_start(&Server, &Config) == ESP_OK) {
        httpd_register_uri_handler(Server, &UriGet);
        httpd_register_uri_handler(Server, &UriPost);
        httpd_register_uri_handler(Server, &StatusGet);
        httpd_register_uri_handler(Server, &WifiScan);
        httpd_register_uri_handler(Server, &FirmwareUpdate);
        httpd_register_uri_handler(Server, &WebUpdate);
        printConsoleAuto("\nhttpd start");
    }
}

void httpServerStop()
{
    if (Server != NULL) httpd_stop(Server);
}