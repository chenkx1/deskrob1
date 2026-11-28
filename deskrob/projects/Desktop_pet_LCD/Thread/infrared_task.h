#ifndef INFRARED_TASK_H_
#define INFRARED_TASK_H_

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    INFRARED_UNKNOWN = 0,
    INFRARED_PRESENT,
    INFRARED_ABSENT
} infrared_presence_t;

typedef struct {
    infrared_presence_t presence;
    bool target_valid;
    float x;
    float y;
    uint64_t sampled_ms;
    uint32_t sequence;
} infrared_snapshot_t;

void Infrared_Task_Create(void);

/* Task-context APIs. The snapshot is copied atomically; use x/y only
 * when target_valid is true. A stale snapshot is returned as UNKNOWN. */
infrared_snapshot_t infrared_get_snapshot(void);
void infrared_set_standby(bool standby);
bool infrared_is_standby(void);

#endif
