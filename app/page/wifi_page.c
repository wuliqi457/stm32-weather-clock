#include "ST7789.h"
#include "image.h"
#include "font.h"
#include "stdio.h"
#include "app.h"
#include "string.h"
#include "wifi_cfg.h"
void wifi_page_display(void)
{
    const uint16_t Black=mkcolor(0,0,0);
    uint16_t startx=0;
    int len = strlen(WIFI_SSID)*16;
    if(len<ST7789_WIDTH)
    {
        startx=(ST7789_WIDTH-len+1)/2;
    }
    else
    return;
    st7789_fill_color(0,0,ST7789_WIDTH-1,ST7789_HEIGHT-1,Black);
    st7789_draw_image(70,110,&image_wifi);
    st7789_write_string(startx,220,WIFI_SSID,mkcolor(74,255,243),Black,&map_font32);

    st7789_write_string(84,280,"Á¬½ÓÖÐ",mkcolor(146,209,255),Black,&font24);
}
