#ifndef STEERING_CONTROL_H
#define STEERING_CONTROL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    STEERING_ARC_LEFT = -1,
    STEERING_ARC_NONE = 0,
    STEERING_ARC_RIGHT = 1
} steering_arc_direction_t;

typedef struct {
    float kp;
    float filter_alpha;
    float deadband_deg;
    float valid_error_max_deg;
    float jump_max_deg;
    float correction_limit;
    float correction_sign;
} steering_yaw_config_t;

typedef struct {
    float filtered_error;
    float last_valid_error;
    uint8_t valid;
} steering_yaw_state_t;

typedef struct {
    float kp;
    float kd;
    float filter_alpha;
    float position_deadband;
    float center_deadband;
    float steer_limit;
    float steer_step;
    float left_gain;
    float right_gain;
} steering_line_config_t;

typedef struct {
    float filtered_position;
    float last_position;
    float steer;
    uint8_t initialized;
} steering_line_state_t;

typedef struct {
    uint16_t entry_ticks;
    float entry_min_steer;
    float center_feedforward;
} steering_arc_assist_config_t;

typedef struct {
    float base_speed;
    float min_base_speed;
    float steer_reference;
    float min_wheel_speed;
    float max_wheel_speed;
    float base_speed_step;
    float wheel_target_step;
} steering_mix_config_t;

typedef struct {
    float base_speed;
    float left_target;
    float right_target;
    uint8_t initialized;
} steering_mix_state_t;

typedef struct {
    float steer;
    float base_speed;
    float left_target;
    float right_target;
} steering_output_t;

void Steering_YawReset(steering_yaw_state_t *state);

/* 当前航向相对目标航向的误差应由外部处理到-180～180度。 */
float Steering_YawUpdate(
    const steering_yaw_config_t *config,
    steering_yaw_state_t *state,
    float yaw_error_deg);

void Steering_LineReset(steering_line_state_t *state);

/* position：负数表示线在左，正数表示线在右。 */
float Steering_LineUpdate(
    const steering_line_config_t *config,
    steering_line_state_t *state,
    float position,
    uint8_t center_active);

/* 加入已知左/右弧线的入弧约束和居中前馈。 */
float Steering_ApplyArcAssist(
    const steering_arc_assist_config_t *config,
    float steer,
    steering_arc_direction_t direction,
    uint16_t stage_ticks,
    uint8_t center_active);

void Steering_MixReset(steering_mix_state_t *state, float initial_speed);

/* steer>0：左轮快、右轮慢，车辆向右转。 */
steering_output_t Steering_MixDifferential(
    const steering_mix_config_t *config,
    steering_mix_state_t *state,
    float steer);

#ifdef __cplusplus
}
#endif

#endif
