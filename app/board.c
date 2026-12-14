#include "stm32f4xx.h"
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "ST7789.h"
#include "cpu_tick.h"
#include "image.h"
#include "console.h"
#include "aht20.h"
#include "ST7789.h"
#include "rtc.h"
void bord_lowlevel_init(void)
{
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C2, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
    PWR_BackupAccessCmd(ENABLE);

    



    RCC_LSEConfig(RCC_LSE_ON);
    {
        uint32_t lse_timeout = 0x03000000;
        while (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET && lse_timeout)
        {
            lse_timeout--;
        }
        if (RCC_GetFlagStatus(RCC_FLAG_LSERDY) != RESET)
        {
            RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
        }
        else
        {
            RCC_LSEConfig(RCC_LSE_OFF);
            RCC_LSICmd(ENABLE);
            while (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET);
            RCC_RTCCLKConfig(RCC_RTCCLKSource_LSI);
        }
    }
}

void bord_init(void)
{
    cpu_tick_init();
    console_init();
    rtc_init();
    printf("[BOOT]clock %u Hz\n",(unsigned)SystemCoreClock);

    

    st7789_init();
    printf("[BOOT]lcd ready\n");

    if (aht20_init())
        printf("[BOOT]aht20 ready\n");
    else
        printf("[BOOT]aht20 absent\n");

    printf("[SYS]Build Date:%s %s\n",__DATE__,__TIME__);
}

int fputc(int ch, FILE *f)
{
    USART_SendData(USART1, (uint8_t)ch);
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
    return ch;
}
