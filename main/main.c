#include <stdio.h>
#include <freertos/FreeRTOS.h>
#include "uart.h"
#include "wifi.h"
#include "nvs_flash.h"
#include "file_system.h"
#include "flash.h"
#include "ota.h"
#include "esp_log.h"
#include "iic1602.h"
#include "pwm.h"

void app_main(void)
{
    // Initialize NVS
    iic1602Init();
    otaAppInit();
    // ESP_LOGW(__func__,"Ciallo～(∠・ω< )⌒★");
    // pwmInit();
    // setPwm(62);
    nvs_init();
    fatfsInit();
    uart0Init();
    // wifiInit();
    // while(true) {
    //     vTaskDelay(10000/portTICK_PERIOD_MS);
    // }
}
