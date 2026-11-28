#ifndef UI_TASK_H_
#define UI_TASK_H_

#include <stdbool.h>
#include "csi_kernel.h"

void UI_Task_Create(void);

/* UI task only: wake the display and restart its no-heat timer. */
void ui_standby_note_activity(void);

/* Optional board override, called only in the UI task. Return true if
 * the physical backlight was switched, false to use software blanking. */
bool ui_board_set_backlight(bool on);

#endif