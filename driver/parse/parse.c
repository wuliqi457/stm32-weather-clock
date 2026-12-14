#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static const char *cwstate_response=
"AT+CWSTATE?\r\n"
"AT+CWSTATE?\r\n"
"+CWSTATE:2,\"YOUR_WIFI_SSID\""
"\r\n"
"OK\r\n";

static const char *swjap_response=
"AT+CWJAP?\r\n"
"AT+CWJAP?\r\n"
"+CWJAP:\"YOUR_WIFI_SSID\",\"26:d9:1d:0f:ee:30\",11,-28,0,1,3,0,1\r\n"
"\r\n"
"OK\r\n";

static const char *cipsntptime_response=
"AT+CIPSNTPTIME?\r\n"
"AT+CIPSNTPTIME?\r\n"
"+CIPSNTPTIME:Tue Oct 19 15:17:56 2021\r\n"
"\r\n"
"OK\r\n";

static const char *seniverse_response=
"AT+HTTPCLIENT=2,1,\"https://api.seniverse.com/v3/weather/now.json?key=YOUR_API_KEY&location=guangzhou&language=en&unit=c\",,,2\r\n"
"Attps://api.seniverse.com/v3/weather/now.json?key=YOUR_API_KEY&location=guangzhou&language=en&unit=c\",,,2\r\n"
"+HTTPCLIENT:277,{\"results\":[{\"location\":{\"id\":\"WS0E9D8WN298\",\"name\":\"Guangzhou\",\"country\":\"CN\",\"path\":\"Guangzhou,Guangzhou,Guangdong,China\",\"timezone\":\"Asia/Shanghai\",\"timezone_offset\":\"+08:00\"},\"now\":{\"text\":\"Cloudy\",\"code\":\"4\",\"temperature\":\"15\"},\"last_update\":\"2026-11-24T20:34:14+08:00\"}]}\r\n";
typedef struct
{

     char name[20];
     char country[8];
     char weath[20];
    int temp;
    int year;
    int mon;
    int day;
    int hour;
    int min;
    int sec;
}http_t;

typedef struct
{
    char ssid[64];
    char bssid[18];
    int  channel;
    int  rssi;
} cwjap_t;

typedef struct
{
    int  state;
    char ssid[64];
    bool connected;
} cwstate_t;
typedef struct 
{
    char ssid[64];
    char bssid[18];
    int  channel;
    int  rssi;
    bool connected;
    int  state;
}esp_at_wifi_info;

typedef struct 
{
    cwjap_t cwjap;
    cwstate_t cwstate;
    http_t http;
}http_and_wifi_info_t;

static bool parse_httplient(const char *response, http_t *out)
 {
    const char *p;
    p=strstr(response,"name");
    if(sscanf(p,"name\":\"%19[^%\"]\",\"country\":\"%7[^%\"]\"",out->name,out->country)!=2)
    {
        return false;
    }
    p=strstr(response,"text");
    if(sscanf(p,"text\":\"%19[^\"]\"",out->weath)!=1)
    return false;
    p=strstr(response,"temperature");
    if(sscanf(p,"temperature\":\"%d\"},\"last_update\":\"%d-%d-%dT%d:%d:%d",&out->temp,&out->year,&out->mon,&out->day,&out->hour,&out->min,&out->sec)!=7)
    return false;

    return true;
 }
 


static bool parse_cwstate(const char *response, esp_at_wifi_info *out)
{
    const char *p;
    int n;

    if (response == NULL || out == NULL)
        return false;

    out->state = 0;
    out->ssid[0] = '\0';
    out->connected = false;

    
    p = strstr(response, "+CWSTATE:");
    if (p == NULL)
        return false;

    
    n = sscanf(p, "+CWSTATE:%d,\"%63[^\"]\"", &out->state, out->ssid);
    if (n < 1)
        return false;               

    
    out->connected = (out->state == 2);
    return true;
}



static bool parse_cwjap(const char *response, esp_at_wifi_info *out)
{
    const char *p;
    int n;

    if (response == NULL || out == NULL)
        return false;

    out->ssid[0] = '\0';
    out->bssid[0] = '\0';
    out->channel = 0;
    out->rssi = 0;

    p = strstr(response, "+CWJAP:");
    if (p == NULL)
        return false;

    n = sscanf(p, "+CWJAP:\"%63[^\"]\",\"%17[^\"]\",%d,%d",
               out->ssid, out->bssid, &out->channel, &out->rssi);
    if (n != 4)
        return false;

    return true;
}




typedef struct
{
    uint16_t year;
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
    uint8_t  min;
    uint8_t  sec;
    uint8_t  weekday;
}esp_date_time_t;


static const char *g_week_name[7]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
static const char *g_mon_name[12]={"Jan","Feb","Mar","Apr","May","Jun",
                                   "Jul","Aug","Sep","Oct","Nov","Dec"};





static bool parse_cipsntptime(const char *response, esp_date_time_t *out)
{
    const char *p;
    char wday[4];
    char mon[4];
    int  dd, hh, mm, ss, yy;
    int  n, i;

    if (response == NULL || out == NULL)
        return false;

    memset(out, 0, sizeof(*out));

    
    p = strstr(response, "+CIPSNTPTIME:");
    if (p == NULL)
        return false;

    
    n = sscanf(p, "+CIPSNTPTIME:%3s %3s %d %d:%d:%d %d",
               wday, mon, &dd, &hh, &mm, &ss, &yy);
    if (n != 7)
        return false;

    
    out->weekday = 0xFF;
    for (i = 0; i < 7; i++)
    {
        if (strcmp(wday, g_week_name[i]) == 0)
        {
            out->weekday = (uint8_t)i;
            break;
        }
    }

    
    out->month = 0;
    for (i = 0; i < 12; i++)
    {
        if (strcmp(mon, g_mon_name[i]) == 0)
        {
            out->month = (uint8_t)(i + 1);
            break;
        }
    }
    if (out->month == 0)
        return false;

    out->year = (uint16_t)yy;
    out->day  = (uint8_t)dd;
    out->hour = (uint8_t)hh;
    out->min  = (uint8_t)mm;
    out->sec  = (uint8_t)ss;

    return true;
}

int main(void)
{
    esp_at_wifi_info wifi_info;
    http_and_wifi_info_t response;
    printf("========== raw response ==========\n");
    printf("%s\n", cwstate_response);
    printf("%s\n", swjap_response);

    printf("========== parse AT+CWSTATE? ==========\n");
    if (parse_cwstate(cwstate_response, &wifi_info))
    {
        printf("state     = %d\n", wifi_info.state);
        printf("ssid      = %s\n", wifi_info.ssid);
        printf("connected = %s\n", wifi_info.connected ? "true" : "false");
    }
    else
    {
        printf("parse failed\n");
    }

    printf("========== parse AT+CWJAP? ==========\n");
    if (parse_cwjap(swjap_response, &wifi_info))
    {
        printf("ssid    = %s\n", wifi_info.ssid);
        printf("bssid   = %s\n", wifi_info.bssid);
        printf("channel = %d\n", wifi_info.channel);
        printf("rssi    = %d dBm\n", wifi_info.rssi);
    }
    else
    {
        printf("parse failed\n");
    }

    printf("========== edge cases ==========\n");
    {
        const char *empty = "AT+CWSTATE?\r\n\r\n+CWSTATE:0,\"\"\r\n\r\nOK\r\n";
        const char *err   = "AT+CWSTATE?\r\n\r\nERROR\r\n";
        cwstate_t t;

        memset(&t, 0, sizeof(t));
        printf("empty ssid  -> %s (state=%d ssid=[%s])\n",
               parse_cwstate(empty, &t) ? "ok" : "fail", t.state, t.ssid);

        memset(&t, 0, sizeof(t));
        printf("ERROR reply -> %s\n", parse_cwstate(err, &t) ? "ok" : "fail");
    }
    printf("========== http cases ==========\n");
    {
      if( !parse_httplient(seniverse_response,&response.http))
      printf("fail\r\n");
       printf("country:%s\n",response.http.country);
       printf("name:%s\n",response.http.name);
       printf("weath:%s\n",response.http.weath);
       printf("temp:%d\n",response.http.temp);
       printf("data:%d-%d-%d\n",response.http.year,response.http.mon,response.http.day);
       printf("time:%d-%d-%d\n",response.http.hour,response.http.min,response.http.sec);
    }
    printf("========== parse AT+CIPSNTPTIME? ==========\n");
    {
        esp_date_time_t dt;

        if (parse_cipsntptime(cipsntptime_response, &dt))
        {
            printf("date  = %04u-%02u-%02u\n", dt.year, dt.month, dt.day);
            printf("time  = %02u:%02u:%02u\n", dt.hour, dt.min, dt.sec);
            printf("wday  = %u (%s)\n", dt.weekday, g_week_name[dt.weekday]);
        }
        else
        {
            printf("parse failed\n");
        }

        
        memset(&dt, 0, sizeof(dt));
        printf("ERROR reply -> %s\n",
               parse_cipsntptime("AT+CIPSNTPTIME?\r\n\r\nERROR\r\n", &dt)
               ? "ok" : "fail");
    }
    return 0;
}
