#include <stdio.h>
#include <stdarg.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "iic.h"

#define IIC1602_ADDR 0x3E
#define IIC1602_COLUMN 16
#define IIC1602_ROW    2


void printConsole(uint8_t lines, bool autoNextLine, const char *format, ...)
{
    uint8_t SendBuf[256];
    uint8_t x = 0;
    uint8_t y = lines;
    uint8_t iicSendBuf[72] = {0x80, (0x80+(y)*0x40+(x)), 0x40};
    uint8_t iicSendBufLen = 3;
    va_list args;
    va_start(args, format);
    int len = vsnprintf((char*)SendBuf, sizeof(SendBuf), format, args);
    va_end(args);
    if (len < 0 || len >= sizeof(SendBuf)) {
        SendBuf[sizeof(SendBuf)-1] = '\0';
    }
    for (uint16_t i = 0; i < len; i++) {
        if (i == 16) {
            if (autoNextLine && y < (IIC1602_ROW - 1)) {
                iic0Write(IIC1602_ADDR, iicSendBuf, iicSendBufLen);
                iicSendBufLen = 0;
                x = 0;
                y++;
                iicSendBuf[iicSendBufLen++] = 0x80;
                iicSendBuf[iicSendBufLen++] = (0x80+(y)*0x40+(x));
                iicSendBuf[iicSendBufLen++] = 0x40;
            } else {
                goto SEND;
            }
        }
        iicSendBuf[iicSendBufLen++] = SendBuf[i];
    }
SEND:
    iic0Write(IIC1602_ADDR, iicSendBuf, iicSendBufLen);
}

void printLines(uint8_t lines, bool autoNextLine, uint8_t* data, uint8_t len)
{
    uint8_t x = 0;
    uint8_t y = lines;
    uint8_t iicSendBuf[72] = {0x80, (0x80+(y)*0x40+(x)), 0x40};
    uint8_t iicSendBufLen = 3;
    // if (len < 0 || len >= sizeof(data)) {
    //     SendBuf[sizeof(SendBuf)-1] = '\0';
    // }
    for (uint16_t i = 0; i < ((len <= 16) ? 16 : 32); i++) {
        if (i == 16) {
            if (autoNextLine && y < (IIC1602_ROW - 1)) {
                iic0Write(IIC1602_ADDR, iicSendBuf, iicSendBufLen);
                iicSendBufLen = 0;
                x = 0;
                y++;
                iicSendBuf[iicSendBufLen++] = 0x80;
                iicSendBuf[iicSendBufLen++] = (0x80+(y)*0x40+(x));
                iicSendBuf[iicSendBufLen++] = 0x40;
            } else {
                goto SEND;
            }
        }
        if (i >= len) {
            iicSendBuf[iicSendBufLen++] = ' ';
        } else {
            iicSendBuf[iicSendBufLen++] = data[i];
        }
    }
SEND:
    //for (uint8_t i = 0; i < iicSendBufLen; i++) printf("%x ",iicSendBuf[i]);
    iic0Write(IIC1602_ADDR, iicSendBuf, iicSendBufLen);
}

void printConsoleAuto(const char *format, ...)
{
    static uint8_t slots[2][34] = {0x00};
    static uint8_t slotsLength[2] = {0x00,0x00};
    static uint8_t slotSwitch = 0;
    uint8_t isEraseCurrLine = 0;
    va_list args;
    va_start(args, format);
    slotsLength[slotSwitch] = vsnprintf((char*)slots[slotSwitch], sizeof(slots[0]), format, args);
    va_end(args);
    // if (slots[slotSwitch][0] == '\n') {
    //     isEraseCurrLine = 1;
    // }
    // if (slotsLength[0] > 16 || slotsLength[1] > 16) {
    //     printLines(0, true, &slots[slotSwitch][isEraseCurrLine], slotsLength[slotSwitch] - isEraseCurrLine);
    // } else {
    //     printLines(0, true, slots[(slotSwitch+1)%2], slotsLength[((slotSwitch+1)%2)]);
    //     printLines(1, true, &slots[slotSwitch][isEraseCurrLine], slotsLength[slotSwitch] - isEraseCurrLine);
    // }
    // if (!isEraseCurrLine) {
    //     slotSwitch ++;
    //     slotSwitch %= 2;
    // }
}

void iic1602Init()
{
    uint8_t InitCommands[] = {0x00, 0x28};
    uint16_t loop = 0;
    iic0MasterInit();
    vTaskDelay(200/portTICK_PERIOD_MS);
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    vTaskDelay(100/portTICK_PERIOD_MS);
    InitCommands[1] = 0x0c;
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    vTaskDelay(100/portTICK_PERIOD_MS);
    InitCommands[1] = 0x01;
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    vTaskDelay(100/portTICK_PERIOD_MS);
    InitCommands[1] = 0x06;
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    vTaskDelay(100/portTICK_PERIOD_MS);
    InitCommands[1] = 0x0c;
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    vTaskDelay(100/portTICK_PERIOD_MS);
    InitCommands[1] = 0x01;
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    vTaskDelay(100/portTICK_PERIOD_MS);
    InitCommands[1] = 0x06;
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    iic0Write(IIC1602_ADDR, InitCommands, sizeof(InitCommands) / sizeof(InitCommands[0]));
    vTaskDelay(100/portTICK_PERIOD_MS);
    // while (true) {
    //     printConsoleAuto("%5d",loop++);
    //     vTaskDelay(50/portTICK_PERIOD_MS);
    // }
}