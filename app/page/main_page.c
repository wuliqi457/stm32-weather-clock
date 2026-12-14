#include "ST7789.h"
#include "image.h"
#include "font.h"
#include "stdio.h"
#include "wifi_cfg.h"
#include "string.h"
#include "page.h"
#include "rtc.h"
const uint16_t color_top=mkcolor(8, 24, 40);
const uint16_t White=mkcolor(255,255,255);
const uint16_t Black=mkcolor(0,0,0);


const uint16_t color_word=mkcolor(108, 134, 184);
const uint16_t color_chinese=mkcolor(125, 161, 124);
void main_page_display(void)
{

    st7789_fill_color(0,0,ST7789_WIDTH-1,ST7789_HEIGHT-1,Black);
    st7789_draw_image(14,8,&image_top);
    st7789_draw_image(14,142,&image_left);
    st7789_draw_image(122,142,&image_right);
    
    main_page_redraw_outdoor_weather(-1);
    

       main_page_redraw_wifi_ssid(WIFI_SSID);
    
    st7789_write_string(42,102,"----/--/-  星期二",mkcolor(158,138,138),mkcolor(8, 16, 32),&map_font18);
    main_page_redraw_inner_temperature(999.9);
    main_page_redraw_inner_humidity(100);
    st7789_write_string(142,239,"--",color_word,mkcolor(8, 16, 40),&map_font32);
    main_page_redraw_outdoor_city("广州");
 
}

void main_page_redraw_wifi_ssid(const char *ssid)
{
    char str[21];
    snprintf(str,21,"%s           ",ssid);
    st7789_write_string(50,13,str,mkcolor(227,208,208),color_top,&map_font16);
}








void main_page_redraw_inner_temperature(float temperature)
{
    char str[3]={'-','-'};
    if(temperature>-10.0f && temperature<100.0f)
    {
        snprintf(str,sizeof(str),"%2.0f",temperature);
    }
    st7789_write_string(44,178,str,color_word,mkcolor(8, 16, 40),&map_font32);
}

void main_page_redraw_inner_humidity(float humidity)
{
    char str[3];
    if(humidity>0.0f && humidity<99.99f)
    {
        snprintf(str,sizeof(str),"%2.0f",humidity);
    }
    st7789_write_string(30,252,str,color_word,mkcolor(8, 16, 40),&map_font32);
}

void main_page_redraw_outdoor_city(const char *city)
{
    char str[5];
    snprintf(str,sizeof(str),"%s",city);
    st7789_write_string(129,279,str,color_chinese,mkcolor(8, 16, 40),&map_font16);
}

void main_page_redraw_outdoor_temperature(float temperature)
{
    char str[3]={'-','-'};
    if(temperature>-10.0f && temperature<100.0f)
    {
        snprintf(str,sizeof(str),"%2.0f",temperature);
    }
    st7789_write_string(142,239,str,color_word,mkcolor(8, 16, 40),&map_font32);
}

void main_page_redraw_outdoor_weather(int code)
{
    


    if(code>=1&&code<=3)
    {
        st7789_draw_image(147,174,&Image_icon_sunny);
    }
    else if((code>=4&&code<=8)||code==9)
    {
        st7789_draw_image(147,174,&Image_icon_couldy);
    }
    else if(code>=11&&code<=12)
    {
        st7789_draw_image(147,174,&Image_icon_thunder);
    }
    else if((code>=13&&code <=18)||code==10)
    {
        st7789_draw_image(147,174,&Image_icon_rain);
    }
    else
    {
        st7789_draw_image(147,174,&Image_icon_na);
    }
       
    
}

void main_page_redraw_time(rtc_date_time_t *time)
{
    char str[6];
    char comma=(time->sec%2==0)?':':' ';
    snprintf(str,sizeof(str),"%02u%c%02u",time->hour,comma,time->min);
    st7789_write_string(60,57,str,mkcolor(255,255,255),mkcolor(8, 16, 32),&map_font48);
}

void main_page_redraw_date(rtc_date_time_t *date)
{
    char str[18]; 
    snprintf(str,sizeof(str),"%04u/%02u/%02u 星期%s",
    date->year,date->month,date->day,
    date->weekday==1?"一":
    date->weekday==2?"二":
    date->weekday==3?"三":
    date->weekday==4?"四":
    date->weekday==5?"五":
    date->weekday==6?"六":"日"
    );
    st7789_write_string(42,102,str,mkcolor(158,138,138),mkcolor(8, 16, 32),&map_font18);
}
