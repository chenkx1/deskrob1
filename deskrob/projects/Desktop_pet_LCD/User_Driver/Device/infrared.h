#ifndef INFRARED_H_
#define INFRARED_H_

#include <stdint.h>
#include <stddef.h>
#include <math.h>

#define INFRARED_FRAME_SIZE 1544


typedef struct{
	uint8_t head_flag;
	float x;
	float y;
}coordinate_t;

// 定义追踪状态结构体（用于平滑滤波）
typedef struct {
    float smooth_x;          // 平滑后的X坐标
    float smooth_y;          // 平滑后的Y坐标
    float alpha;             // 平滑系数 (0~1)，越小越平滑(响应慢)，越大响应快(抖动大)
    uint8_t initialized;     // 是否初始化
} head_tracker_t;


/* Legacy diagnostics require a complete INFRARED_FRAME_SIZE buffer. */
int check_infrared_frame(uint8_t *data);
float find_max_temp_point(uint8_t *frame, int *max_x, int *max_y);
int get_heat_center(uint8_t *frame, float delta_threshold, float *center_x, float *center_y);
/* 1: valid coordinates, 2: jump pending, 0: no region, -1: invalid temperature data. */
void infrared_reset_tracking(void);
int get_head_tracking_coords(uint8_t *frame, float threshold_offset, float *out_x, float *out_y);


#endif