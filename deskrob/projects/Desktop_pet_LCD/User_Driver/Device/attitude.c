#include "attitude.h"
#include <math.h>
#include <string.h>

/* ===== 姿态角快照 mailbox（双缓冲 + seqlock） ===== */
/* 发布者：weak_up_task（唯一的姿态解算方） */
/* 读取者：page4 云台稳定等 UI 上下文，避免多任务直接访问滤波器内部状态 */
static attitude_t s_att_buf[2];
static volatile uint8_t s_att_seq = 0;

void attitude_publish(const attitude_t *att)
{
    if (att == NULL) return;
    /* 先写非活跃缓冲，再切换序号，保证读者不会读到写一半的数据 */
    uint8_t next = (uint8_t)((s_att_seq + 1U) & 0x01U);
    s_att_buf[next] = *att;
    s_att_seq++;
}

uint8_t attitude_snapshot(attitude_t *out)
{
    uint8_t retry = 3;

    if (out == NULL) return 1;
    while (retry-- > 0) {
        uint8_t s1 = s_att_seq;
        *out = s_att_buf[s1 & 0x01U];
        /* 读取前后序号一致，说明未与发布动作重叠 */
        if (s1 == s_att_seq) return 0;
    }
    return 1;   /* 连续失败，本帧放弃 */
}

/* ==================== 可调参数 ==================== */
/* 过程噪声: 越大越信加速度计(响应快但抖)，越小越信陀螺(平滑但收敛慢) */
#define KF_Q_ANGLE      0.0008f     /* 角度过程噪声 (deg^2/s) */
#define KF_Q_BIAS       0.003f      /* 零偏过程噪声 (dps^2/s)，陀螺漂移越大此值越大 */
/* 观测噪声: 加速度计测角方差，振动大的场景可调大以压低加计权重 */
#define KF_R_MEAS       1.2f        /* 加速度计测角噪声 (deg^2) */
/* 加速度计可信门限: 合加速度须落在 1g 附近，否则视为存在运动加速度，不采信 */
#define ACC_MAG_MIN_MG  800.0f
#define ACC_MAG_MAX_MG  1200.0f
#define RAD2DEG_F       57.2957795f

/* ==================== 单轴 2 状态滤波器 ==================== */
/* 状态: x0=角度(deg), x1=陀螺零偏(dps)
 * 预测: x0 += (gyro - x1) * dt
 * 更新: 用加速度计解算的角度做观测 */
typedef struct {
    float angle;
    float bias;
    float p00, p01, p10, p11;   /* 协方差矩阵 P */
} kf_axis_t;

static kf_axis_t kf_roll;
static kf_axis_t kf_pitch;

static void kf_reset(kf_axis_t *kf, float init_angle)
{
    kf->angle = init_angle;
    kf->bias  = 0.0f;
    /* 初始不确定度: 角度给较大方差(依赖加计收敛)，零偏给中等方差 */
    kf->p00 = 10.0f;
    kf->p01 = 0.0f;
    kf->p10 = 0.0f;
    kf->p11 = 1.0f;
}

static void kf_predict(kf_axis_t *kf, float gyro_dps, float dt)
{
    /* 状态预测: 角度 = 角度 + (角速度 - 零偏) * dt */
    kf->angle += (gyro_dps - kf->bias) * dt;

    /* P = F*P*F' + Q, 其中 F = [1, -dt; 0, 1]，按矩阵乘法展开 */
    float p01 = kf->p01 - dt * kf->p11;   /* p01' = p01 - dt*p11 */
    float p11 = kf->p11 + KF_Q_BIAS * dt; /* p11' = p11 + Q_bias */
    kf->p00 = kf->p00 - dt * kf->p10 - dt * kf->p01 + dt * dt * kf->p11 + KF_Q_ANGLE * dt;
    kf->p10 = kf->p10 - dt * kf->p11;
    kf->p01 = p01;
    kf->p11 = p11;
}

static void kf_update(kf_axis_t *kf, float meas_deg)
{
    /* 新息、新息方差、卡尔曼增益 */
    float y = meas_deg - kf->angle;
    float s = kf->p00 + KF_R_MEAS;
    float k0 = kf->p00 / s;
    float k1 = kf->p10 / s;

    /* 状态更新 */
    kf->angle += k0 * y;
    kf->bias  += k1 * y;

    /* P = (I - K*H) * P, H = [1, 0] */
    float p00 = kf->p00, p01 = kf->p01, p10 = kf->p10, p11 = kf->p11;
    kf->p00 = (1.0f - k0) * p00;
    kf->p01 = (1.0f - k0) * p01;
    kf->p10 = p10 - k1 * p00;
    kf->p11 = p11 - k1 * p01;
}

/* ==================== 对外接口 ==================== */

/* 由加速度计解算 Roll/Pitch(假定静止，仅受重力) */
static void acc_to_euler(const float acc_mg[3], float *roll_deg, float *pitch_deg)
{
    float ax = acc_mg[0], ay = acc_mg[1], az = acc_mg[2];

    *roll_deg  = atan2f(ay, az) * RAD2DEG_F;
    *pitch_deg = atan2f(-ax, sqrtf(ay * ay + az * az)) * RAD2DEG_F;
}

void attitude_init(const float acc_mg[3])
{
    float roll0 = 0.0f, pitch0 = 0.0f;

    if (acc_mg != NULL) {
        float mag = sqrtf(acc_mg[0] * acc_mg[0] +
                          acc_mg[1] * acc_mg[1] +
                          acc_mg[2] * acc_mg[2]);
        if (mag > ACC_MAG_MIN_MG && mag < ACC_MAG_MAX_MG) {
            acc_to_euler(acc_mg, &roll0, &pitch0);
        }
    }

    kf_reset(&kf_roll, roll0);
    kf_reset(&kf_pitch, pitch0);
}

void attitude_update(const float gyro_mdps[3], const float acc_mg[3],
                     float dt_s, attitude_t *out)
{
    if (out == NULL || dt_s <= 0.0f) return;

    /* mdps -> dps */
    float gx = gyro_mdps[0] / 1000.0f;
    float gy = gyro_mdps[1] / 1000.0f;

    /* ---- 预测: 陀螺积分 ---- */
    kf_predict(&kf_roll,  gx, dt_s);
    kf_predict(&kf_pitch, gy, dt_s);

    /* ---- 更新: 合加速度接近 1g 才采信加速度计，
     *      否则视为存在运动/冲击加速度，仅靠陀螺推算 ---- */
    out->acc_valid = 0;
    if (acc_mg != NULL) {
        float mag = sqrtf(acc_mg[0] * acc_mg[0] +
                          acc_mg[1] * acc_mg[1] +
                          acc_mg[2] * acc_mg[2]);
        if (mag > ACC_MAG_MIN_MG && mag < ACC_MAG_MAX_MG) {
            float roll_meas, pitch_meas;
            acc_to_euler(acc_mg, &roll_meas, &pitch_meas);
            kf_update(&kf_roll,  roll_meas);
            kf_update(&kf_pitch, pitch_meas);
            out->acc_valid = 1;
        }
    }

    out->roll  = kf_roll.angle;
    out->pitch = kf_pitch.angle;
}
