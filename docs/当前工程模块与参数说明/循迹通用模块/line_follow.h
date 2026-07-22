#ifndef LINE_FOLLOW_H
#define LINE_FOLLOW_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LINE_FOLLOW_MAX_SENSORS 16U

typedef enum {
    LINE_FOLLOW_LINE_VISIBLE = 0,
    LINE_FOLLOW_LINE_LOST = 1
} line_follow_line_state_t;

typedef enum {
    /* 丢线时保持最后一次有效转向，适合短暂断线或连续弧线。 */
    LINE_FOLLOW_LOST_HOLD_LAST = 0,
    /* 丢线时让转向量按步长逐渐回到0，适合希望车辆逐渐直行的场景。 */
    LINE_FOLLOW_LOST_RETURN_ZERO = 1,
    /* 丢线时直接输出用户设置的搜索转向量。 */
    LINE_FOLLOW_LOST_SEARCH = 2
} line_follow_lost_mode_t;

typedef struct {
    uint8_t sensor_count;
    float weights[LINE_FOLLOW_MAX_SENSORS];

    float kp;
    float kd;
    float filter_alpha;
    float steer_limit;
    float steer_step;
    float position_deadband;
    float center_deadband;

    float base_speed;
    float min_base_speed;
    float min_wheel_speed;
    float max_wheel_speed;
    float base_speed_step;
    float wheel_target_step;

    line_follow_lost_mode_t lost_mode;
    float lost_search_steer;
    uint16_t lost_confirm_ticks;
} line_follow_config_t;

typedef struct {
    float filtered_position;
    float last_position;
    float steer;
    float base_speed;
    float left_target;
    float right_target;
    uint16_t lost_ticks;
    uint8_t initialized;
} line_follow_state_t;

typedef struct {
    float position;
    float steer;
    float base_speed;
    float left_target;
    float right_target;
    uint8_t active_count;
    uint8_t center_active;
    line_follow_line_state_t line_state;
    uint8_t lost_confirmed;
} line_follow_output_t;

/* 填入与当前工程模式2接近的8路默认参数。 */
void LineFollow_LoadDefault8(line_follow_config_t *config);

/* 清除滤波、转向、丢线计数和速度斜坡状态。 */
void LineFollow_Reset(line_follow_state_t *state);

/*
 * 根据传感器位掩码计算一次循迹输出。
 * bit0对应第1路传感器，依次向高位排列。
 * center_mask用于标记中间探头，例如8路时可传入(1U<<3)|(1U<<4)。
 */
line_follow_output_t LineFollow_Update(
    const line_follow_config_t *config,
    line_follow_state_t *state,
    uint16_t sensor_mask,
    uint16_t center_mask);

#ifdef __cplusplus
}
#endif

#endif

