#include "u_motor.h"
#include "log.h"
#include "wj_pwm_ll.h"
#include <drv/gpio.h>
#include <drv/tick.h>
#include <drv/porting.h>

/* ============================ 内部变量 ============================ */

/* PWM寄存器基址(与云台共用同一PWM外设, 不调用csi_pwm_init避免重置寄存器) */
static wj_pwm_regs_t *g_pwm_base = (wj_pwm_regs_t *)WJ_PWM_BASE;

/* 电机PWM加载值(根据全局分频器计算, 决定PWM频率) */
static uint32_t g_motor_load = 0;

/* 编码器GPIO句柄(PORTA, 一个端口共享一个中断回调) */
static csi_gpio_t g_enc_gpio;

/* 编码器累计计数值(ISR修改, 主循环读取; 32位ARM上读取原子) */
static volatile int32_t g_enc_left  = 0;
static volatile int32_t g_enc_right = 0;

/* RPM计算: 记录上次采样的编码器值与时间戳 */
static int32_t  g_last_enc_left  = 0;
static int32_t  g_last_enc_right = 0;
static uint64_t g_last_time_left  = 0;
static uint64_t g_last_time_right = 0;

/* 4路编码器引脚掩码合集 */
#define ENC_PIN_MASK  (MOTOR_L_ENC_A_PIN | MOTOR_L_ENC_B_PIN | \
                       MOTOR_R_ENC_A_PIN | MOTOR_R_ENC_B_PIN)


/* ============================ 内部函数 ============================ */

/**
 * @brief 读取PWM全局分频器值(由云台pwm_init设置)
 * @return 实际分频系数(1/2/4/8/16/32/64/128)
 */
static uint32_t read_global_divider(void)
{
    if (wj_pwm_config_get_frq_div(g_pwm_base)) {
        uint32_t sel = wj_pwm_config_get_frq_div_sel(g_pwm_base);
        static const uint32_t div_map[7] = {2U, 4U, 8U, 16U, 32U, 64U, 128U};
        if (sel < 7U) {
            return div_map[sel];
        }
    }
    return 1U;  /* 分频器未使能, 视为不分频 */
}

/**
 * @brief 配置一路电机的PWM输出(加载值 + 初始0%占空比 + 使能输出)
 * @param cmp_idx  CMP寄存器索引(=参考驱动的channel编号, 决定计数器LOAD)
 *                 左电机=3(物理6/7), 右电机=2(物理4/5)
 * @param out_ch1  物理输出通道1(IN1)
 * @param out_ch2  物理输出通道2(IN2)
 *
 * 本芯片LL接口语义:
 *   - write_load_ch / ctl_*_mode / config_output_ch_en 参数为物理通道号
 *   - write_compare_a/b_ch 参数为CMP寄存器索引(=参考channel): PWM<cmp_idx>CMP
 *     其中A(低16位)驱动物理通道2*cmp_idx, B(高16位)驱动2*cmp_idx+1
 *   - 两个电机共用计数器PWM23, LOAD统一由通道MOTOR_LOAD_CH_BASE写入
 */
static void motor_pwm_config_pair(uint32_t cmp_idx, uint32_t out_ch1, uint32_t out_ch2)
{
    /* 向上计数模式(默认即向上, 此处确保) */
    wj_pwm_ctl_ch_up_mode(g_pwm_base, cmp_idx);

    /* 设置周期加载值(两电机共用计数器PWM23, LOAD由通道2/3写入) */
    wj_pwm_counter_write_load_ch(g_pwm_base, MOTOR_LOAD_CH_BASE,     g_motor_load);
    wj_pwm_counter_write_load_ch(g_pwm_base, MOTOR_LOAD_CH_BASE + 1, g_motor_load);

    /* 比较值初始设为load(0%占空比 = 自由停车, 上电安全) */
    wj_pwm_counter_write_compare_a_ch(g_pwm_base, cmp_idx, g_motor_load);
    wj_pwm_counter_write_compare_b_ch(g_pwm_base, cmp_idx, g_motor_load);

    /* 分别使能两路PWM输出 */
    wj_pwm_config_output_ch_en(g_pwm_base, out_ch1);
    wj_pwm_config_output_ch_en(g_pwm_base, out_ch2);
}

/**
 * @brief 写入指定电机两路PWM比较值
 * @param cmp_idx CMP寄存器索引(左=MOTOR_L_CMP_IDX, 右=MOTOR_R_CMP_IDX)
 * @param cmp_in1 IN1比较值(load=0%占空比, 0=100%占空比)
 * @param cmp_in2 IN2比较值
 */
static void motor_write_compare(uint32_t cmp_idx, uint32_t cmp_in1, uint32_t cmp_in2)
{
    wj_pwm_counter_write_compare_a_ch(g_pwm_base, cmp_idx, cmp_in1);
    wj_pwm_counter_write_compare_b_ch(g_pwm_base, cmp_idx, cmp_in2);
}

/**
 * @brief 编码器GPIO中断回调 — 2倍频解码
 *
 *  正交编码器A/B相差90°, 2倍频解码利用A和B各自的上升沿:
 *    A上升沿: B为低 -> 正转(++)  B为高 -> 反转(--)
 *    B上升沿: A为高 -> 正转(++)  A为低 -> 反转(--)
 *  每个编码器周期产生2个计数, 分辨率为2倍频。
 */
static void motor_enc_irq_handler(csi_gpio_t *gpio, uint32_t pins, void *arg)
{
    (void)arg;

    /* 左电机 ENC_A 上升沿 */
    if (pins & MOTOR_L_ENC_A_PIN) {
        g_enc_left += (csi_gpio_read(gpio, MOTOR_L_ENC_B_PIN)) ? -1 : 1;
    }
    /* 左电机 ENC_B 上升沿 */
    if (pins & MOTOR_L_ENC_B_PIN) {
        g_enc_left += (csi_gpio_read(gpio, MOTOR_L_ENC_A_PIN)) ? 1 : -1;
    }
    /* 右电机 ENC_A 上升沿 */
    if (pins & MOTOR_R_ENC_A_PIN) {
        g_enc_right += (csi_gpio_read(gpio, MOTOR_R_ENC_B_PIN)) ? -1 : 1;
    }
    /* 右电机 ENC_B 上升沿 */
    if (pins & MOTOR_R_ENC_B_PIN) {
        g_enc_right += (csi_gpio_read(gpio, MOTOR_R_ENC_A_PIN)) ? 1 : -1;
    }
}

/**
 * @brief 编码器GPIO初始化
 */
static void motor_encoder_init(void)
{
    /* 引脚复用为GPIO功能 */
    csi_pin_set_mux(MOTOR_L_ENC_A_PORT, MOTOR_L_ENC_A_PIN, PIN_FUNC_GPIO);
    csi_pin_set_mux(MOTOR_L_ENC_B_PORT, MOTOR_L_ENC_B_PIN, PIN_FUNC_GPIO);
    csi_pin_set_mux(MOTOR_R_ENC_A_PORT, MOTOR_R_ENC_A_PIN, PIN_FUNC_GPIO);
    csi_pin_set_mux(MOTOR_R_ENC_B_PORT, MOTOR_R_ENC_B_PIN, PIN_FUNC_GPIO);

    /* 初始化GPIO句柄(所有编码器引脚均在PORTA) */
    csi_gpio_init(&g_enc_gpio, MOTOR_L_ENC_A_PORT);

    /* 设为输入 + 上拉(兼容开漏与推挽型编码器) */
    csi_gpio_dir(&g_enc_gpio, ENC_PIN_MASK, GPIO_DIRECTION_INPUT);
    csi_gpio_mode(&g_enc_gpio, ENC_PIN_MASK, GPIO_MODE_PULLUP);

    /* 注册中断回调(PORTA目前无其他中断占用) */
    csi_gpio_attach_callback(&g_enc_gpio, motor_enc_irq_handler, NULL);

    /* 配置上升沿触发并使能 */
    csi_gpio_irq_mode(&g_enc_gpio, ENC_PIN_MASK, GPIO_IRQ_MODE_RISING_EDGE);
    csi_gpio_irq_enable(&g_enc_gpio, ENC_PIN_MASK, true);
}


/* ============================ 外部API ============================ */

int32_t motor_init(void)
{
    /* 1. PWM引脚复用 */
    csi_pin_set_mux(MOTOR_L_IN1_PORT, MOTOR_L_IN1_PIN, MOTOR_L_IN1_FUNC);
    csi_pin_set_mux(MOTOR_L_IN2_PORT, MOTOR_L_IN2_PIN, MOTOR_L_IN2_FUNC);
    csi_pin_set_mux(MOTOR_R_IN1_PORT, MOTOR_R_IN1_PIN, MOTOR_R_IN1_FUNC);
    csi_pin_set_mux(MOTOR_R_IN2_PORT, MOTOR_R_IN2_PIN, MOTOR_R_IN2_FUNC);

    /* 2. 读取云台已设置的全局分频器, 计算电机加载值 */
    uint32_t div = read_global_divider();
    uint32_t count_unit = soc_get_pwm_freq(0U) / 1000000U;   /* MHz */
    g_motor_load = (count_unit * MOTOR_PWM_PERIOD_US) / div;
    if (g_motor_load > 0xFFFFU) {
        g_motor_load = 0xFFFFU;
    }
    if (g_motor_load == 0U) {
        g_motor_load = 1U;
    }

    /* 3. 配置左、右电机PWM
     *    左电机: CMP索引3(物理6/7), 右电机: CMP索引2(物理4/5)
     *    两者共用计数器PWM23, 独立于云台的PWM01(10kHz电机PWM)。
     */
    motor_pwm_config_pair(MOTOR_L_CMP_IDX, MOTOR_L_IN1_CH, MOTOR_L_IN2_CH);
    motor_pwm_config_pair(MOTOR_R_CMP_IDX, MOTOR_R_IN1_CH, MOTOR_R_IN2_CH);

    /* 4. 启动两路电机的触发信号(=参考驱动channel编号, 与CMP索引一致)
     *    右电机 channel2 -> trigger_2, 左电机 channel3 -> trigger_3
     */
    wj_pwm_invtr_trigger_2_up_en(g_pwm_base);   /* 右电机: 物理CH4/CH5 */
    wj_pwm_invtr_trigger_3_up_en(g_pwm_base);   /* 左电机: 物理CH6/CH7 */

    /* 5. 编码器GPIO初始化 */
    motor_encoder_init();

    /* 6. 初始化RPM采样基准 */
    g_last_enc_left  = 0;
    g_last_enc_right = 0;
    g_last_time_left  = csi_tick_get_us();
    g_last_time_right = g_last_time_left;

    LOG_INFO("Motor init OK (PWM %dkHz, load=%u, div=%u)",
             (uint32_t)(1000U / MOTOR_PWM_PERIOD_US), g_motor_load, div);
    return 0;
}


void motor_set_speed(uint32_t motor, int32_t speed)
{
    if (motor == MOTOR_RIGHT) {
        speed = -speed;
    } 
    if (speed > MOTOR_SPEED_MAX) {
        speed = MOTOR_SPEED_MAX;
    }
    if (speed < -MOTOR_SPEED_MAX) {
        speed = -MOTOR_SPEED_MAX;
    }

    uint32_t cmp_in1, cmp_in2;

    if (speed > 0) {
        /* 正转: IN1输出PWM, IN2设0%占空比 */
        uint32_t cmp = g_motor_load - (g_motor_load * (uint32_t)speed) / MOTOR_SPEED_MAX;
        cmp_in1 = cmp;
        cmp_in2 = g_motor_load;
    } else if (speed < 0) {
        /* 反转: IN1设0%占空比, IN2输出PWM */
        uint32_t cmp = g_motor_load - (g_motor_load * (uint32_t)(-speed)) / MOTOR_SPEED_MAX;
        cmp_in1 = g_motor_load;
        cmp_in2 = cmp;
    } else {
        /* 速度为0: 两路均0%占空比(自由停车) */
        cmp_in1 = g_motor_load;
        cmp_in2 = g_motor_load;
    }

    if (motor == MOTOR_LEFT) {
        motor_write_compare(MOTOR_L_CMP_IDX, cmp_in1, cmp_in2);
    } else {
        motor_write_compare(MOTOR_R_CMP_IDX, cmp_in1, cmp_in2);
    }
}


void motor_brake(uint32_t motor)
{
    /* DRV8833刹车: 两路同时100%占空比(比较值=0) -> 输出短路制动 */
    if (motor == MOTOR_LEFT) {
        motor_write_compare(MOTOR_L_CMP_IDX, 0U, 0U);
    } else {
        motor_write_compare(MOTOR_R_CMP_IDX, 0U, 0U);
    }
}


void motor_coast(uint32_t motor)
{
    /* DRV8833自由停车: 两路同时0%占空比(比较值=load) -> 输出高阻滑行 */
    if (motor == MOTOR_LEFT) {
        motor_write_compare(MOTOR_L_CMP_IDX, g_motor_load, g_motor_load);
    } else {
        motor_write_compare(MOTOR_R_CMP_IDX, g_motor_load, g_motor_load);
    }
}


int32_t motor_get_encoder(uint32_t motor)
{
    return (motor == MOTOR_LEFT) ? g_enc_left : g_enc_right;
}


float motor_get_rpm(uint32_t motor)
{
    uint64_t now_us = csi_tick_get_us();
    int32_t  cur_count, delta;
    uint64_t delta_us;

    /* 每转脉冲数 = PPR × 2(2倍频) × 减速比 */
    const float counts_per_rev = (float)(MOTOR_ENCODER_PPR * 2U * MOTOR_GEAR_RATIO);

    if (motor == MOTOR_LEFT) {
        cur_count = g_enc_left;
        delta = cur_count - g_last_enc_left;
        delta_us = now_us - g_last_time_left;
        g_last_enc_left = cur_count;
        g_last_time_left = now_us;
    } else {
        cur_count = g_enc_right;
        delta = cur_count - g_last_enc_right;
        delta = -delta;   /* 右电机编码器方向相反, 取反使其与设定方向一致 */
        delta_us = now_us - g_last_time_right;
        g_last_enc_right = cur_count;
        g_last_time_right = now_us;
    }

    if (delta_us == 0U) {
        return 0.0f;
    }

    /* RPM = (脉冲增量 / 每转脉冲数) × (60s / 时间差s) */
    return ((float)delta / counts_per_rev) * (60000000.0f / (float)delta_us);
}


void motor_reset_encoder(uint32_t motor)
{
    if (motor == MOTOR_LEFT) {
        g_enc_left = 0;
        g_last_enc_left = 0;
        g_last_time_left = csi_tick_get_us();
    } else {
        g_enc_right = 0;
        g_last_enc_right = 0;
        g_last_time_right = csi_tick_get_us();
    }
}


void motor_uninit(void)
{
    /* 停止4路PWM输出 */
    wj_pwm_config_output_ch_dis(g_pwm_base, MOTOR_L_IN1_CH);
    wj_pwm_config_output_ch_dis(g_pwm_base, MOTOR_L_IN2_CH);
    wj_pwm_config_output_ch_dis(g_pwm_base, MOTOR_R_IN1_CH);
    wj_pwm_config_output_ch_dis(g_pwm_base, MOTOR_R_IN2_CH);

    /* 关闭编码器中断 */
    csi_gpio_irq_enable(&g_enc_gpio, ENC_PIN_MASK, false);
    csi_gpio_detach_callback(&g_enc_gpio);
}
