#ifndef IIC_H
#define IIC_H

#include "esp_err.h"

esp_err_t iic0MasterInit();
esp_err_t iic0Write(uint8_t DevAddr,uint8_t *Data,uint8_t Len);

#endif