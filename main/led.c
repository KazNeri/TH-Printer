#include "driver/ledc.h"
#include "led.h"

void ledInit() 
{
    ledc_timer_config_t timer_cfg = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 4,
        .clk_cfg = LEDC_AUTO_CLK
        };
    ledc_timer_config(&timer_cfg);
    ledc_channel_config_t channel_cfg = {
        .gpio_num = LED0_IO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = 127,
    };
    ledc_channel_config(&channel_cfg);
}

void setLed1Duty(uint8_t duty)
{
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}