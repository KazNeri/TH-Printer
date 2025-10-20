#include "nvs_flash.h"
#include "nvs.h"
#include "esp_err.h"
#include "esp_log.h"

#include "iic1602.h"

//要存储的内容都在这里

uint8_t wifi_ssid[64] = "Neri";
uint8_t wifi_password[64] = "Y2147483";
uint8_t wifi_authmode = 7;
uint8_t device_name[16] = "YIN-HTTP";
uint8_t wifi_enabled = true;
uint16_t tcp_port = 5001;
uint32_t baudrate = 115200;

void nvs_init_callback();
void nvs_load();

/**
 * @brief 初始化非易失性存储（NVS）并加载存储的数据。
 * 
 * 此函数首先尝试初始化NVS闪存。如果遇到特定错误（如没有可用页面或发现新版本），
 * 它会擦除NVS分区并重新尝试初始化。初始化成功后，它会加载存储的数据并调用初始化回调函数。
 * 
 * @return esp_err_t 初始化操作的结果。如果成功，返回ESP_OK；否则返回相应的错误代码。
 */
esp_err_t nvs_init()
{
    // Initialize NVS
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        // NVS partition was truncated and needs to be erased
        // Retry nvs_flash_init
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    //nvs_load();
    printConsoleAuto("nvs init");
    nvs_init_callback();
    return err;
}

/**
 * @brief 从非易失性存储（NVS）中读取一个无符号8位整数。
 * 
 * 此函数尝试从NVS中读取指定键对应的值。如果该键不存在，则将默认值写入NVS。
 * 
 * @param key 要读取的键的名称。
 * @return uint8_t 从NVS中读取的值，如果键不存在则返回默认值0。
 */
uint8_t nvs_read_uint8(char* key)
{
    nvs_handle_t nvs_handle;
    esp_err_t err;
    uint8_t value = 0;
    ESP_ERROR_CHECK(nvs_open("storage", NVS_READWRITE, &nvs_handle));
    err = nvs_get_u8(nvs_handle,key,&value);
    if(err == ESP_ERR_NVS_NOT_FOUND){
        nvs_set_u8(nvs_handle,key,value);
    }
    ESP_LOGI(__func__,"key:%s,value:%d,ret:%d",key,value,err);
    printConsoleAuto("key:%s,value:%d",key,value);
    nvs_commit(nvs_handle);
    nvs_close(nvs_handle);
    return value;
}

uint16_t nvs_read_uint16(char* key) {
    nvs_handle_t nvs_handle;
    esp_err_t err;
    uint16_t value = 0;
    ESP_ERROR_CHECK(nvs_open("storage", NVS_READWRITE, &nvs_handle));
    err = nvs_get_u16(nvs_handle,key,&value);
    if(err == ESP_ERR_NVS_NOT_FOUND){
        nvs_set_u16(nvs_handle,key,value);
    }
    ESP_LOGI(__func__,"key:%s,value:%d,ret:%d",key,value,err);
    printConsoleAuto("key:%s,value:%d",key,value);
    nvs_commit(nvs_handle);
    nvs_close(nvs_handle);
    return value;
}

uint32_t nvs_read_uint32(char*key) {
    nvs_handle_t nvs_handle;
    esp_err_t err;
    uint32_t value = 0;
    ESP_ERROR_CHECK(nvs_open("storage", NVS_READWRITE, &nvs_handle));
    err = nvs_get_u32(nvs_handle,key,&value);
    if(err == ESP_ERR_NVS_NOT_FOUND){
        nvs_set_u32(nvs_handle,key,value);
    }
    ESP_LOGI(__func__,"key:%s,value:%ld,ret:%d",key,value,err);
    printConsoleAuto("key:%s,value:%ld",key,value);
    nvs_commit(nvs_handle);
    nvs_close(nvs_handle);
    return value;
}

void nvs_write_uint8(char* key,uint8_t value)
{
    nvs_handle_t nvs_handle;
    ESP_ERROR_CHECK(nvs_open("storage", NVS_READWRITE, &nvs_handle));
    nvs_set_u8(nvs_handle,key,value);
    ESP_LOGI(__func__,"key:%s,value:%d",key,value);
    printConsoleAuto("key:%s,value:%d",key,value);
    nvs_commit(nvs_handle);
    nvs_close(nvs_handle);
    return ;
}

void nvs_write_uint16(char* key,uint16_t value) {
    nvs_handle_t nvs_handle;
    ESP_ERROR_CHECK(nvs_open("storage", NVS_READWRITE, &nvs_handle));
    nvs_set_u16(nvs_handle,key,value);
    ESP_LOGI(__func__,"key:%s,value:%d",key,value);
    printConsoleAuto("key:%s,value:%d",key,value);
    nvs_commit(nvs_handle);
    nvs_close(nvs_handle);
    return ;
}

void nvs_write_uint32(char* key,uint32_t value) {
    nvs_handle_t nvs_handle;
    ESP_ERROR_CHECK(nvs_open("storage", NVS_READWRITE, &nvs_handle));
    nvs_set_u32(nvs_handle,key,value);
    ESP_LOGI(__func__,"key:%s,value:%ld",key,value);
    nvs_commit(nvs_handle);
    nvs_close(nvs_handle);
    return ;
}

void nvs_read_string(char* key,uint8_t* data)
{
    size_t string_length = 32;
    nvs_handle_t nvs_handle;
    esp_err_t err;
    uint8_t value = 0;
    ESP_ERROR_CHECK(nvs_open("storage", NVS_READWRITE, &nvs_handle));
    err = nvs_get_str(nvs_handle,key,(char*)data,&string_length);
    if(err == ESP_ERR_NVS_NOT_FOUND){
        ESP_ERROR_CHECK(nvs_set_str(nvs_handle,key,(char*)data));
        nvs_commit(nvs_handle);
    }
    ESP_LOGI(__func__,"key:%s,value:%s,ret:%d",key,data,err);
    nvs_close(nvs_handle);
    return;
}

void nvs_write_string(char* key,uint8_t* data)
{
    nvs_handle_t nvs_handle;
    ESP_ERROR_CHECK(nvs_open("storage", NVS_READWRITE, &nvs_handle));
    ESP_ERROR_CHECK(nvs_set_str(nvs_handle,key,(char*)data));
    ESP_LOGI(__func__,"key:%s,value:%s",key,data);
    printConsoleAuto("key:%s,value:%s",key,data);
    nvs_commit(nvs_handle);
    nvs_close(nvs_handle);
    return;
}

void nvs_load()
{
    wifi_enabled = nvs_read_uint8("wifi_enabled");

    nvs_read_string("wifi_ssid",wifi_ssid);
    nvs_read_string("wifi_password",wifi_password);
    wifi_authmode = nvs_read_uint8("wifi_authmode");
    nvs_read_string("device_name",device_name);
    tcp_port = nvs_read_uint16("tcp_port");
    baudrate = nvs_read_uint32("baudrate");
}

#include "wifi.h"
void nvs_init_callback()
{
    wifiInit();
    if(wifi_enabled)
    {
        
    }
}