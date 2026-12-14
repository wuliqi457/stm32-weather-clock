#ifndef __ESP_AT_H__
#define __ESP_AT_H__

#include <stdint.h>
#include <stdbool.h>
typedef struct 
{
    char ssid[64];
    char bssid[18];
    int  channel;
    int  rssi;
    bool connected;
    int  state;
}esp_wifi_info_t;

typedef struct 
{
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t min;
    uint8_t sec;
    uint8_t weekday;
}esp_date_time_t;

bool esp_at_init(void);
static void esp_at_usart_write(const char *data);
static bool esp_at_wait_ready(uint32_t timeout);
bool esp_at_write_command(const char *command,uint32_t timeout);
const char *esp_at_get_respones(void);
const char *esp_at_get_respones(void);
bool esp_at_wifi_init(void);
bool esp_at_connect_wifi(const char*ssid,const char *pwd,const char*mac);
bool esp_at_get_wifi_info(esp_wifi_info_t *info);
bool wifi_is_connect(void);
const char *esp_at_http_get(const char *url);
bool esp_at_init_sntp(void);
bool esp_at_get_time(esp_date_time_t *date);
#endif 
