#ifndef LED_H
#define LED_H

#define LED0_IO 13
#define LED1_IO 12

void ledInit();
void setLed1Duty(uint8_t duty);

#endif