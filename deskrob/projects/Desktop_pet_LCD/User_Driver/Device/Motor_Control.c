#include "Motor_Control.h"
#include "u_motor.h"
#include "log.h"
#include <drv/tick.h>

/* ============================ 参数配置 ============================ */

#define MC_NOLOAD_RPM       75.0f    /* N20减速电机空载转速(RPM) */
#define MC_PWM_MAX          1000     /* PWM满量程(对应u_motor的MOTOR_SPEED_MAX) */
#define MC_MIN_PWM          500      /* 单轮最低PWM幅度, 防止走直线校正把弱轮压停 */

/* 轮速PID(目标RPM → PWM)
 * 调大Kp/Ki, 使存在持续速度偏差时输出能顶到接近满量程, 逼电机达到目标转速 */
#define MC_SPEED_KP         6.0f
#define MC_SPEED_KI         1.0f
#define MC_SPEED_KD         0.05f

/* 走直线: 编码器里程差校正(左-右累计计数差 → 转向补偿)
 * 注意: 里程差会不断累积, 必须用小增益且限幅, 否则会饱和并压停某一轮。
 * 使用P校正即可, 关掉积分避免对无界里程差的积分饱和。 */
#define MC_STRAIGHT_KP      0.008f
#define MC_STRAIGHT_KI      0.0f
#define MC_STRAIGHT_KD      0.0f
#define MC_STRAIGHT_LIMIT   150     /* 走直线校正最大修正量(占PWM比例) */

/* ============================ 内部数据结构 ============================ */

typedef struct {
    float kp, ki, kd;
    float integral;
    float last_error;
    uint32_t last_dt_ms;      /* 上次周期, 用于误差积分归一化 */
} mc_pid_t;

/* ============================ 内部变量 ============================ */

static mc_state_t s_state = MC_STOP;
static float s_setpoint_rpm = 0.0f;   /* 目标轮速(RPM) */

static mc_pid_t s_pid_l = { .kp = MC_SPEED_KP, .ki = MC_SPEED_KI, .kd = MC_SPEED_KD };
static mc_pid_t s_pid_r = { .kp = MC_SPEED_KP, .ki = MC_SPEED_KI, .kd = MC_SPEED_KD };
static mc_pid_t s_straight = { .kp = MC_STRAIGHT_KP, .ki = MC_STRAIGHT_KI, .kd = MC_STRAIGHT_KD };

/* 直线里程基线(状态切换时记录, 用于计算两轮里程差) */
static int32_t s_base_enc_l = 0;
static int32_t s_base_enc_r = 0;

/* 实际转速缓存(mc_update刷新) */
static volatile float s_actual_l = 0.0f;
static volatile float s_actual_r = 0.0f;

/* 调试计数 */
static uint32_t s_dbg_cnt = 0;

/* ============================ 内部函数 ============================ */

static void  pid_reset(mc_pid_t *p)
{
    p->integral    = 0.0f;
    p->last_error  = 0.0f;
    p->last_dt_ms  = 0;
}

static float pid_update(mc_pid_t *p, float setpoint, float actual, uint32_t dt_ms)
{
    float err  = setpoint - actual;
    float dt   = (dt_ms > 0) ? (float)dt_ms : 1.0f;

    /* 积分(带抗饱和) */
    p->integral += err * dt;
    if (p->integral >  MC_PWM_MAX) p->integral =  MC_PWM_MAX;
    if (p->integral < -MC_PWM_MAX) p->integral = -MC_PWM_MAX;

    /* 微分 */
    float deriv = (err - p->last_error) / dt;
    p->last_error = err;
    p->last_dt_ms = dt_ms;

    float out = p->kp * err + p->ki * p->integral + p->kd * deriv;

    /* 输出限幅 */
    if (out >  MC_PWM_MAX) out =  MC_PWM_MAX;
    if (out < -MC_PWM_MAX) out = -MC_PWM_MAX;
    return out;
}

static float clamp_f(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

/* 最小PWM下限保护: 保证在目标运动方向(tar)上, cmd的幅度至少为min_mag
 * 避免走直线校正把较弱的轮压到停转 */
static float mc_floor_for_target(float cmd, float tar, float min_mag)
{
    if (tar > 0.0f) {
        if (cmd < min_mag) return min_mag;
    } else if (tar < 0.0f) {
        if (cmd > -min_mag) return -min_mag;
    }
    return cmd;
}

/* RPM → 开环PWM(用于转向等无需闭环的场景) */
static float rpm_to_pwm(float rpm)
{
    float pwm = (rpm / MC_NOLOAD_RPM) * MC_PWM_MAX;
    return clamp_f(pwm, -MC_PWM_MAX, MC_PWM_MAX);
}

/* 状态切换: 复位PID并记录里程基线 */
static void mc_begin_state(mc_state_t st, float rpm)
{
    s_state        = st;
    s_setpoint_rpm = rpm;

    pid_reset(&s_pid_l);
    pid_reset(&s_pid_r);
    pid_reset(&s_straight);

    s_base_enc_l = motor_get_encoder(MOTOR_LEFT);
    s_base_enc_r = motor_get_encoder(MOTOR_RIGHT);

    LOG_INFO("MC state=%d, setpoint=%.1f rpm", (int)st, rpm);
}

/* ============================ 外部API ============================ */

void mc_init(void)
{
    s_state        = MC_STOP;
    s_setpoint_rpm = 0.0f;
    s_actual_l = 0.0f;
    s_actual_r = 0.0f;
    pid_reset(&s_pid_l);
    pid_reset(&s_pid_r);
    pid_reset(&s_straight);
    LOG_INFO("MotorControl init");
}

void mc_forward(float rpm)
{
    mc_begin_state(MC_FORWARD, (rpm > 0) ? rpm : 0.0f);
}

void mc_backward(float rpm)
{
    mc_begin_state(MC_BACKWARD, (rpm > 0) ? rpm : 0.0f);
}

void mc_turn_left(float rpm)
{
    mc_begin_state(MC_LEFT, (rpm > 0) ? rpm : 0.0f);
}

void mc_turn_right(float rpm)
{
    mc_begin_state(MC_RIGHT, (rpm > 0) ? rpm : 0.0f);
}

void mc_stop(void)
{
    mc_begin_state(MC_STOP, 0.0f);
    motor_coast(MOTOR_LEFT);
    motor_coast(MOTOR_RIGHT);
}

mc_state_t mc_get_state(void)
{
    return s_state;
}

float mc_get_setpoint_rpm(void)
{
    return s_setpoint_rpm;
}

float mc_get_actual_rpm(uint32_t motor)
{
    return (motor == MOTOR_LEFT) ? s_actual_l : s_actual_r;
}


void mc_update(void)
{
    /* 采样实际转速 */
    s_actual_l = motor_get_rpm(MOTOR_LEFT);
    s_actual_r = motor_get_rpm(MOTOR_RIGHT);

    if (s_state == MC_STOP) {
        return;   /* 停止态在mc_stop中已coast, 这里保持 */
    }

    /* 周期: 使用上次调用后的时间差, 无则默认20ms */
    uint32_t dt_ms = 20;

    if (s_state == MC_LEFT || s_state == MC_RIGHT) {
        /* 原地转向: 开环, 两轮反向等速 */
        int32_t pwm = (int32_t)rpm_to_pwm(s_setpoint_rpm);
        if (s_state == MC_LEFT) {
            motor_set_speed(MOTOR_LEFT,  -pwm);
            motor_set_speed(MOTOR_RIGHT,  pwm);
        } else {
            motor_set_speed(MOTOR_LEFT,   pwm);
            motor_set_speed(MOTOR_RIGHT, -pwm);
        }
        return;
    }

    /* 前进/后退: 目标轮速(带方向) */
    float target = (s_state == MC_FORWARD) ?  s_setpoint_rpm
                                             : -s_setpoint_rpm;

    /* 两轮里程差(左-右), 用于走直线校正 */
    int32_t enc_l = motor_get_encoder(MOTOR_LEFT)  - s_base_enc_l;
    int32_t enc_r = motor_get_encoder(MOTOR_RIGHT) - s_base_enc_r;
    float   dist_diff = (float)(enc_l - enc_r);

    /* 转向补偿: 左轮里程领先(dist_diff>0)时 steer>0 -> 减左加右, 走直线 */
    float steer = pid_update(&s_straight, dist_diff, 0.0f, dt_ms);

    /* 限幅: 走直线校正只是小修正, 绝不能压停某个轮 */
    steer = clamp_f(steer, -MC_STRAIGHT_LIMIT, MC_STRAIGHT_LIMIT);

    /* 各轮速度闭环PID */
    float cmd_l = pid_update(&s_pid_l, target, s_actual_l, dt_ms);
    float cmd_r = pid_update(&s_pid_r, target, s_actual_r, dt_ms);

    cmd_l = clamp_f(cmd_l - steer, -MC_PWM_MAX, MC_PWM_MAX);
    cmd_r = clamp_f(cmd_r + steer, -MC_PWM_MAX, MC_PWM_MAX);

    /* 最小PWM下限保护: 保证两轮在运动方向上始终有足够驱动, 防止弱轮被压停 */
    cmd_l = mc_floor_for_target(cmd_l, target, MC_MIN_PWM);
    cmd_r = mc_floor_for_target(cmd_r, target, MC_MIN_PWM);

    /* 调试日志: 每约0.5s打印一次, 观察PID输出 */
    if ((++s_dbg_cnt % 25) == 0) {
        LOG_INFO("MC lin set=%.0f rpmL=%.1f rpmR=%.1f cmdL=%d cmdR=%d diff=%.0f",
                 target, s_actual_l, s_actual_r,
                 (int)cmd_l, (int)cmd_r, dist_diff);
    }

    motor_set_speed(MOTOR_LEFT,  (int32_t)cmd_l);
    motor_set_speed(MOTOR_RIGHT, (int32_t)cmd_r);
}
