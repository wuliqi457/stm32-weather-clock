#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "ST7789.h"
#include "cpu_tick.h"
#include "console.h"
#include "esp_at.h"
#include "weather.h"
#include "ST7789.h"
#include "app.h"
#include "page.h"
#include "rtc.h"
#include "aht20.h"
#include "wifi_cfg.h"

#define MILLISECONDS(x) (x)
#define SECONDS(x) (MILLISECONDS(x)*1000)
#define MINUTES(x) (SECONDS(x)*60)
#define HOURS(x) (MINUTES(x)*60)
#define DAYS(x) (HOURS(x)*24)



#define TIME_UPDATE_INTERVAL  SECONDS(1)
#define WIFI_UPDATE_INTERVAL    SECONDS(10)
#define OUTDOOR_UPDATE_INTERVAL MINUTES(1)
#define INNER_UPDATE_INTERVAL   SECONDS(3)
#define TIME_SYNC_INTERVAL   SECONDS(1)

extern void bord_lowlevel_init(void);
extern void bord_init(void);
static uint32_t time_sync_delay;
static uint32_t wifi_update_delay;
static uint32_t time_update_delay;
static uint32_t outdoor_update_delay;
static uint32_t inner_update_delay;


static void cpu_periodic_callback(void)
{
   if(time_sync_delay)
   {
    time_sync_delay--;
   } 
   if (wifi_update_delay)
   {
    wifi_update_delay--;
   }
    if (time_update_delay)
    {
     time_update_delay--;
    }
    if (outdoor_update_delay)
    {
     outdoor_update_delay--;
    }
    if (inner_update_delay)
    {
     inner_update_delay--;
    }
   
   
}

void main_loop_init(void)
{
    cpu_rgister_periodic_callback(cpu_periodic_callback);
}

static void time_sync(void)
{
    if(time_sync_delay>0)
    return;
    
    time_sync_delay=TIME_SYNC_INTERVAL;
    
    esp_date_time_t esp_date={0};
    if(!esp_at_get_time(&esp_date))
    {
        printf("[SNTP] get time fail\r\n");
        time_sync_delay=SECONDS(5);
        return;
    }

    if(esp_date.year<2000)
    {
        printf("[SNTP] invaild date formate\n");
        time_sync_delay=SECONDS(5);
        return;
    }

    printf("[SNTP] sync time: %04u-%02u-%02u %02u:%02u:%02u (%d)\n"
        ,esp_date.year,esp_date.month,esp_date.day
        ,esp_date.hour,esp_date.min,esp_date.sec
        ,esp_date.weekday);

    rtc_date_time_t rtc_date={0};

    rtc_date.year=esp_date.year;
    rtc_date.month=esp_date.month;
    rtc_date.day=esp_date.day;
    rtc_date.weekday=esp_date.weekday;
    rtc_date.hour=esp_date.hour;
    rtc_date.min=esp_date.min;
    rtc_date.sec=esp_date.sec;

        rtc_set_time(&rtc_date);

        time_update_delay=10;
}

static void wifi_updatte(void)
{
    static esp_wifi_info_t last_info={0};
    if(wifi_update_delay>0)
    return;
    wifi_update_delay=WIFI_UPDATE_INTERVAL;
    esp_wifi_info_t info={0};
    if(!esp_at_get_wifi_info(&info))
    {
        printf("[AT] wifi info get failed\r\n");
    }

    if(memcmp(&info,&last_info,sizeof(esp_wifi_info_t))==0)
    {
        return;
    }
    
    if(last_info.connected==info.connected)
    {
        return;
    }
    else
    {
        if(info.connected)
        {
            printf("[WIFI] connected to %s \n",info.ssid);
            printf("[WIFI] SSID:%s,BSSID:%s ,Channel: %d,RSSI: %d\n",
            info.ssid,info.bssid,info.channel,info.rssi
            );
            main_page_redraw_wifi_ssid(info.ssid);
        }
        else
        {
            printf("[WIFI] disconnected from %s\n",info.ssid);
            main_page_redraw_wifi_ssid("wifi lost");
        }
        memcpy(&last_info,&info,sizeof(esp_wifi_info_t));
    }
   
    
}

static void time_update(void)
{
    static rtc_date_time_t last_date={0};
    if(time_update_delay>0)
    {
        return;
    }
    time_update_delay=TIME_UPDATE_INTERVAL;
    rtc_date_time_t date;
    rtc_get_time(&date);
    if(last_date.hour!=date.hour|| 
        last_date.min!=date.min||
        last_date.sec!=date.sec
    )
    main_page_redraw_time(&date);
    if(last_date.year!=date.year|| 
        last_date.month!=date.month||
        last_date.day!=date.day
    )
    main_page_redraw_date(&date);
    memcpy(&last_date,&date,sizeof(rtc_date_time_t));
}

static void inner_update(void)
{
    static float last_temperature,last_humidity;
    if(inner_update_delay>0)
    {
        return;
    }
    inner_update_delay=INNER_UPDATE_INTERVAL;

    if(!aht20_start_measurement())
    {
        printf("[AHT20] start measurement fail\n");
        return;
    }
    if(!aht20_wait_for_measurement())
    {
        printf("[AHT20] wait measurement fail\n");
        return;
    }
    float temperature=0.0f,humidity=0.0f;
    if(!aht20_read_measurement(&temperature,&humidity))
    {
        printf("[AHT20] read measurememt fail\n");
        return;
    }
    if(temperature==last_temperature&&humidity==last_humidity)
    {
        return;
    }
    last_humidity=humidity;
    last_temperature=temperature;

    printf("[AHT20] Temperature:%.1f,Humidity:%.1f",temperature,humidity);
    main_page_redraw_inner_temperature(temperature);
    main_page_redraw_inner_humidity(humidity);
}

static void outdoor_update(void)
{
    static weather_info_t last_weather;
    if(outdoor_update_delay>0)
    {
        return;
    }
    outdoor_update_delay=OUTDOOR_UPDATE_INTERVAL;

    weather_info_t weather={0};

    const char *weathe_http_response=esp_at_http_get(WEATHE_URL);
    if(weathe_http_response!=NULL)
    {
        if(parse_httplient(weathe_http_response,&weather))
        {
            printf("[WEATHER]name:%s,country:%s,weath:%s,Temperature:%d,Code:%d\n",weather.name,weather.country,weather.weath,weather.temp,weather.code);
        }
        else
        {
            printf("[WEATHER]get info fail\n");
            return;
        }
    }
    else
    {
        printf("[WEATHER]connect fail\n");
        return;
    }

    if(memcmp(&last_weather,&weather,sizeof(weather_info_t))==0)
    {
        return;
    }
    memcpy(&last_weather,&weather,sizeof(weather_info_t));

    main_page_redraw_outdoor_weather(weather.code);
    main_page_redraw_outdoor_temperature(weather.temp);
  

}

void main_loop(void)
{

    time_sync();
    wifi_updatte();
    time_update();
    inner_update();
    outdoor_update();

}
