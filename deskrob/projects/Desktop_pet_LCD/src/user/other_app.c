/*
 * other_app.c
 *
 *  Created on: Jul 20, 2020
 *      Author: laiyj
 */
#include "string.h"
#include "common.h"
#include "devmodule.h"
#include "other_app.h"
#include <stdlib.h>

/*******************************************************************************/
/***************************艺术字控件显示**************************************/
//切换图片控件的图片
void image_set_img(image_t *img, const uint16_t imgid) {
	img->bg.imgid = imgid;
	widget_invalidate((widget_t *) img, NULL);
}
void user_draw_imagetext_string(imagetext_t *imagetext, const char * str) {
	imagetext_set_text(imagetext, str);
}
void user_draw_imagetext_numble(imagetext_t *imagetext, uint16_t val) {
	char buff[5];
	sprintf(buff,"%d",val);
	imagetext_set_text(imagetext,(const char *)buff);
}
void user_draw_imagetext_numble4(imagetext_t *imagetext, uint16_t val) {
	char buff[5];
	sprintf(buff,"%04d",val);
	imagetext_set_text(imagetext,(const char *)buff);
}
void user_draw_imagetext_value(imagetext_t *imagetext, char val) {
//注意：val值范围为 1 - 127
	char buff[3];
	buff[0] = val;
	buff[1] = '\0';
	imagetext_set_text(imagetext,(const char *)buff);
}

static void procOtherMsg(int msgtype,int p1,int p2) {
	switch(msgtype) {
		case DEVMSG_TIMER10ms:

			break;
		case DEVMSG_TIMER50ms:
			break;
		case DEVMSG_TIMER100ms:
			break;
		default :
			break;
	}
}


const S_DEV otherapp = {
		NULL,
		NULL,
		NULL,
		NULL,
		procOtherMsg
};
