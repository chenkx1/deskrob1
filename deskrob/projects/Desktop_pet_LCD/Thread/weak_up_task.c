#include "weak_up_task.h"
#include "IMU.h"
#include "attitude.h"
#include "app_msg.h"
#include "log.h"
#include <string.h>


#define WEAK_UP_TASK_PRIORITY 2
#define WEAK_UP_TASK_STACK_SIZE 4096

k_task_handle_t weak_up_task_handle;

static int16_t data_raw_acceleration[3];
static float_t acceleration_mg[3];
static int16_t data_raw_angular_rate1[3];
static float_t angular_rate_mdps1[3];

/* 姿态解算输出与节拍计时 */
static attitude_t s_attitude;
static uint32_t s_att_last_tick = 0;
static volatile uint32_t s_att_publish_tick = 0;

/* UI 只提交请求，传感器和滤波器仍由本任务独占。 */
static volatile uint8_t s_reset_pending = 0;
static volatile uint8_t s_imu_ready = 0;
static uint8_t s_att_initialized = 0;
static uint32_t s_reset_tick = 0;

void imu_request_reset(void)
{
    csi_kernel_sched_suspend();
    s_imu_ready = 0;
    s_reset_pending = 1;
    csi_kernel_sched_resume(0);
}

uint8_t imu_is_ready(void)
{
    return s_imu_ready && !s_reset_pending &&
           (uint32_t)(csi_kernel_get_ticks() - s_att_publish_tick) <= 200U;
}

static int imu_reset_state(void)
{
    s_imu_ready = 0;
    s_att_initialized = 0;
    memset(data_raw_acceleration, 0, sizeof(data_raw_acceleration));
    memset(acceleration_mg, 0, sizeof(acceleration_mg));
    memset(data_raw_angular_rate1, 0, sizeof(data_raw_angular_rate1));
    memset(angular_rate_mdps1, 0, sizeof(angular_rate_mdps1));
    memset(&s_attitude, 0, sizeof(s_attitude));
    attitude_init(NULL); /* 清理角度、零偏估计与协方差。 */
    attitude_publish(&s_attitude);
    imu_acc_publish(data_raw_acceleration);
    tap_detect_reset(NULL);
    LOG_INFO("[IMU] reset start");
    if (IMU_init() != 0) {
        LOG_ERROR("[IMU] reset failed; press reset on page4 to retry");
        return -1;
    }
    s_reset_tick = csi_kernel_get_ticks();
    s_att_last_tick = s_reset_tick;
    return 0;
}

static void weak_up_task_fun(void *arg)
{
    int imu_ok = (imu_reset_state() == 0);

    while (1) {
        uint8_t reset;
        uint8_t drdy = 0;
        uint8_t tap_result;
        uint32_t now;
        float dt;

        csi_kernel_sched_suspend();
        reset = s_reset_pending;
        s_reset_pending = 0;
        csi_kernel_sched_resume(0);
        if (reset) imu_ok = (imu_reset_state() == 0);
        if (!imu_ok) goto sample_wait;

        /* 两组数据均须是成功读取的新样本，不能积分失败或陈旧数据。 */
        if (lsm6dso16is_xl_flag_data_ready_get(&dev_ctx, &drdy) != 0 || !drdy ||
            lsm6dso16is_acceleration_raw_get(&dev_ctx, data_raw_acceleration) != 0)
            goto sample_wait;
        drdy = 0;
        if (lsm6dso16is_gy_flag_data_ready_get(&dev_ctx, &drdy) != 0 || !drdy ||
            lsm6dso16is_angular_rate_raw_get(&dev_ctx, data_raw_angular_rate1) != 0)
            goto sample_wait;

        for (int i = 0; i < 3; i++) {
            acceleration_mg[i] = lsm6dso16is_from_fs2g_to_mg(data_raw_acceleration[i]);
            angular_rate_mdps1[i] = lsm6dso16is_from_fs2000dps_to_mdps(data_raw_angular_rate1[i]);
        }
        now = csi_kernel_get_ticks();
        if (!s_att_initialized) {
            float mag = sqrtf(acceleration_mg[0] * acceleration_mg[0] +
                              acceleration_mg[1] * acceleration_mg[1] +
                              acceleration_mg[2] * acceleration_mg[2]);
            /* 等传感器恢复，用新鲜的重力观测重建初始姿态。 */
            if ((uint32_t)(now - s_reset_tick) < 250U ||
                mag <= 800.0f || mag >= 1200.0f)
                goto sample_wait;
            attitude_init(acceleration_mg);
            tap_detect_reset(acceleration_mg); /* 首帧不把重力阶跃当敲击。 */
            s_att_last_tick = now - 20U;
            s_att_initialized = 1;
        }
        dt = (float)(now - s_att_last_tick) / 1000.0f;
        /* 长时间缺样后丢弃这一段积分，下一份新样本可恢复更新。 */
        s_att_last_tick = now;
        if (dt <= 0.001f || dt >= 1.0f) goto sample_wait;
        attitude_update(angular_rate_mdps1, acceleration_mg, dt, &s_attitude);
        attitude_publish(&s_attitude);
        imu_acc_publish(data_raw_acceleration);
        s_att_publish_tick = now;
        if (!s_imu_ready && !s_reset_pending) {
            s_imu_ready = 1;
            LOG_INFO("[IMU] reset ready");
        }

        if (!s_reset_pending && (uint32_t)(now - s_reset_tick) >= 2000U &&
            !ui_is_page_switch_blocked() && ui_get_current_page() != 4) {
            tap_result = tap_detect(acceleration_mg, now);
            if (tap_result == 1) {
                LOG_INFO("Single Tap detected!");
                app_msg_t msg = { .type = APP_MSG_TAP_SINGLE };
                app_msg_send(&msg);
            } else if (tap_result == 2) {
                LOG_INFO("Double Tap detected!");
                app_msg_t msg = { .type = APP_MSG_TAP_DOUBLE };
                app_msg_send(&msg);
            }
        } else {
            tap_detect_reset(acceleration_mg);
        }
sample_wait:
        csi_kernel_delay_ms(20);
    }
}


void WEAK_UP_Task_Create(void)
{
	
	csi_kernel_task_new((k_task_entry_t)weak_up_task_fun,
						"weak_up_task_fun",
                        NULL, 
						WEAK_UP_TASK_PRIORITY, 
						0, 				
						NULL, 			
						WEAK_UP_TASK_STACK_SIZE, 
						&weak_up_task_handle);
}