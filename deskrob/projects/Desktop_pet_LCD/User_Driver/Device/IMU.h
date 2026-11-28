#ifndef _IMU_H_
#define _IMU_H_

#define USE_IIC_DRV //使用IIC驱动宏

#ifndef USE_IIC_DRV
#define USE_SPI_DEV
#endif

#include <math.h>
#include <stdint.h>
#include <stddef.h>
#include "u_i2c.h"
#include "u_spi.h"
#include "lsm6dso16is_reg.h"

extern stmdev_ctx_t dev_ctx;

/* 仅由 IMU 采样任务调用；0 成功，非 0 失败。 */
int IMU_init(void);
void tap_detect_reset(const float acc_mg[3]);
uint8_t tap_detect(float acc_mg[3], uint32_t tick_ms);

/* 加速度快照 mailbox：发布方为 weak_up_task，读取方用快照避免 I2C 总线竞争 */
void imu_acc_publish(const int16_t raw[3]);
uint8_t imu_acc_snapshot(int16_t out[3]);   /* 0:成功 1:失败 */

#endif