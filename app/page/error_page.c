#include "ST7789.h"
#include "image.h"
#include "font.h"
#include "stdio.h"
#include "string.h"
void error_page_display(const char *msg)
{
    const uint16_t White=mkcolor(255,255,255);
    const uint16_t Black=mkcolor(0,0,0);
    uint16_t startx=0;
    int len = strlen(msg)*16/2;
    if(len<ST7789_WIDTH)
    {
        startx=(ST7789_WIDTH-len+1)/2;
    }
    else
    return;
    st7789_fill_color(0,0,ST7789_WIDTH-1,ST7789_HEIGHT-1,Black);
    st7789_draw_image(72,112,&image_error_big);

    st7789_write_string(startx,220,msg,White,Black,&map_font16);
}
