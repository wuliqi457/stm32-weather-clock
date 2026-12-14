#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "ST7789.h"
#include "cpu_tick.h"
#include "console.h"
#include "esp_at.h"
#include "weather.h"
#include "ST7789.h"
#include "page.h" 
#include "wifi_cfg.h"
void wifi_init(void)
{
    if( !esp_at_init())
   {
    printf("[AT]esp at init fail\n");
    goto err;
   }
    
    if(!esp_at_wifi_init())
    {
        printf("[WIFI]esp at wifi fail\n");
        goto err;
    }

   if(!esp_at_init_sntp())
   {
        printf("[SNTP] sntp init fail\n");
        goto err;
   }
   return;
err :
   error_page_display("wifi connect fail");
   while (1)
   {
       printf("error\r\n");
       cpu_delay_ms(1000);
   }
}

void wifi_wait_connect(void)
{
    printf("[WIFI]wifi connect start\n");
    esp_at_connect_wifi(WIFI_SSID,WIFI_PASSWORD,NULL);
    for(uint32_t t=0;t<10*1000;t+=100)
    {
        cpu_delay_ms(100);
        esp_wifi_info_t wifi_info={0};
        if(!esp_at_get_wifi_info(&wifi_info))
        { 
            printf("[AT]wifi info get fail\n");
            continue;
        }
        if(wifi_info.connected)
        {
            printf("[WIFI] Connect:ssid:%s,bsid:%s,channel:%d\n",wifi_info.ssid,wifi_info.bssid,wifi_info.channel);
            return;
        }
    }
   printf("[WIFI]wifi connect timeout\n");
}
