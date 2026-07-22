#include "steering_control.h"

#include <stddef.h>

static float Steering_Abs(float value)
{
    return (value >= 0.0f) ? value : -value;
}

static float Steering_Limit(float value, float low, float high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

static float Steering_Ramp(float current, float target, float step)
{
    float delta;

    if (step <= 0.0f) {
        return target;
    }
    delta = Steering_Limit(target - current, -step, step);
    return current + delta;
}

void Steering_YawReset(steering_yaw_state_t *state)
{
    if (state == NULL) {
        return;
    }
    state->filtered_error = 0.0f;
    state->last_valid_error = 0.0f;
    state->valid = 0U;
}

float Steering_YawUpdate(
    const steering_yaw_config_t *config,
    steering_yaw_state_t *state,
    float yaw_error_deg)
{
    float jump;
    float correction;

    if ((config == NULL) || (state == NULL)) {
        return 0.0f;
    }

    if (Steering_Abs(yaw_error_deg) > config->valid_error_max_deg) {
        yaw_error_deg = state->filtered_error;
    } else if (state->valid != 0U) {
        jump = yaw_error_deg - state->last_valid_error;
        if (Steering_Abs(jump) > config->jump_max_deg) {
            yaw_error_deg = state->filtered_error;
        } else {
            state->last_valid_error = yaw_error_deg;
            state->filtered_error += config->filter_alpha *
                                     (yaw_error_deg - state->filtered_error);
        }
    } else {
        state->valid = 1U;
        state->last_valid_error = yaw_error_deg;
        state->filtered_error = yaw_error_deg;
    }

    if (Steering_Abs(state->filtered_error) <= config->deadband_deg) {
        return 0.0f;
    }

    correction = config->correction_sign * config->kp *
                 state->filtered_error;
    return Steering_Limit(
        correction, -config->correction_limit, config->correction_limit);
}

void Steering_LineReset(steering_line_state_t *state)
{
    if (state == NULL) {
        return;
    }
    state->filtered_position = 0.0f;
    state->last_position = 0.0f;
    state->steer = 0.0f;
    state->initialized = 0U;
}

float Steering_LineUpdate(
    const steering_line_config_t *config,
    steering_line_state_t *state,
    float position,
    uint8_t center_active)
{
    float target;
    float delta;

    if ((config == NULL) || (state == NULL)) {
        return 0.0f;
    }

    if (((center_active != 0U) &&
         (Steering_Abs(position) <= config->center_deadband)) ||
        (Steering_Abs(position) <= config->position_deadband)) {
        position = 0.0f;
    }

    if (state->initialized == 0U) {
        state->filtered_position = position;
        state->last_position = position;
        state->steer = 0.0f;
        state->initialized = 1U;
    } else {
        state->filtered_position += config->filter_alpha *
                                    (position - state->filtered_position);
    }

    target = config->kp * state->filtered_position -
             config->kd *
             (state->filtered_position - state->last_position);
    state->last_position = state->filtered_position;
    target = Steering_Limit(target, -config->steer_limit,
                            config->steer_limit);

    if (target > 0.0f) {
        target *= config->right_gain;
    } else if (target < 0.0f) {
        target *= config->left_gain;
    }
    target = Steering_Limit(target, -config->steer_limit,
                            config->steer_limit);

    delta = Steering_Limit(target - state->steer,
                           -config->steer_step, config->steer_step);
    state->steer += delta;
    return state->steer;
}

float Steering_ApplyArcAssist(
    const steering_arc_assist_config_t *config,
    float steer,
    steering_arc_direction_t direction,
    uint16_t stage_ticks,
    uint8_t center_active)
{
    float entry_steer;

    if ((config == NULL) || (direction == STEERING_ARC_NONE)) {
        return steer;
    }

    if ((config->entry_ticks != 0U) &&
        (stage_ticks <= config->entry_ticks)) {
        entry_steer = config->entry_min_steer *
            (float)(config->entry_ticks + 1U - stage_ticks) /
            (float)config->entry_ticks;
        if ((direction == STEERING_ARC_RIGHT) && (steer < entry_steer)) {
            steer = entry_steer;
        } else if ((direction == STEERING_ARC_LEFT) &&
                   (steer > -entry_steer)) {
            steer = -entry_steer;
        }
    } else if (center_active != 0U) {
        if ((direction == STEERING_ARC_RIGHT) && (steer >= 0.0f)) {
            steer += config->center_feedforward;
        } else if ((direction == STEERING_ARC_LEFT) && (steer <= 0.0f)) {
            steer -= config->center_feedforward;
        }
    }
    return steer;
}

void Steering_MixReset(steering_mix_state_t *state, float initial_speed)
{
    if (state == NULL) {
        return;
    }
    state->base_speed = initial_speed;
    state->left_target = initial_speed;
    state->right_target = initial_speed;
    state->initialized = 1U;
}

steering_output_t Steering_MixDifferential(
    const steering_mix_config_t *config,
    steering_mix_state_t *state,
    float steer)
{
    steering_output_t output = {0};
    float ratio;
    float base_target;
    float left;
    float right;

    if ((config == NULL) || (state == NULL)) {
        return output;
    }
    if (state->initialized == 0U) {
        Steering_MixReset(state, config->base_speed);
    }

    ratio = (config->steer_reference > 0.0f) ?
            (Steering_Abs(steer) / config->steer_reference) : 0.0f;
    ratio = Steering_Limit(ratio, 0.0f, 1.0f);
    base_target = config->base_speed -
                  (config->base_speed - config->min_base_speed) * ratio;
    state->base_speed = Steering_Ramp(
        state->base_speed, base_target, config->base_speed_step);

    left = Steering_Limit(state->base_speed + steer,
                          config->min_wheel_speed,
                          config->max_wheel_speed);
    right = Steering_Limit(state->base_speed - steer,
                           config->min_wheel_speed,
                           config->max_wheel_speed);
    state->left_target = Steering_Ramp(
        state->left_target, left, config->wheel_target_step);
    state->right_target = Steering_Ramp(
        state->right_target, right, config->wheel_target_step);

    output.steer = steer;
    output.base_speed = state->base_speed;
    output.left_target = state->left_target;
    output.right_target = state->right_target;
    return output;
}
