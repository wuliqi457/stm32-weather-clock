#include "ST7789.h"
#include "image.h"
#include "font.h"
#include "stdio.h"

void welcome_page_display(void)
{
    const uint16_t Black=mkcolor(0,0,0);
    st7789_fill_color(0,0,ST7789_WIDTH-1,ST7789_HEIGHT-1,Black);
    st7789_draw_image(0,0,&image_tv);
}
