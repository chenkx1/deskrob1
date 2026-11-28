#include "infrared_task.h"
#include "infrared.h"
#include "app_msg.h"
#include "u_uart.h"
#include <drv/tick.h>
#include <string.h>

#define INFRARED_TASK_PRIORITY 4
#define INFRARED_TASK_STACK_SIZE 8192
#define UART_POLL_MS 10
#define ACTIVE_SAMPLE_MS 125
#define STANDBY_SAMPLE_MS 500
#define FRAME_TIMEOUT_MS 1000
#define HEAT_THRESHOLD_C 2.0f
#define PRESENT_FRAMES 2
#define ABSENT_FRAMES 3

k_task_handle_t infrared_task_handle;

static uint8_t rx[INFRARED_FRAME_SIZE];
/* A read can start or end anywhere inside a frame. */
static uint8_t stream[2 * INFRARED_FRAME_SIZE];
static size_t stream_len;
static infrared_snapshot_t snapshot;
static volatile bool standby_mode;
static uint8_t hits, misses;
static uint64_t last_frame_ms, last_sample_ms;
static bool sampled;

infrared_snapshot_t infrared_get_snapshot(void)
{
    csi_kernel_sched_suspend();
    infrared_snapshot_t result = snapshot;
    csi_kernel_sched_resume(0);
    if (csi_tick_get_ms() - result.sampled_ms >= FRAME_TIMEOUT_MS) {
        result.presence = INFRARED_UNKNOWN;
        result.target_valid = false;
    }
    return result;
}

void infrared_set_standby(bool standby)
{
    standby_mode = standby;
}

bool infrared_is_standby(void)
{
    return standby_mode;
}

static void publish(infrared_snapshot_t next)
{
    csi_kernel_sched_suspend();
    next.sequence = snapshot.sequence + 1;
    snapshot = next;
    csi_kernel_sched_resume(0);

    /* Keep the legacy UI message available for diagnostics. */
    app_msg_t msg = { .type = APP_MSG_INFRARED_UPDATE };
    msg.data.coordinate.head_flag = next.target_valid;
    msg.data.coordinate.x = next.x;
    msg.data.coordinate.y = next.y;
    app_msg_send(&msg);
}

static void invalidate(void)
{
    hits = misses = 0;
    infrared_reset_tracking();
    sampled = false;
    if (snapshot.presence != INFRARED_UNKNOWN || snapshot.target_valid) {
        infrared_snapshot_t unknown = { .presence = INFRARED_UNKNOWN };
        publish(unknown);
    }
}

static void process_frame(uint8_t *frame, uint64_t now)
{
    last_frame_ms = now;
    unsigned interval = standby_mode ? STANDBY_SAMPLE_MS : ACTIVE_SAMPLE_MS;
    if (sampled && now - last_sample_ms < interval) return;

    infrared_snapshot_t next = {
        .presence = snapshot.presence,
        .sampled_ms = now
    };
    int detection = get_head_tracking_coords(frame, HEAT_THRESHOLD_C, &next.x, &next.y);
    if (detection < 0) {
        invalidate();
        return;
    }
    sampled = true;
    last_sample_ms = now;
    if (detection > 0) {
        misses = 0;
        if (hits < PRESENT_FRAMES) hits++;
        if (hits == PRESENT_FRAMES) next.presence = INFRARED_PRESENT;
        next.target_valid = next.presence == INFRARED_PRESENT && detection == 1;
    } else {
        hits = 0;
        if (misses < ABSENT_FRAMES) misses++;
        if (misses == ABSENT_FRAMES) {
            next.presence = INFRARED_ABSENT;
            infrared_reset_tracking();
        }
    }
    publish(next);
}

static void process_rx(size_t count, uint64_t now)
{
    memcpy(stream + stream_len, rx, count);
    stream_len += count;

    size_t offset = 0;
    while (stream_len - offset >= 4) {
        uint8_t *frame = stream + offset;
        if (frame[0] != 0x5A || frame[1] != 0x5A ||
            frame[2] != 0x02 || frame[3] != 0x06) {
            invalidate();
            offset++;
            continue;
        }
        if (stream_len - offset < INFRARED_FRAME_SIZE) break;

        if (check_infrared_frame(frame) == 0) {
            process_frame(frame, now);
            offset += INFRARED_FRAME_SIZE;
        } else {
            invalidate();
            /* A dropped byte may place the next header inside this candidate. */
            offset++;
        }
    }
    stream_len -= offset;
    memmove(stream, stream + offset, stream_len);
}

static void infrared_task_fun(void *arg)
{
    (void)arg;
    for (;;) {
        uint64_t now = csi_tick_get_ms();
        if (now - last_frame_ms >= FRAME_TIMEOUT_MS) {
            invalidate();
            stream_len = 0;
            last_frame_ms = now;
        }
        size_t count = uart2_read_ring_buf(rx, sizeof(rx));
        if (count) process_rx(count, now);
        csi_kernel_delay_ms(UART_POLL_MS);
    }
}

void Infrared_Task_Create(void)
{
    uart2_init();
    csi_kernel_task_new(infrared_task_fun, "infrared_task_fun", NULL,
                        INFRARED_TASK_PRIORITY, 0, NULL,
                        INFRARED_TASK_STACK_SIZE, &infrared_task_handle);
}
