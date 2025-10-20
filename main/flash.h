#ifndef FLASH_H
#define FLASH_H

#include "esp_err.h"

esp_err_t nvs_init();
uint8_t nvs_read_uint8(char* key);
void nvs_write_uint8(char* key,uint8_t value);
uint8_t nvs_read_uint16(char* key);
void nvs_write_uint16(char* key,uint16_t value);
uint8_t nvs_read_uint32(char* key);
void nvs_write_uint32(char* key,uint32_t value);
void nvs_write_string(char* key,uint8_t* data);
void nvs_read_string(char* key,uint8_t* data);

#endif