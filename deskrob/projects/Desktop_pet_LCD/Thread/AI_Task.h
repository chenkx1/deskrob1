#ifndef AI_TASK_H_
#define AI_TASK_H_

#include <stdio.h>
#include <string.h>
#include "csi_kernel.h"
#include "AI_module.h"

typedef enum{
	TURN_LEFT,
	TURN_RIGHT,
	LOOK_UP,
	LOOK_DOWN,
	TURN_PAGE_MAIN,
	TURN_PAGE1,
	TURN_PAGE2,
	TURN_PAGE3,
	TURN_PAGE4,
	SET_VOL_UP,
	SET_VOL_DOWN,
	CHANGE_WEATHER
}audio_cmd_t;

extern volatile uint8_t word_flag;

void AI_Task_Create(void);

#endif