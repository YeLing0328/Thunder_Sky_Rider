#include "steering_control.h"
#include "steering_profiles.h"

static steering_yaw_state_t yaw_state;
static steering_line_state_t line_state;
static steering_mix_state_t mix_state;

void SteeringExample_Init(void)
{
    Steering_YawReset(&yaw_state);
    Steering_LineReset(&line_state);
    Steering_MixReset(&mix_state, STEERING_MIX_MODE2.base_speed);
}

void SteeringExample_Straight(float current_yaw, float target_yaw,
                              float *left, float *right)
{
    float yaw_error = current_yaw - target_yaw;
    float correction = Steering_YawUpdate(
        &STEERING_YAW_MODE12, &yaw_state, yaw_error);

    *left = 18.0f + correction;
    *right = 18.0f - correction;
}

void SteeringExample_Mode2Arc(float gray_position,
                              unsigned char center_active,
                              unsigned short stage_ticks,
                              steering_arc_direction_t direction,
                              float *left, float *right)
{
    float steer;
    steering_output_t output;

    steer = Steering_LineUpdate(
        &STEERING_LINE_MODE2, &line_state,
        gray_position, center_active);
    steer = Steering_ApplyArcAssist(
        &STEERING_ARC_ASSIST_MODE2, steer,
        direction, stage_ticks, center_active);

    output = Steering_MixDifferential(
        &STEERING_MIX_MODE2, &mix_state, steer);
    *left = output.left_target;
    *right = output.right_target;
}
