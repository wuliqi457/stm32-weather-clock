#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "ST7789.h"
#include "cpu_tick.h"
#include "console.h"
#include "esp_at.h"
#include "weather.h"
#include "ST7789.h"
#include "app.h"
#include "page.h"
 

extern void bord_lowlevel_init(void);
extern void bord_init(void);




int main(void)
{
    
    bord_lowlevel_init();
    bord_init();
    welcome_page_display();


    wifi_init();
    wifi_page_display();
    wifi_wait_connect();

    

    main_page_display();
    main_loop_init();
    while (1)
    {
			
        main_loop();
        
        
        
    }
    

}

   








































