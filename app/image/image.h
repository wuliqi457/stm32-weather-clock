#ifndef __IMAGE_H__
#define __IMAGE_H__

#include <stdint.h>
typedef struct 
{
    uint16_t width;
    uint16_t height;
    const uint8_t *data;
}image_t;

extern const image_t image_tv;
extern const image_t image_error_big;
extern const image_t icon_error;






extern const image_t image_top;
extern const image_t image_left;
extern const image_t image_right;


extern const image_t image_wifi;

extern const image_t Image_icon_sunny;
extern const image_t Image_icon_couldy;
extern const image_t Image_icon_rain;
extern const image_t Image_icon_thunder;
extern const image_t Image_icon_na;

#endif
