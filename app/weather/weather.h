#ifndef __WEATHER_H__
#define __WEATHER_H__

#include <stdint.h>
#include <stdbool.h>

typedef struct
{

     char name[20];
     char country[8];
     char weath[20];
    int code;
    int temp;
    int year;
    int mon;
    int day;
    int hour;
    int min;
    int sec;
}weather_info_t;

bool parse_httplient(const char *response, weather_info_t *out);

#endif 
