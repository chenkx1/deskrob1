#include "IMU.h"
#include <csi_kernel.h>
#include <string.h>

stmdev_ctx_t dev_ctx;

/* ===== 加速度快照 mailbox（双缓冲 + seqlock） ===== */
/* 发布者：weak_up_task（唯一的 I2C 读取方） */
/* 读取者：page4 云台稳定等 UI 上下文，避免多任务直接读 I2C 总线 */
static int16_t s_acc_buf[2][3];
static volatile uint8_t s_acc_seq = 0;   /* 每次发布递增，最低位为最新缓冲索引 */

void imu_acc_publish(const int16_t raw[3])
{
    /* 先写非活跃缓冲，再切换序号，保证读者不会读到写一半的数据 */
    uint8_t next = (uint8_t)((s_acc_seq + 1U) & 0x01U);
    s_acc_buf[next][0] = raw[0];
    s_acc_buf[next][1] = raw[1];
    s_acc_buf[next][2] = raw[2];
    s_acc_seq++;
}

uint8_t imu_acc_snapshot(int16_t out[3])
{
    uint8_t retry = 3;

    if (out == NULL) return 1;
    while (retry-- > 0) {
        uint8_t s1 = s_acc_seq;
        const int16_t *src = s_acc_buf[s1 & 0x01U];
        out[0] = src[0];
        out[1] = src[1];
        out[2] = src[2];
        /* 读取前后序号一致，说明未与发布动作重叠 */
        if (s1 == s_acc_seq) return 0;
    }
    return 1;   /* 连续失败，本帧放弃 */
}


/* ===== 可调参数 ===== */
#define TAP_HPF_ALPHA      0.2f    // 高通滤波系数
#define TAP_THRESHOLD_MG   20.0f   // 敲击触发阈值（提高以减少误触发）
#define TAP_RELEASE_MG     15.0f   // 释放阈值，信号必须回落至此以下才算一次敲击真正结束（迟滞防抖）
#define TAP_MIN_GAP_MS     80      // 两次敲击最小间隔 (ms)，用于防抖
#define TAP_MAX_GAP_MS     500     // 双击最大判定间隔 (ms)，超过则视为单击（放宽到 500ms 适应人手指节奏）
#define TAP_COOLDOWN_MS    150     // 单次敲击冷却超时 (ms)，防止信号粘连
#define TAP_SUPPRESS_MS    300     // 事件后抑制时间，单位 ms

/* ===== 双击枚举 ===== */
typedef enum {
    TAP_STATE_IDLE,          // 空闲，等待第一次敲击
    TAP_STATE_COOLDOWN,      // 冷却，等待信号回落（防止一个长脉冲触发多次）
    TAP_STATE_WAIT_SECOND,   // 等待第二次敲击（双击判定窗口）
	TAP_STATE_SUPPRESS       // 新增
} tap_state_t;

/* ===== 静态变量（滤波状态 + 状态机上下文） ===== */
static float prev_raw[3] = {0.0f, 0.0f, 0.0f};
static float prev_hpf[3] = {0.0f, 0.0f, 0.0f};
static tap_state_t tap_state = TAP_STATE_IDLE;
static uint32_t first_tap_time_ms = 0;
static uint8_t  tap_released = 0;    // 信号是否已回落到释放阈值以下（用于防尾部抖动误判双击）


/* ==================== LSM6DSO 驱动接口(IIC) ==================== */
#define IMU_ADDRESS (LSM6DSO16IS_I2C_ADD_H>>1)

static int32_t platform_iic_write(void *handle, uint8_t reg, const uint8_t *bufp, uint16_t len)
{
    uint8_t buff[32];
    buff[0] = reg;
    memcpy(&buff[1], bufp, len);
    int32_t ret = csi_iic_master_send(handle, IMU_ADDRESS, buff, len + 1, 100);
    return (ret == (int32_t)(len + 1)) ? 0 : -1;
}

static int32_t platform_iic_read(void *handle, uint8_t reg, uint8_t *bufp, uint16_t len)
{
    int32_t ret = csi_iic_master_send(handle, IMU_ADDRESS, &reg, 1, 100);
    if (ret != 1) return -1;
    ret = csi_iic_master_receive(handle, IMU_ADDRESS, bufp, len, 100);
    return (ret == (int32_t)len) ? 0 : -1;
}

static void platform_delay(uint32_t ms)
{
    mdelay(ms);
}


/* ==================== LSM6DSOl6is 初始化(直接写设备寄存器) ==================== */
static int lsm6dso16is_init(stmdev_ctx_t *ctx)
{
    uint8_t whoamI = 0;
    uint8_t reg = 0;
    uint32_t start;

    /* 保留原来的两次 ID 读取，第二次也必须确认总线访问成功。 */
    lsm6dso16is_device_id_get(ctx, &whoamI);
    if (lsm6dso16is_device_id_get(ctx, &whoamI) != 0 ||
        whoamI != LSM6DSO16IS_ID) {
        printf("whoamI ERROR:0x%02X\r\n", whoamI);
        return -1;
    }
    printf("LSM6DSO16IS WHO_AM_I = 0x%02X\n", whoamI);

    /* 仅复位 IMU，恢复本工程原有的 ODR、量程和工作模式。 */
    if (lsm6dso16is_write_reg(ctx, LSM6DSO16IS_CTRL1_XL, &reg, 1) != 0 ||
        lsm6dso16is_write_reg(ctx, LSM6DSO16IS_CTRL2_G, &reg, 1) != 0)
        return -1;
    reg = 0x01;
    if (lsm6dso16is_write_reg(ctx, LSM6DSO16IS_CTRL3_C, &reg, 1) != 0)
        return -1;

    /* 总线失败或复位位不清零时退出，不能卡死采样任务。 */
    start = csi_kernel_get_ticks();
    do {
        if (lsm6dso16is_read_reg(ctx, LSM6DSO16IS_CTRL3_C, &reg, 1) != 0)
            return -1;
        if (!(reg & 0x01)) break;
        if ((uint32_t)(csi_kernel_get_ticks() - start) >= 100U)
            return -1;
        csi_kernel_delay_ms(1);
    } while (1);

    reg = 0x30; /* 52 Hz, +/-2 g */
    if (lsm6dso16is_write_reg(ctx, LSM6DSO16IS_CTRL1_XL, &reg, 1) != 0)
        return -1;
    reg = 0x3C; /* 52 Hz, +/-2000 dps */
    if (lsm6dso16is_write_reg(ctx, LSM6DSO16IS_CTRL2_G, &reg, 1) != 0)
        return -1;
    reg = 0x44; /* BDU, IF_INC */
    if (lsm6dso16is_write_reg(ctx, LSM6DSO16IS_CTRL3_C, &reg, 1) != 0)
        return -1;
    reg = 0x00;
    if (lsm6dso16is_write_reg(ctx, LSM6DSO16IS_CTRL5_C, &reg, 1) != 0 ||
        lsm6dso16is_write_reg(ctx, LSM6DSO16IS_CTRL6_C, &reg, 1) != 0 ||
        lsm6dso16is_write_reg(ctx, LSM6DSO16IS_CTRL7_G, &reg, 1) != 0)
        return -1;
    return 0;
}

int IMU_init(void)
{
#ifdef USE_IIC_DRV
    static uint8_t iic_ready = 0;
    if (!iic_ready) {
        int res = iic_init();
        if (res != 0) {
            printf("IIC INIT ERR NUM:%d\n", res);
            return -1;
        }
        iic_ready = 1;
    }
    /* 运行中复位由唯一的采样任务调用，不重复注册 I2C 资源。 */
    dev_ctx.mdelay = platform_delay;
    dev_ctx.write_reg = platform_iic_write;
    dev_ctx.read_reg = platform_iic_read;
    dev_ctx.handle = &master_iic;
#else
    dev_ctx.mdelay = platform_delay;
    dev_ctx.write_reg = platform_spi_write;
    dev_ctx.read_reg = platform_spi_read;
    dev_ctx.handle = &spi_master;
    if (spi_init() != 0) return -1;
#endif
    return lsm6dso16is_init(&dev_ctx);
}

void tap_detect_reset(const float acc_mg[3])
{
    for (int i = 0; i < 3; i++) {
        prev_raw[i] = (acc_mg != NULL) ? acc_mg[i] : 0.0f;
        prev_hpf[i] = 0.0f;
    }
    tap_state = TAP_STATE_IDLE;
    first_tap_time_ms = 0;
    tap_released = 0;
}


/**
  * @brief  敲击检测函数（高通滤波 + 合成幅度 + 单击/双击识别）
  * @param  acc_mg  当前三轴加速度数据（单位 mg），float 数组，长度为 3
  * @param  tick_ms 当前系统运行毫秒数（用于双击定时，必须单调递增）
  * @retval 0: 无动作, 1: 单击, 2: 双击
  */
uint8_t tap_detect(float acc_mg[3], uint32_t tick_ms)
{
    uint8_t ret = 0;

    /* ===== 1. 三轴一阶高通滤波（去除直流分量） ===== */
    for (int i = 0; i < 3; i++) {
        float hpf_val = TAP_HPF_ALPHA * (prev_hpf[i] + acc_mg[i] - prev_raw[i]);
        prev_hpf[i] = hpf_val;
        prev_raw[i] = acc_mg[i];
    }

    /* ===== 2. 计算滤波后的合成幅度（方向无关） ===== */
    float mag = sqrtf(prev_hpf[0] * prev_hpf[0] + 
                      prev_hpf[1] * prev_hpf[1] + 
                      prev_hpf[2] * prev_hpf[2]);
					  
    /* ===== 3. 双击判定 ===== */
    switch (tap_state) 
{
    case TAP_STATE_IDLE:
        tap_released = 0;     // 复位释放标记
        if (mag > TAP_THRESHOLD_MG) {
            first_tap_time_ms = tick_ms;
            tap_state = TAP_STATE_COOLDOWN;
        }
        break;

    case TAP_STATE_COOLDOWN:
        /* 信号必须降到释放阈值以下才算"一次敲击真正结束"，防止尾部抖动 */
        if (mag < TAP_RELEASE_MG) {
            tap_released = 1;
            tap_state = TAP_STATE_WAIT_SECOND;
        } else if (tick_ms - first_tap_time_ms > TAP_COOLDOWN_MS) {
            tap_state = TAP_STATE_IDLE;
        }
        break;

    case TAP_STATE_WAIT_SECOND:
        if (tick_ms - first_tap_time_ms > TAP_MAX_GAP_MS) {
            ret = 1;  // 超时，判定为单击
            tap_state = TAP_STATE_SUPPRESS;
            first_tap_time_ms = tick_ms;
        } else if (tap_released &&                                    // 必须先释放过
                   (tick_ms - first_tap_time_ms > TAP_MIN_GAP_MS) && // 满足最小间隔
                   (mag > TAP_THRESHOLD_MG)) {                        // 再次超出触发阈值
            ret = 2;  // 判定为双击
            tap_state = TAP_STATE_SUPPRESS;
            first_tap_time_ms = tick_ms;
        }
        break;

    case TAP_STATE_SUPPRESS:
        if (tick_ms - first_tap_time_ms > TAP_SUPPRESS_MS) {
            tap_state = TAP_STATE_IDLE;
        }
        break;
}

    return ret;
}