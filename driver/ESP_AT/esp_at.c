#include <stdint.h>
#include <string.h>
#include "stm32f4xx.h"
#include "console.h"
#include <stdbool.h>
#include "esp_at.h"
#include "cpu_tick.h"
#include <stdio.h>
#define ESP_AT_DEBUG 1
#define ESP_AT_POLL_GUARD   20000000U
#define ARRAY_SIZE(x)  (sizeof(x)/sizeof((x)[0]))



static const char *const g_week_name[7] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
static const char *const g_mon_name[12] = {"Jan","Feb","Mar","Apr","May","Jun",
                                          "Jul","Aug","Sep","Oct","Nov","Dec"};
typedef enum
{
    AT_ACK_NONE,
    AT_ACK_OK,
    AT_ACK_ERROR,
    AT_ACK_BUSY,
    AT_ACK_READY,
}at_ack_t;







typedef struct 
{
    at_ack_t ack;
    const char *string;
}at_ack_match_t;

static const at_ack_match_t at_ack_matches[]=
{
    {AT_ACK_OK,"OK\r\n"},
    {AT_ACK_ERROR,"ERROR\r\n"},
    {AT_ACK_BUSY,"busy p¡­\r\n"},
    {AT_ACK_READY,"ready\r\n"},

};
static char rxbuf[4096];   

static void esp_at_usart_write(const char *data);



static void esp_at_flush_rx(void)
{
    while (USART_GetFlagStatus(USART2, USART_FLAG_RXNE) != RESET)
    {
        (void)USART_ReceiveData(USART2);
    }
}

static void esp_at_usart_init(void)
{
    USART_InitTypeDef USART_InitStructure;
    USART_StructInit(&USART_InitStructure);

    USART_InitStructure.USART_BaudRate = 115200u;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;

    GPIO_PinAFConfig(GPIOA, GPIO_PinSource2, GPIO_AF_USART2);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_USART2);

    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_StructInit(&GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_2 | GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    USART_Init(USART2, &USART_InitStructure);
    USART_Cmd(USART2, ENABLE);
}

bool esp_at_init(void)
{

    esp_at_usart_init();
    esp_at_usart_write(NULL);
    esp_at_flush_rx();
    
    esp_at_write_command("AT",200);
    if(!esp_at_write_command("AT",200))
    {
        printf("1\n");
        return false;
    }
    
    if(!esp_at_write_command("AT+RESTORE",2000))
    {
        printf("2\n");
        return false;
    }
    
    if(!esp_at_wait_ready(15000))
    {
        printf("3\n");
        


        printf("[AT]last rx:[%s]\n", rxbuf);
        return false;
    }
    
    return true;

}
static void esp_at_usart_write(const char *data)
{
    while (data&&*data)
    {
        while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);
        USART_SendData(USART2, (uint8_t)(*data++));
    }
    while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);
    USART_SendData(USART2, '\r');
    while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);
    USART_SendData(USART2, '\n');
}

static at_ack_t match_internal_ack(const char *str)
{
    for (uint32_t i = 0; i < ARRAY_SIZE(at_ack_matches); i++)
    {
        if(strcmp(str,at_ack_matches[i].string)==0)
            return at_ack_matches[i].ack;
    }
    return AT_ACK_NONE;
}
 
static at_ack_t esp_at_usart_wait_receive(uint32_t timeout)
{
    uint32_t rx_len = 0;
    rxbuf[rx_len]   = '\0';
    uint64_t start=cpu_get_ms();
    const char    *line   = rxbuf;
    while (1)
    {
        
        if (rx_len >= sizeof(rxbuf) - 1)
        {
            rx_len   = 0;
            line     = rxbuf;
            rxbuf[0] = '\0';
        }
        while (USART_GetFlagStatus(USART2, USART_FLAG_RXNE) == RESET)
        {
            if(cpu_get_ms()-start>=timeout)
            return AT_ACK_NONE;
        }

        rxbuf[rx_len++] = (char)USART_ReceiveData(USART2);
        rxbuf[rx_len]   = '\0';

        if (rxbuf[rx_len - 1] == '\n')
        {
            
            if (strstr(line, "ready") != NULL)
                return AT_ACK_READY;
            
            at_ack_t ack=match_internal_ack(line);
                if(ack!=AT_ACK_NONE)
                return ack;
            line = rxbuf + rx_len;
        }
    }
    
}











static bool parse_cwstate(const char *response, esp_wifi_info_t *out)
{
    const char *p;
    int n;

    if (response == NULL || out == NULL)
        return false;

    out->state = 0;
    out->ssid[0] = '\0';
    out->connected = false;

    
    p = strstr(response, "+CWSTATE:");
    if (p == NULL)
        return false;

    
    n = sscanf(p, "+CWSTATE:%d,\"%63[^\"]\"", &out->state, out->ssid);
    if (n < 1)
        return false;               

    
    out->connected = (out->state == 2);
    return true;
}








static bool parse_cwjap(const char *response, esp_wifi_info_t *out)
{
    const char *p;
    int n;

    if (response == NULL || out == NULL)
        return false;

    out->ssid[0] = '\0';
    out->bssid[0] = '\0';
    out->channel = 0;
    out->rssi = 0;

    p = strstr(response, "+CWJAP:");
    if (p == NULL)
        return false;

    n = sscanf(p, "+CWJAP:\"%63[^\"]\",\"%17[^\"]\",%d,%d",
               out->ssid, out->bssid, &out->channel, &out->rssi);
    if (n != 4)
        return false;

    return true;
}






static bool esp_at_wait_ready(uint32_t timeout)
{
    uint64_t start = cpu_get_ms();

    
    cpu_delay_ms(1000);

    while (cpu_get_ms() - start < (uint64_t)timeout)
    {
        if (esp_at_write_command("AT", 300))
            return true;
        cpu_delay_ms(300);
    }
    return false;
}
bool esp_at_write_command(const char *command,uint32_t timeout)
{
#if ESP_AT_DEBUG
    printf("Command:%s\n",command);
#endif
    

    esp_at_flush_rx();
    esp_at_usart_write(command);
    at_ack_t ack=esp_at_usart_wait_receive(timeout);
#if ESP_AT_DEBUG
    printf("Response:\n%s\n",rxbuf);
#endif
    return ack==AT_ACK_OK;
}

const char *esp_at_get_respones(void)
{
    return rxbuf;
}

bool esp_at_wifi_init(void)
{
    return esp_at_write_command("AT+CWMODE=1",2000)==AT_ACK_OK;
}

bool esp_at_connect_wifi(const char*ssid,const char *pwd,const char*mac)
{
    if(ssid==NULL||pwd==NULL)
        return false;
    char cmd[128];

    int len=snprintf(cmd,sizeof(cmd),"AT+CWJAP=\"%s\",\"%s\"",ssid,pwd);
    if(mac)
    {
        snprintf(cmd+len,sizeof(cmd)-len,",\"%s\"",mac);
    }
    return esp_at_write_command(cmd,20000);
}

bool esp_at_get_wifi_info(esp_wifi_info_t *info)
{


    if(!esp_at_write_command("AT+CWSTATE?",2000))
    {
        return false;
    }
    if(!parse_cwstate(esp_at_get_respones(),info))
    {
        return false;
    }   
    if(info->connected)
    {
        if(!esp_at_write_command("AT+CWJAP?",2000))
    {
        return false;
    }
    
    if(!parse_cwjap(esp_at_get_respones(),info))
    {
        return false;
    } 
    return true;
    }
    return false;
    
}

bool wifi_is_connect(void)
{
    esp_wifi_info_t info;
    if(esp_at_get_wifi_info(&info))
    {
        return info.connected;
    }
    return false;
}







static bool parse_cipsntptime(const char *response, esp_date_time_t *out)
{
    const char *p;
    char wday[4];
    char mon[4];
    int  dd, hh, mm, ss, yy;
    int  n, i;

    if (response == NULL || out == NULL)
        return false;

    memset(out, 0, sizeof(*out));

    
    p = strstr(response, "+CIPSNTPTIME:");
    if (p == NULL)
        return false;

    
    n = sscanf(p, "+CIPSNTPTIME:%3s %3s %d %d:%d:%d %d",
               wday, mon, &dd, &hh, &mm, &ss, &yy);
    if (n != 7)
        return false;

    
    out->weekday = 0xFF;
    for (i = 0; i < 7; i++)
    {
        if (strcmp(wday, g_week_name[i]) == 0)
        {
            out->weekday = (uint8_t)i;
            break;
        }
    }

    
    out->month = 0;
    for (i = 0; i < 12; i++)
    {
        if (strcmp(mon, g_mon_name[i]) == 0)
        {
            out->month = (uint8_t)(i + 1);
            break;
        }
    }
    if (out->month == 0)
        return false;

    out->year = (uint16_t)yy;
    out->day  = (uint8_t)dd;
    out->hour = (uint8_t)hh;
    out->min  = (uint8_t)mm;
    out->sec  = (uint8_t)ss;

    return true;
}


bool esp_at_init_sntp(void)
{
    if(!esp_at_write_command("AT+CIPSNTPCFG=1,8",2000))
    {
        return false;
    }
    
    return true;
}

bool esp_at_get_time(esp_date_time_t *date)
{
    if(!esp_at_write_command("AT+CIPSNTPTIME?",2000))
    {
        return false;
    }

    if(!parse_cipsntptime(esp_at_get_respones(),date))
    {
        return false;
    }
    return true;
}



const char *esp_at_http_get(const char *url)
{
   char *txbuf=rxbuf;
    snprintf(txbuf,sizeof(rxbuf),"AT+HTTPCLIENT=2,1,\"%s\",,,2",url);
    bool ret= esp_at_write_command(txbuf,5000);
    return ret?esp_at_get_respones():NULL;
}




