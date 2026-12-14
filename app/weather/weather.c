#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include "weather.h"

bool parse_httplient(const char *response, weather_info_t *out)
 {
    const char *p;
    p=strstr(response,"name");
    if(sscanf(p,"name\":\"%19[^%\"]\",\"country\":\"%7[^%\"]\"",out->name,out->country)!=2)
    {
        return false;
    }
    p=strstr(response,"text");
    if(sscanf(p,"text\":\"%19[^\"]\",\"code\":\"%d\"",out->weath,&out->code)!=2)
    return false;
    p=strstr(response,"temperature");
    if(sscanf(p,"temperature\":\"%d\"},\"last_update\":\"%d-%d-%dT%d:%d:%d",&out->temp,&out->year,&out->mon,&out->day,&out->hour,&out->min,&out->sec)!=7)
    return false;
    return true;
 }
 
