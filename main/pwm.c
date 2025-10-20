#include "driver/ledc.h"

#define PWM0_PIN 12

void pwmInit()
{
    ledc_timer_config_t conf = {
        .clk_cfg = LEDC_AUTO_CLK,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .freq_hz = 1000,
        .timer_num = LEDC_TIMER_0,
    };

    ledc_channel_config_t ledc_channel_conf = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .intr_type = LEDC_INTR_DISABLE,
        .gpio_num = PWM0_PIN,
        .duty = 0,
        .hpoint = 0,
    };
    ledc_timer_config(&conf);
    ledc_channel_config(&ledc_channel_conf);
}

void setPwm(uint8_t value) 
{
    ledc_set_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0,value);
    ledc_update_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0);
}