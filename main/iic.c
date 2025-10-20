#include <stdio.h>
#include "driver/i2c.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define IIC_SDA 2 
#define IIC_SCL 3
SemaphoreHandle_t iic0TransLock = NULL;

esp_err_t iic0MasterInit()
{
    i2c_config_t Cfg = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = IIC_SDA,
        .scl_io_num = IIC_SCL,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 200000,
    };
    i2c_param_config(I2C_NUM_0,&Cfg);
    iic0TransLock = xSemaphoreCreateMutex();
    return i2c_driver_install(I2C_NUM_0,Cfg.mode,0,0,0);
}

esp_err_t iic0Write(uint8_t DevAddr,uint8_t *Data,uint8_t Len)
{
    xSemaphoreTake(iic0TransLock,portMAX_DELAY);
    uint8_t *Temp = (uint8_t*)calloc(Len,1);
    for(uint8_t i = 0; i < Len;i++){
        Temp[i] = Data[i];
    }
    esp_err_t ret = 0;
    ret = i2c_master_write_to_device(I2C_NUM_0,DevAddr,Temp,Len,50/portTICK_PERIOD_MS);
    free(Temp);
    xSemaphoreGive(iic0TransLock);
    return ret;
}

