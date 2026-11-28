#include "Gimbal_Task.h"
#include "infrared_task.h"
#include <drv/tick.h>
#include <math.h>

#define GIMBAL_TASK_PRIORITY 6
#define GIMBAL_TASK_STACK_SIZE 1024
#define LOOP_MS 10
#define MAX_SPEED_DPS 66.0f
#define MAX_ACCEL_DPS2 240.0f
#define CONTROL_DT (LOOP_MS / 1000.0f)
#define MANUAL_OVERRIDE_MS 750
#define TRACK_DEADZONE_PX 2.0f
#define TRACK_GAIN 0.55f
#define TRACK_MAX_OFFSET_DEG 5.0f
#define TRACK_MIN_DEG 10.0f
#define TRACK_MAX_DEG 170.0f

typedef struct {
    float position;
    float target;
    float velocity;
    uint32_t pulse_angle_x10;
    bool automatic;
} gimbal_axis_t;

static gimbal_axis_t axes[2];
static volatile bool tracking_enabled;
static uint64_t manual_ms;
static bool manual_override;
k_task_handle_t gimbal_task_handle;

static float clamp(float value, float low, float high)
{
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static void hold_axis(gimbal_axis_t *axis)
{
    axis->target = axis->pulse_angle_x10 / 10.0f;
    axis->position = axis->target;
    axis->velocity = 0.0f;
    axis->automatic = false;
}

static void cancel_tracking(void)
{
    for (unsigned ch = 0; ch < 2; ch++) {
        if (axes[ch].automatic) hold_axis(&axes[ch]);
    }
}

static void track_axis(gimbal_axis_t *axis, float error)
{
    if (fabsf(error) <= TRACK_DEADZONE_PX) {
        /* Cancel any remaining automatic travel as the target enters deadband. */
        if (axis->automatic) hold_axis(axis);
        return;
    }
    if ((error < 0.0f && axis->position <= TRACK_MIN_DEG) ||
        (error > 0.0f && axis->position >= TRACK_MAX_DEG)) {
        if (axis->automatic) hold_axis(axis);
        return;
    }
    float offset = (fabsf(error) - TRACK_DEADZONE_PX) * TRACK_GAIN;
    offset = fminf(offset, TRACK_MAX_OFFSET_DEG);
    float target = axis->position + copysignf(offset, error);
    axis->target = error > 0.0f ? fminf(target, TRACK_MAX_DEG)
                                : fmaxf(target, TRACK_MIN_DEG);
    axis->automatic = true;
}

static void slew(gimbal_axis_t *axis, unsigned ch)
{
    float error = axis->target - axis->position;
    if (error == 0.0f && axis->velocity == 0.0f) return;

    /* Brake as the remaining distance shrinks. A reversal first decelerates
     * the axis, while an invalid thermal target is held immediately. */
    float dv = MAX_ACCEL_DPS2 * CONTROL_DT;
    /* Reserve this tick's travel as well as the continuous braking distance. */
    float braking_speed = sqrtf(dv * dv + 2.0f * MAX_ACCEL_DPS2 * fabsf(error)) - dv;
    float desired = copysignf(fminf(MAX_SPEED_DPS, braking_speed), error);
    float velocity = axis->velocity + clamp(desired - axis->velocity, -dv, dv);
    float position = clamp(axis->position + velocity * CONTROL_DT, 0.0f, 180.0f);
    if (fabsf(error) <= dv * CONTROL_DT && fabsf(axis->velocity) <= dv) {
        position = axis->target;
        velocity = 0.0f;
    }
    if (position <= 0.0f || position >= 180.0f) velocity = 0.0f;

    uint32_t angle_x10 = (uint32_t)(position * 10.0f + 0.5f);
    if (angle_x10 != axis->pulse_angle_x10 && gimbal_set_angle_x10(ch, angle_x10) < 0) {
        hold_axis(axis);
        return;
    }
    axis->pulse_angle_x10 = angle_x10;
    axis->position = position;
    axis->velocity = velocity;
}

static bool gimbal_is_idle(void)
{
    return axes[0].position == axes[0].target && axes[0].velocity == 0.0f &&
           axes[1].position == axes[1].target && axes[1].velocity == 0.0f;
}

static void gimbal_task_fun(void *arg)
{
    (void)arg;
    uint32_t last_sequence = 0;
    for (;;) {
        infrared_snapshot_t heat = infrared_get_snapshot();
        uint64_t now = csi_tick_get_ms();
        if (!tracking_enabled || !heat.target_valid ||
            (manual_override && (!gimbal_is_idle() || now - manual_ms < MANUAL_OVERRIDE_MS))) {
            cancel_tracking();
            last_sequence = heat.sequence;
        } else if (heat.sequence != last_sequence) {
            manual_override = false;
            last_sequence = heat.sequence;
            track_axis(&axes[PWM_CH_PAN], heat.x - 15.5f);
            track_axis(&axes[PWM_CH_TILT], heat.y - 11.5f);
        }

        slew(&axes[PWM_CH_PAN], PWM_CH_PAN);
        slew(&axes[PWM_CH_TILT], PWM_CH_TILT);
        csi_kernel_delay_ms(gimbal_is_idle() && infrared_is_standby() ? 40 : LOOP_MS);
    }
}

void Gimbal_Task_Create(void)
{
    for (unsigned ch = 0; ch < 2; ch++) {
        axes[ch].position = axes[ch].target = gimbal_get_angle(ch);
        axes[ch].pulse_angle_x10 = (uint32_t)axes[ch].position * 10;
    }
    csi_kernel_task_new(gimbal_task_fun, "gimbal_task_fun", NULL,
                        GIMBAL_TASK_PRIORITY, 0, NULL,
                        GIMBAL_TASK_STACK_SIZE, &gimbal_task_handle);
}

void gimbal_tracking_set_enabled(bool enabled)
{
    if (tracking_enabled == enabled) return;

    csi_kernel_sched_suspend();
    tracking_enabled = enabled;
    if (!enabled) cancel_tracking();
    csi_kernel_sched_resume(0);
}

static void begin_manual_command(void)
{
    cancel_tracking();
    manual_ms = csi_tick_get_ms();
    manual_override = true;
}

void gimbal_target_set_angle(uint32_t ch, uint32_t deg)
{
    if (ch >= 2) return;

    csi_kernel_sched_suspend();
    begin_manual_command();
    axes[ch].target = deg > 180 ? 180.0f : (float)deg;
    csi_kernel_sched_resume(0);
}

void gimbal_target_add_angle(uint32_t ch, int32_t delta)
{
    if (ch >= 2) return;

    csi_kernel_sched_suspend();
    begin_manual_command();
    axes[ch].target = clamp(axes[ch].target + (float)delta, 0.0f, 180.0f);
    csi_kernel_sched_resume(0);
}

void gimbal_target_hold(uint32_t ch)
{
    if (ch >= 2) return;

    csi_kernel_sched_suspend();
    begin_manual_command();
    hold_axis(&axes[ch]);
    csi_kernel_sched_resume(0);
}
