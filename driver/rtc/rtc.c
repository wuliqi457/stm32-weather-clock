#include "stm32f4xx.h"
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "rtc.h"
#include "st7789.h"
#include "font.h"
#include "image.h"
#include <string.h>
#include "cpu_tick.h"

void rtc_init(void)
{
    RTC_InitTypeDef RTC_Initstruct;
    RTC_StructInit(&RTC_Initstruct);
    RTC_Init(&RTC_Initstruct);
    RCC_RTCCLKCmd(ENABLE);
    RTC_WaitForSynchro();
 
}
static void _rtc_set_time_once(rtc_date_time_t *date_time)
{
    RTC_DateTypeDef date;
    RTC_TimeTypeDef time;

    RTC_DateStructInit(&date);
    RTC_TimeStructInit(&time);

    date.RTC_Year=date_time->year-2000;
    date.RTC_Month=date_time->month;
    date.RTC_Date=date_time->day;
    date.RTC_WeekDay=date_time->weekday;
    time.RTC_Hours=date_time->hour;
    time.RTC_Minutes=date_time->min;
    time.RTC_Seconds=date_time->sec;
    


    RTC_SetDate(RTC_Format_BIN, &date);
    RTC_SetTime(RTC_Format_BIN, &time);


}

void _rtc_get_time_once(rtc_date_time_t *date_time)
{
    RTC_DateTypeDef date;
    RTC_TimeTypeDef time;

    RTC_DateStructInit(&date);
    RTC_TimeStructInit(&time);

    RTC_GetDate(RTC_Format_BIN, &date);
    RTC_GetTime(RTC_Format_BIN, &time);

    date_time->year=date.RTC_Year+2000;
    date_time->month=date.RTC_Month;
    date_time->day=date.RTC_Date;
    date_time->hour=time.RTC_Hours;
    date_time->min=time.RTC_Minutes;
    date_time->sec=time.RTC_Seconds;
    date_time->weekday=date.RTC_WeekDay;
}

void rtc_set_time(rtc_date_time_t *date_time)
{
    rtc_date_time_t rtime1;
    do{
        _rtc_set_time_once(date_time);
        _rtc_get_time_once(&rtime1);
    }while (date_time->sec!=rtime1.sec);


}



void rtc_get_time(rtc_date_time_t *date_time)
{
    rtc_date_time_t time1, time2;
    do{
        
        _rtc_get_time_once(&time1);
        _rtc_get_time_once(&time2);
    }while (memcmp(&time1, &time2, sizeof(rtc_date_time_t)) != 0);
    
    memcpy(date_time, &time1, sizeof(rtc_date_time_t));
}
