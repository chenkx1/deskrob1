/*
 * CST816T 电容触摸驱动 (参考 240x240_lvgl 项目)
 *
 * IO 引脚:
 *   RST  PB1     GPIO output
 *   INT  PB2     GPIO input  (下降沿中断)
 *   SDA  PA9     IIC0 SDA
 *   SCL  PA8     IIC0 SCL
 */

#include <stdint.h>
#include <stdbool.h>
#include <soc.h>
#include <drv/iic.h>
#include <drv/gpio.h>
#include <drv/tick.h>
#include <drv/pin.h>
#include <stdio.h>

// 调试开关
#define TP_DEBUG        0


#define TP_RST_PIN          PIN1
#define TP_INT_PIN          PIN2
#define TP_GPIO_IDX         1
#define TP_RST_MSK          TP_RST_PIN
#define TP_INT_MSK          TP_INT_PIN

#define TP_IIC_IDX          0
#define TP_IIC_SDA          PIN9
#define TP_IIC_SCL          PIN8
#define TP_IIC_SDA_FUNC     PA9_IIC0_SDA
#define TP_IIC_SCL_FUNC     PA8_IIC0_SCL

// CST816T I2C 地址 (7-bit)
#define CST816T_ADDR        0x15

// CST816T 寄存器
#define CST816T_REG_GESTURE         0x01
#define CST816T_REG_TOUCH_NUM       0x02
#define CST816T_REG_TOUCH1_XH       0x03
#define CST816T_REG_TOUCH1_XL       0x04
#define CST816T_REG_TOUCH1_YH       0x05
#define CST816T_REG_TOUCH1_YL       0x06
#define CST816T_REG_CHIP_ID         0xA7
#define CST816T_REG_DIS_AUTO_SLEEP  0xFE
#define CST816T_REG_IRQ_CTL         0xFA

#define CST816T_CHIP_ID_VALUE       0xB5

#define IIC_TIMEOUT         20
#define SWIPE_THRESHOLD     30
#define TOUCH_DEBOUNCE_MS   30      // 触摸消抖时间 (ms)

// ==================== 手势类型枚举 ====================
typedef enum {
    GESTURE_NONE        = 0,
    GESTURE_DOWN,
    GESTURE_UP,
    GESTURE_MOVE_LEFT,
    GESTURE_MOVE_RIGHT,
    GESTURE_MOVE_UP,
    GESTURE_MOVE_DOWN
} gesture_t;

// ==================== 全局状态 ====================
static csi_iic_t          tp_iic;
static csi_gpio_t         tp_gpio;
static volatile bool      tp_irq_flag = false;

static bool     finger_down = false;
static uint16_t start_x = 0, start_y = 0;
static bool     swipe_fired = false;
static uint32_t touch_debounce_tick = 0;     // 消抖时间戳

// ==================== I2C 读写接口 ====================

static int tp_iic_read(uint8_t reg, uint8_t *data, uint8_t len)
{
    int32_t num = csi_iic_mem_receive(&tp_iic, CST816T_ADDR,
                                      reg, IIC_MEM_ADDR_SIZE_8BIT,
                                      data, len, IIC_TIMEOUT);
    return (num == (int32_t)len) ? 0 : -1;
}

static int tp_iic_write(uint8_t reg, uint8_t val)
{
    uint8_t buf[2] = { reg, val };
    int32_t num = csi_iic_master_send(&tp_iic, CST816T_ADDR, buf, 2, IIC_TIMEOUT);
    return (num == 2) ? 0 : -1;
}

// ==================== 中断服务函数 ====================

static void gpio_interrupt_handler(csi_gpio_t *gpio, uint32_t pin_mask, void *arg)
{
    (void)gpio; (void)pin_mask; (void)arg;
    tp_irq_flag = true;
}

// ==================== 触摸复位 ====================

static void tp_chip_reset(void)
{
    csi_gpio_write(&tp_gpio, TP_RST_MSK, 0);
    uint32_t t = csi_tick_get_ms(); while ((csi_tick_get_ms() - t) < 10);
    csi_gpio_write(&tp_gpio, TP_RST_MSK, 1);
    t = csi_tick_get_ms(); while ((csi_tick_get_ms() - t) < 150);
}

// ==================== 手势识别 ====================

gesture_t tp_get_gesture(uint16_t *x, uint16_t *y)
{
    tp_irq_flag = false;

    // 消抖：忽略消抖窗口内的快速连续触发
    if ((csi_tick_get_ms() - touch_debounce_tick) < TOUCH_DEBOUNCE_MS) {
        return GESTURE_NONE;
    }
    touch_debounce_tick = csi_tick_get_ms();

    // 读取触摸点数
    uint8_t touch_num = 0;
    if (tp_iic_read(CST816T_REG_TOUCH_NUM, &touch_num, 1) != 0) {
        return GESTURE_NONE;
    }

    uint8_t points = touch_num & 0x0F;

    /* 手指抬起：必须在状态机处理之前捕捉，否则 finger_down 永远无法复位 */
    if (points == 0) {
        if (finger_down) {
            finger_down = false;
            swipe_fired = false;
            *x = start_x;
            *y = start_y;
            return GESTURE_UP;
        }
        return GESTURE_NONE;
    }

    if (points > 5) {
        return GESTURE_NONE;
    }

    // 读取第一个触摸点坐标
    uint8_t xh = 0, xl = 0, yh = 0, yl = 0;
    tp_iic_read(CST816T_REG_TOUCH1_XH, &xh, 1);
    tp_iic_read(CST816T_REG_TOUCH1_XL, &xl, 1);
    tp_iic_read(CST816T_REG_TOUCH1_YH, &yh, 1);
    tp_iic_read(CST816T_REG_TOUCH1_YL, &yl, 1);

    uint16_t cx = (uint16_t)(((xh & 0x0F) << 8) | xl);
    uint16_t cy = (uint16_t)(((yh & 0x0F) << 8) | yl);

    // 坐标防溢出 (GC9A01 分辨率 240x240)
    if (cx >= 240) cx = 239;
    if (cy >= 240) cy = 239;

    *x = cx;
    *y = cy;

    bool currently_pressed = (points > 0);

    // 1. 手指首次按下
    if (currently_pressed && !finger_down) {
        finger_down = true;
        start_x = cx;
        start_y = cy;
        swipe_fired = false;
#if TP_DEBUG
        printf("[TP] DOWN @(%d,%d)\r\n", cx, cy);
#endif
        return GESTURE_DOWN;
    }

    // 2. 手指按住持续滑动
    if (currently_pressed && finger_down) {
        int16_t dx = (int16_t)cx - (int16_t)start_x;
        int16_t dy = (int16_t)cy - (int16_t)start_y;
        int16_t adx = (dx >= 0) ? dx : -dx;
        int16_t ady = (dy >= 0) ? dy : -dy;

        if (!swipe_fired && (adx > SWIPE_THRESHOLD || ady > SWIPE_THRESHOLD)) {
            swipe_fired = true;
            if (adx >= ady)
                return (dx > 0) ? GESTURE_MOVE_RIGHT : GESTURE_MOVE_LEFT;
            else
                return (dy > 0) ? GESTURE_MOVE_DOWN : GESTURE_MOVE_UP;
        }
        return GESTURE_DOWN;
    }

    // 3. 手指抬起
    if (!currently_pressed && finger_down) {
        finger_down = false;
        int16_t dx = (int16_t)cx - (int16_t)start_x;
        int16_t dy = (int16_t)cy - (int16_t)start_y;
        int16_t adx = (dx >= 0) ? dx : -dx;
        int16_t ady = (dy >= 0) ? dy : -dy;

        if (swipe_fired) {
            swipe_fired = false;
            return GESTURE_NONE;
        }

        if (adx > SWIPE_THRESHOLD || ady > SWIPE_THRESHOLD) {
            if (adx >= ady)
                return (dx > 0) ? GESTURE_MOVE_RIGHT : GESTURE_MOVE_LEFT;
            else
                return (dy > 0) ? GESTURE_MOVE_DOWN : GESTURE_MOVE_UP;
        }

        // 短按点击
        *x = start_x;
        *y = start_y;
#if TP_DEBUG
        printf("[TP] TAP @(%d,%d)\r\n", start_x, start_y);
#endif
        return GESTURE_UP;
    }

    return GESTURE_NONE;
}

// ==================== 触摸硬件初始化 ====================

/*
 * 初始化为 CST816T 驱动
 * 注：函数名保持 icnt8952bn_init 以兼容 FlyThings 框架 (SDL_event.c)
 */
void cst816t_init(void)
{
    // RST GPIO: PB1
    csi_pin_set_mux(PORTB, PIN1, PIN_FUNC_GPIO);
    csi_gpio_init(&tp_gpio, TP_GPIO_IDX);
    csi_gpio_dir(&tp_gpio, TP_RST_MSK, GPIO_DIRECTION_OUTPUT);

    // INT GPIO: PB2 (输入 + 下降沿中断)
    csi_pin_set_mux(PORTB, PIN2, PIN_FUNC_GPIO);
    csi_gpio_mode(&tp_gpio, TP_INT_MSK, GPIO_MODE_PULLUP);
    csi_gpio_attach_callback(&tp_gpio, gpio_interrupt_handler, NULL);
    csi_gpio_dir(&tp_gpio, TP_INT_MSK, GPIO_DIRECTION_INPUT);
    csi_gpio_irq_mode(&tp_gpio, TP_INT_MSK, GPIO_IRQ_MODE_FALLING_EDGE);
    csi_gpio_irq_enable(&tp_gpio, TP_INT_MSK, true);

    // 硬件复位
    tp_chip_reset();

    // I2C 初始化: PA9_SDA, PA8_SCL
    csi_pin_set_mux(PORTA, TP_IIC_SDA, TP_IIC_SDA_FUNC);
    csi_pin_set_mux(PORTA, TP_IIC_SCL, TP_IIC_SCL_FUNC);
    csi_pin_mode(PORTA, TP_IIC_SDA, GPIO_MODE_PULLUP);
    csi_pin_mode(PORTA, TP_IIC_SCL, GPIO_MODE_PULLUP);

    csi_iic_init(&tp_iic, TP_IIC_IDX);
    csi_iic_mode(&tp_iic, IIC_MODE_MASTER);
    csi_iic_addr_mode(&tp_iic, IIC_ADDRESS_7BIT);
    csi_iic_speed(&tp_iic, IIC_BUS_SPEED_FAST);

    // 探测芯片 ID
    {
        uint8_t id = 0;
        int ret = tp_iic_read(CST816T_REG_CHIP_ID, &id, 1);
        printf("[TP] CST816T chip ID read=%s id=0x%02X\r\n",
               ret == 0 ? "OK" : "FAIL", (unsigned int)id);
    }

    // 关闭自动休眠
    if (tp_iic_write(CST816T_REG_DIS_AUTO_SLEEP, 0x01) != 0) {
        printf("[TP] WARNING: disable auto-sleep write FAILED\r\n");
    }

    // 配置中断模式 (使能触摸 + 手势 + 滑动事件)
    if (tp_iic_write(CST816T_REG_IRQ_CTL, 0x70) != 0) {
        printf("[TP] WARNING: IRQ config write FAILED\r\n");
    }

    printf("[TP] CST816T init done\r\n");
}
