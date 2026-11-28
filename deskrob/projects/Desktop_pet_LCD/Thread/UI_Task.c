#include "UI_Task.h"
#include "app_msg.h"
#include "infrared_task.h"
#include "context/guicontext.h"
#include "event/event.h"
#include "graphics/gfx.h"
#include "logic/main.h"
#include <drv/tick.h>

#define UI_TASK_PRIORITY 5
#define UI_TASK_STACK_SIZE 4096
#define ABSENCE_STANDBY_MS 60000
#define UI_STANDBY_DELAY_MS 40

extern void user_loop(bool render);
k_task_handle_t ui_task_handle;

static bool sleeping;
static bool hardware_backlight;
static bool absence_timing;
static uint64_t absence_since;

__attribute__((weak)) bool ui_board_set_backlight(bool on)
{
    (void)on;
    return false;
}

static void enter_standby(void)
{
    sleeping = true;
    infrared_set_standby(true);
    hardware_backlight = ui_board_set_backlight(false);
    if (!hardware_backlight) {
        const rect_t screen = { 0, 0, 240, 240 };
        g_gfx_op.fill_rect(&screen, COLOR_BLACK);
    }
}

void ui_standby_note_activity(void)
{
    absence_timing = false;
    if (!sleeping) return;

    sleeping = false;
    infrared_set_standby(false);
    if (hardware_backlight) {
        ui_board_set_backlight(true);
        if (ui_get_current_page() == 0) ui_main_on_wake_tap();
    } else {
        /* The software blank changed panel contents outside FlyThings. */
        gui_context_open_page(ui_get_current_page());
    }
}

static void update_standby(void)
{
    infrared_snapshot_t heat = infrared_get_snapshot();
    if (heat.presence == INFRARED_PRESENT) {
        ui_standby_note_activity();
    } else if (heat.presence == INFRARED_ABSENT && !sleeping) {
        uint64_t now = csi_tick_get_ms();
        if (!absence_timing) {
            absence_timing = true;
            absence_since = now;
        } else if (now - absence_since >= ABSENCE_STANDBY_MS) {
            enter_standby();
        }
    } else {
        absence_timing = false;
    }
}

static void ui_task_fun(void *arg)
{
    (void)arg;
    for (;;) {
        update_standby();
        if (sleeping) event_poll();
        user_loop(!sleeping);
        csi_kernel_delay_ms(sleeping ? UI_STANDBY_DELAY_MS : 1);
    }
}

void UI_Task_Create(void)
{
    csi_kernel_task_new(ui_task_fun, "ui_task_fun", NULL,
                        UI_TASK_PRIORITY, 0, NULL,
                        UI_TASK_STACK_SIZE, &ui_task_handle);
}
