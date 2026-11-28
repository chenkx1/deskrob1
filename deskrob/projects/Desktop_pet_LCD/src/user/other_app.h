#ifndef OTHER_APP_H_
#define OTHER_APP_H_

#include <stdint.h>
#include "other_func.h"
#include "dgus_cmd.h"
#include "context/guicontext.h"

#ifndef u8
#define u8 uint8_t
#endif
#ifndef u16
#define u16 uint16_t
#endif
#ifndef u32
#define u32 uint32_t
#endif

void image_set_img(image_t *img, const uint16_t imgid) ;
void user_draw_imagetext_string(imagetext_t *imagetext, const char * str);
void user_draw_imagetext_numble(imagetext_t *imagetext, uint16_t val);
void user_draw_imagetext_numble4(imagetext_t *imagetext, uint16_t val) ;
void user_draw_imagetext_value(imagetext_t *imagetext, char val);


void sys_reset(void);
uint32_t HAL_GetTick(void);
void HAL_Delay(uint32_t ms);

void uart1_send_data(uint8_t *data , uint32_t size);

void Lcd_set_backlight(uint8_t val);
uint8_t Get_Lcd_bkstatus(void);

#endif

