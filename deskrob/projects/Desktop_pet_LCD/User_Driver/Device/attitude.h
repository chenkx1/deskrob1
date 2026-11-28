#ifndef _ATTITUDE_H_
#define _ATTITUDE_H_

#include <stdint.h>

/**
 * 两轴姿态卡尔曼滤波（Roll / Pitch）
 *
 * 状态向量: [角度, 陀螺零偏]（每个轴各做一次 2 状态 Kalman）
 * 预测: 陀螺仪角速度积分（扣除零偏）
 * 更新: 加速度计解算的重力方向角度（仅在合加速度接近 1g 时可信）
 *
 * 注: 无磁力计，Yaw(偏航)无法由加计+陀螺解算出绝对角度，不在本模块范围内
 */

typedef struct {
    float roll;         /* 横滚角，单位 deg */
    float pitch;        /* 俯仰角，单位 deg */
    uint8_t acc_valid;  /* 本次更新是否采信了加速度计(1:是 0:纯陀螺推算) */
} attitude_t;

/**
 * @brief 初始化滤波器
 * @param acc_mg 上电时三轴加速度(mg)，用于给初值快速收敛；
 *               若此时设备未放平可传 NULL(初值取 0，靠滤波器自行收敛)
 */
void attitude_init(const float acc_mg[3]);

/**
 * @brief 卡尔曼滤波更新一步
 * @param gyro_mdps 三轴角速度，单位 mdps(毫度/秒)，LSM6DSO16IS 原始转换值
 * @param acc_mg    三轴加速度，单位 mg
 * @param dt_s      本次更新的时间步长，单位秒(须与调用周期一致)
 * @param out       输出姿态角
 */
void attitude_update(const float gyro_mdps[3], const float acc_mg[3],
                     float dt_s, attitude_t *out);

/* 姿态角快照 mailbox：发布方为 weak_up_task，读取方用快照获取滤波后姿态，
 * 避免多任务直接访问滤波器内部状态 */
void attitude_publish(const attitude_t *att);
uint8_t attitude_snapshot(attitude_t *out);   /* 0:成功 1:失败 */

#endif
