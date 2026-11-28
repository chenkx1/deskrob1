#include "infrared.h"



/**
 * @brief 校验红外数据帧
 * @param data 指向接收缓冲区的指针（必须包含完整一帧）
 * @return 0: 校验成功, -1: 校验失败（帧头错误、长度异常或校验和不匹配）
 */
int check_infrared_frame(uint8_t *data)
{
    if (data[0] != 0x5A || data[1] != 0x5A)
        return -1;

    uint16_t data_len = ((uint16_t)data[3] << 8) | data[2];
    uint16_t total_len = 4 + data_len + 2;

    if (total_len > 1544 || (total_len & 0x01) || total_len < 4)
        return -1;

    uint16_t sum = 0;
    uint16_t i;
    for (i = 0; i < total_len - 2; i += 2) {
        uint16_t word = ((uint16_t)data[i + 1] << 8) | data[i]; 
        sum += word;
    }
    uint16_t checksum = ((uint16_t)data[i + 1] << 8) | data[i];

    return (sum == checksum) ? 0 : -1;
}


/**
 * @brief 查找最高温度点
 * @param frame 数据帧
 * @param max_x 输出：列坐标
 * @param max_y 输出：行坐标
 * @return 最高温度值（℃），失败返回 -273.15f
 */
float find_max_temp_point(uint8_t *frame, int *max_x, int *max_y)
{
    if (frame[0] != 0x5A || frame[1] != 0x5A) {
        return -273.15f;
    }

    float max_temp = -273.15f;
    int max_col = 0, max_row = 0;

    for (int i = 0; i < 768; i++) {
        size_t offset = 4 + i * 2;
        int16_t raw = (int16_t)(((uint16_t)frame[offset + 1] << 8) | frame[offset]);
        float temp = raw / 100.0f;

        if (temp > max_temp) {
            max_temp = temp;
            max_col = i % 32;
            max_row = i / 32;
        }
    }

    if (max_x) *max_x = max_col;
    if (max_y) *max_y = max_row;
    return max_temp;
}

/**
 * @brief 计算热源中心坐标（质心法）
 * @param frame 数据帧
 * @param delta_threshold 温差阈值（单位：℃），例如 3.0f
 * @param center_x 输出：中心列坐标 (0~31)
 * @param center_y 输出：中心行坐标 (0~23)
 * @return 0: 成功; -1: 无热源或帧无效
 */
int get_heat_center(uint8_t *frame, float delta_threshold, float *center_x, float *center_y)
{
    if (frame[0] != 0x5A || frame[1] != 0x5A) {
        return -1;
    }

    // 环境温度（有符号）
    int16_t ta_raw = (int16_t)(((uint16_t)frame[1541] << 8) | frame[1540]);
    float env_temp = ta_raw / 100.0f;
    float threshold = env_temp + delta_threshold;

    double sum_weight = 0.0, sum_x = 0.0, sum_y = 0.0;

    for (int i = 0; i < 768; i++) {
        size_t offset = 4 + i * 2;
        int16_t raw = (int16_t)(((uint16_t)frame[offset + 1] << 8) | frame[offset]);
        float temp = raw / 100.0f;

        if (temp > threshold) {
            float weight = temp - env_temp;
            int col = i % 32;
            int row = i / 32;
            sum_weight += weight;
            sum_x += (double)weight * col;
            sum_y += (double)weight * row;
        }
    }

    if (sum_weight == 0.0) {
        return -1;
    }

    *center_x = (float)(sum_x / sum_weight);
    *center_y = (float)(sum_y / sum_weight);
    return 0;
}


// ================= 头部识别与追踪（优化版） =================
//
// 识别准确率优化要点：
//  1. 时域去噪：像素须连续 HOT_FRAMES_REQ 帧为热，消除单帧随机噪声
//  2. 坏点剔除：孤立热像素(4邻域无热邻点)视为传感器坏点，直接丢弃
//  3. 温度显著性：团块峰值须高出环境温度 MIN_PROMINENCE，滤除墙面/电器等温热背景
//  4. 温度加权质心：热核心权重更高，定位比几何质心更稳
//  5. 连续性评分：多目标时优先跟随上一帧位置，避免在两个目标间来回跳
//  6. 跳变确认：大跳变须连续 CONFIRM_FRAMES 帧一致才接受，既抗干扰又能快速重新捕获

// 全局追踪器实例
static head_tracker_t tracker = { .alpha = 0.45f, .initialized = 0 };

#define IMG_W           32
#define IMG_H           24
#define IMG_PIX         768
#define MIN_AREA        8       // 团块最小面积(像素)
#define MAX_AREA        160     // 团块最大面积(像素)
#define MIN_FILL        0.30f   // 最小包围盒填充率
#define MIN_PROMINENCE  2.0f    // 团块峰值须高出环境温度的最小温差(℃)
#define HOT_FRAMES_REQ  2       // 连续热帧数要求(时域去噪)
#define JUMP_GATE       4.0f    // 帧间跳变门限(像素)
#define CONFIRM_FRAMES  2       // 跳变需连续一致的帧数
#define MAX_CLUSTERS    16

// 时域计数与跳变确认状态
static uint8_t s_hot_cnt[IMG_PIX];
static float   s_cand_x, s_cand_y;
static uint8_t s_cand_cnt = 0;

// 大数组用 static，避免占用 8KB 任务栈
static uint8_t  s_map[IMG_PIX];     // 0:非热 1:热(未访问) 2:已访问
static uint8_t  s_raw_hot[IMG_PIX]; // 当前帧原始热判定
static uint16_t s_stack[IMG_PIX];

// 辅助函数：计算两点距离（用于判断是否跳变过大）
static float distance(float x1, float y1, float x2, float y2) {
    float dx = x1 - x2;
    float dy = y1 - y2;
    return sqrtf(dx*dx + dy*dy);
}

/**
 * @brief 获取用于追踪的头部中心坐标（时域去噪 + 连通域 + 温度加权 + 平滑滤波）
 * @param frame 原始数据帧
 * @param threshold_offset 连通域二值化温差阈值（推荐 1.0 ℃，环境温度+该值）
 * @param out_x 输出：平滑后的头部中心列坐标 (0~31)
 * @param out_y 输出：平滑后的头部中心行坐标 (0~23)
 * @return 1: 成功获取追踪坐标, 0: 无任何热源
 */
int get_head_tracking_coords(uint8_t *frame, float threshold_offset, float *out_x, float *out_y)
{
    if (!frame || frame[0] != 0x5A || frame[1] != 0x5A) return 0;

    // ---- 1. 阈值换算到整数域，避免逐像素浮点除法 ----
    int16_t env_raw = (int16_t)(((uint16_t)frame[1541] << 8) | frame[1540]);
    int16_t th_raw  = env_raw + (int16_t)(threshold_offset * 100.0f);

    int has_hot = 0;
    for (int i = 0; i < IMG_PIX; i++) {
        size_t off = 4 + (size_t)i * 2;
        int16_t raw = (int16_t)(((uint16_t)frame[off + 1] << 8) | frame[off]);
        s_raw_hot[i] = (raw > th_raw) ? 1 : 0;
        // 时域去噪：连续为热才累计，否则清零
        if (s_raw_hot[i]) {
            if (s_hot_cnt[i] < HOT_FRAMES_REQ + 1) s_hot_cnt[i]++;
            has_hot = 1;
        } else {
            s_hot_cnt[i] = 0;
        }
    }

    if (!has_hot) {
        s_cand_cnt = 0;
        return 0;
    }

    // ---- 2. 二值化 + 坏点剔除，并累计全局加权质心作回退 ----
    double fb_w = 0.0, fb_x = 0.0, fb_y = 0.0;
    for (int r = 0; r < IMG_H; r++) {
        for (int c = 0; c < IMG_W; c++) {
            int i = r * IMG_W + c;
            s_map[i] = 0;
            if (!s_raw_hot[i] || s_hot_cnt[i] < HOT_FRAMES_REQ) continue;

            // 孤立热像素(4邻域无任何热邻点)视为坏点/噪声，剔除
            int nb_hot = 0;
            if (r > 0)         nb_hot += s_raw_hot[i - IMG_W];
            if (r < IMG_H - 1) nb_hot += s_raw_hot[i + IMG_W];
            if (c > 0)         nb_hot += s_raw_hot[i - 1];
            if (c < IMG_W - 1) nb_hot += s_raw_hot[i + 1];
            if (nb_hot == 0) continue;

            s_map[i] = 1;

            // 全局温度加权质心（无有效团块时的回退，优于单取最高温像素）
            size_t off = 4 + (size_t)i * 2;
            int16_t raw = (int16_t)(((uint16_t)frame[off + 1] << 8) | frame[off]);
            double w = (double)(raw - env_raw);
            fb_w += w;
            fb_x += w * c;
            fb_y += w * r;
        }
    }

    // ---- 3. 连通域分析（4邻域BFS，记录温度加权质心与峰值温度） ----
    int clusters_found = 0;
    float cx[MAX_CLUSTERS], cy[MAX_CLUSTERS], peaks[MAX_CLUSTERS];
    int   areas[MAX_CLUSTERS];
    float aspects[MAX_CLUSTERS];

    for (int i = 0; i < IMG_PIX; i++) {
        if (s_map[i] != 1) continue;

        int top = 0;
        s_stack[top++] = (uint16_t)i;
        s_map[i] = 2;

        int count = 0;
        double sum_w = 0.0, sum_x = 0.0, sum_y = 0.0;
        int16_t peak_raw = INT16_MIN;
        int min_c = 999, max_c = -1, min_r = 999, max_r = -1;

        while (top > 0) {
            int idx = s_stack[--top];
            int col = idx % IMG_W;
            int row = idx / IMG_W;

            size_t off = 4 + (size_t)idx * 2;
            int16_t raw = (int16_t)(((uint16_t)frame[off + 1] << 8) | frame[off]);
            double w = (double)(raw - env_raw);

            count++;
            sum_w += w;
            sum_x += w * col;
            sum_y += w * row;
            if (raw > peak_raw) peak_raw = raw;
            if (col < min_c) min_c = col;
            if (col > max_c) max_c = col;
            if (row < min_r) min_r = row;
            if (row > max_r) max_r = row;

            int nb[4] = {idx - IMG_W, idx + IMG_W, idx - 1, idx + 1};
            for (int n = 0; n < 4; n++) {
                int nb_idx = nb[n];
                if (nb_idx < 0 || nb_idx >= IMG_PIX) continue;
                if (n == 2 && (idx % IMG_W == 0)) continue;
                if (n == 3 && (idx % IMG_W == IMG_W - 1)) continue;
                if (s_map[nb_idx] == 1) {
                    s_map[nb_idx] = 2;
                    s_stack[top++] = (uint16_t)nb_idx;
                }
            }
        }

        // 过滤面积、峰值温度与形状
        if (count < MIN_AREA || count > MAX_AREA) continue;
        float peak_delta = (peak_raw - env_raw) / 100.0f;
        if (peak_delta < MIN_PROMINENCE) continue; // 不够热 → 温热背景(墙面/电器)

        int width = max_c - min_c + 1;
        int height = max_r - min_r + 1;
        float fill_rate = (float)count / (width * height);
        if (fill_rate < MIN_FILL) continue;

        float aspect = (width > height) ? (float)width / height : (float)height / width;

        cx[clusters_found]      = (float)(sum_x / sum_w);  // 温度加权质心
        cy[clusters_found]      = (float)(sum_y / sum_w);
        areas[clusters_found]   = count;
        aspects[clusters_found] = aspect;
        peaks[clusters_found]   = peak_delta;
        clusters_found++;
        if (clusters_found >= MAX_CLUSTERS) break;
    }

    // ---- 4. 决策评分：热显著性 + 形状 + 追踪连续性 ----
    float best_x, best_y;
    if (clusters_found > 0) {
        float best_score = 1e9f;
        int best_idx = -1;
        for (int c = 0; c < clusters_found; c++) {
            // 越热越像头部：峰值温差越大得分越低
            float heat_score = MIN_PROMINENCE / peaks[c];
            // 形状：长宽比接近1更像头
            float aspect_score = fabsf(aspects[c] - 1.0f);
            // 面积适中（权重低：距离变化导致面积波动大，不可作主要依据）
            float size_score = fabsf(areas[c] - 50.0f) / 50.0f;
            // 连续性：离上帧位置越近越优先，防止多目标间来回跳
            float track_score = 0.0f;
            if (tracker.initialized)
                track_score = distance(cx[c], cy[c], tracker.smooth_x, tracker.smooth_y) / 8.0f;

            float total = heat_score * 0.5f + aspect_score * 0.6f
                        + size_score * 0.15f + track_score;
            if (total < best_score) {
                best_score = total;
                best_idx = c;
            }
        }
        best_x = cx[best_idx];
        best_y = cy[best_idx];
    } else if (fb_w > 0.0) {
        // 无有效团块但有稳定热区：退化为全局温度加权质心
        best_x = (float)(fb_x / fb_w);
        best_y = (float)(fb_y / fb_w);
    } else {
        s_cand_cnt = 0;
        return 0;
    }

    // ---- 5. 跳变确认 + 低通滤波 ----
    if (!tracker.initialized) {
        tracker.smooth_x = best_x;
        tracker.smooth_y = best_y;
        tracker.initialized = 1;
        s_cand_cnt = 0;
    } else {
        float dist = distance(tracker.smooth_x, tracker.smooth_y, best_x, best_y);
        if (dist > JUMP_GATE) {
            // 大跳变：须连续多帧一致才接受（真实快速移动），否则保持原位
            if (s_cand_cnt > 0 && distance(best_x, best_y, s_cand_x, s_cand_y) < 3.0f) {
                s_cand_cnt++;
            } else {
                s_cand_x = best_x;
                s_cand_y = best_y;
                s_cand_cnt = 1;
            }
            if (s_cand_cnt < CONFIRM_FRAMES) {
                *out_x = tracker.smooth_x;
                *out_y = tracker.smooth_y;
                return 1;
            }
            // 确认为真实移动，直接跟上
            tracker.smooth_x = best_x;
            tracker.smooth_y = best_y;
            s_cand_cnt = 0;
        } else {
            s_cand_cnt = 0;
            // 一阶低通滤波： new_smooth = alpha * new_raw + (1 - alpha) * old_smooth
            tracker.smooth_x = tracker.alpha * best_x + (1.0f - tracker.alpha) * tracker.smooth_x;
            tracker.smooth_y = tracker.alpha * best_y + (1.0f - tracker.alpha) * tracker.smooth_y;
        }
    }

    // 输出平滑后的坐标
    *out_x = tracker.smooth_x;
    *out_y = tracker.smooth_y;

    return 1;
}