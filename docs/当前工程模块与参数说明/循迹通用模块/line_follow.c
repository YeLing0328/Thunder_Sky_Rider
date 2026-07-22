#include "line_follow.h"

#include <stddef.h>

static float LineFollow_Abs(float value)
{
    return (value >= 0.0f) ? value : -value;
}

static float LineFollow_Limit(float value, float low, float high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

static float LineFollow_Ramp(float current, float target, float step)
{
    float delta;

    if (step <= 0.0f) {
        return target;
    }

    delta = LineFollow_Limit(target - current, -step, step);
    return current + delta;
}

static uint8_t LineFollow_GetPosition(
    const line_follow_config_t *config,
    uint16_t sensor_mask,
    float *position,
    uint8_t *active_count)
{
    float sum = 0.0f;
    uint8_t count = 0U;
    uint8_t i;

    for (i = 0U; i < config->sensor_count; i++) {
        if ((sensor_mask & (uint16_t)(1U << i)) != 0U) {
            sum += config->weights[i];
            count++;
        }
    }

    *active_count = count;
    if (count == 0U) {
        return 0U;
    }

    *position = sum / (float)count;
    return 1U;
}

void LineFollow_LoadDefault8(line_follow_config_t *config)
{
    static const float weights[8] = {
        -3.5f, -2.5f, -1.5f, -0.5f,
         0.5f,  1.5f,  2.5f,  3.5f
    };
    uint8_t i;

    if (config == NULL) {
        return;
    }

    config->sensor_count = 8U;
    for (i = 0U; i < LINE_FOLLOW_MAX_SENSORS; i++) {
        config->weights[i] = (i < 8U) ? weights[i] : 0.0f;
    }

    config->kp = 2.4f;
    config->kd = 0.30f;
    config->filter_alpha = 0.22f;
    config->steer_limit = 12.0f;
    config->steer_step = 0.9f;
    config->position_deadband = 0.12f;
    config->center_deadband = 0.35f;

    config->base_speed = 10.0f;
    config->min_base_speed = 6.0f;
    config->min_wheel_speed = 5.0f;
    config->max_wheel_speed = 36.0f;
    config->base_speed_step = 0.35f;
    config->wheel_target_step = 0.50f;

    config->lost_mode = LINE_FOLLOW_LOST_HOLD_LAST;
    config->lost_search_steer = 0.0f;
    config->lost_confirm_ticks = 24U;
}

void LineFollow_Reset(line_follow_state_t *state)
{
    if (state == NULL) {
        return;
    }

    state->filtered_position = 0.0f;
    state->last_position = 0.0f;
    state->steer = 0.0f;
    state->base_speed = 0.0f;
    state->left_target = 0.0f;
    state->right_target = 0.0f;
    state->lost_ticks = 0U;
    state->initialized = 0U;
}

line_follow_output_t LineFollow_Update(
    const line_follow_config_t *config,
    line_follow_state_t *state,
    uint16_t sensor_mask,
    uint16_t center_mask)
{
    line_follow_output_t output = {0};
    float position = 0.0f;
    float steer_target;
    float steer_abs;
    float slow_ratio;
    float base_target;
    float left_target;
    float right_target;
    uint8_t active_count = 0U;
    uint8_t position_valid;

    if ((config == NULL) || (state == NULL) ||
        (config->sensor_count == 0U) ||
        (config->sensor_count > LINE_FOLLOW_MAX_SENSORS)) {
        output.line_state = LINE_FOLLOW_LINE_LOST;
        output.lost_confirmed = 1U;
        return output;
    }

    position_valid = LineFollow_GetPosition(
        config, sensor_mask, &position, &active_count);
    output.active_count = active_count;
    output.center_active = ((sensor_mask & center_mask) != 0U) ? 1U : 0U;

    if (state->initialized == 0U) {
        state->base_speed = config->base_speed;
        state->left_target = config->base_speed;
        state->right_target = config->base_speed;
        state->initialized = 1U;
    }

    if (position_valid == 0U) {
        output.line_state = LINE_FOLLOW_LINE_LOST;
        if (state->lost_ticks < UINT16_MAX) {
            state->lost_ticks++;
        }

        if (config->lost_mode == LINE_FOLLOW_LOST_RETURN_ZERO) {
            state->steer = LineFollow_Ramp(
                state->steer, 0.0f, config->steer_step);
        } else if (config->lost_mode == LINE_FOLLOW_LOST_SEARCH) {
            state->steer = LineFollow_Ramp(
                state->steer,
                LineFollow_Limit(config->lost_search_steer,
                                 -config->steer_limit,
                                 config->steer_limit),
                config->steer_step);
        }
    } else {
        output.line_state = LINE_FOLLOW_LINE_VISIBLE;
        state->lost_ticks = 0U;

        if ((output.center_active != 0U) &&
            (LineFollow_Abs(position) <= config->center_deadband)) {
            position = 0.0f;
        } else if (LineFollow_Abs(position) <= config->position_deadband) {
            position = 0.0f;
        }

        state->filtered_position += config->filter_alpha *
                                    (position - state->filtered_position);
        steer_target = config->kp * state->filtered_position -
                       config->kd *
                       (state->filtered_position - state->last_position);
        state->last_position = state->filtered_position;
        steer_target = LineFollow_Limit(
            steer_target, -config->steer_limit, config->steer_limit);
        state->steer = LineFollow_Ramp(
            state->steer, steer_target, config->steer_step);
    }

    steer_abs = LineFollow_Abs(state->steer);
    slow_ratio = (config->steer_limit > 0.0f) ?
                 (steer_abs / config->steer_limit) : 0.0f;
    slow_ratio = LineFollow_Limit(slow_ratio, 0.0f, 1.0f);
    base_target = config->base_speed -
                  (config->base_speed - config->min_base_speed) * slow_ratio;
    state->base_speed = LineFollow_Ramp(
        state->base_speed, base_target, config->base_speed_step);

    left_target = LineFollow_Limit(
        state->base_speed + state->steer,
        config->min_wheel_speed,
        config->max_wheel_speed);
    right_target = LineFollow_Limit(
        state->base_speed - state->steer,
        config->min_wheel_speed,
        config->max_wheel_speed);

    state->left_target = LineFollow_Ramp(
        state->left_target, left_target, config->wheel_target_step);
    state->right_target = LineFollow_Ramp(
        state->right_target, right_target, config->wheel_target_step);

    output.position = (position_valid != 0U) ? position : state->last_position;
    output.steer = state->steer;
    output.base_speed = state->base_speed;
    output.left_target = state->left_target;
    output.right_target = state->right_target;
    output.lost_confirmed =
        ((config->lost_confirm_ticks == 0U) ||
         (state->lost_ticks >= config->lost_confirm_ticks)) ? 1U : 0U;

    return output;
}

