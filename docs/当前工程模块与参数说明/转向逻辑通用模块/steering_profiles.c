#include "steering_profiles.h"

const steering_yaw_config_t STEERING_YAW_MODE12 = {
    0.45f, 0.25f, 2.0f, 15.0f, 6.0f, 3.0f, -1.0f
};

const steering_yaw_config_t STEERING_YAW_MODE4 = {
    1.20f, 0.25f, 2.0f, 15.0f, 6.0f, 8.0f, 1.0f
};

const steering_line_config_t STEERING_LINE_MODE2 = {
    2.4f, 0.30f, 0.22f, 0.12f, 0.35f,
    12.0f, 0.9f, 1.0f, 1.0f
};

const steering_line_config_t STEERING_LINE_MODE3 = {
    4.0f, 0.10f, 0.40f, 0.0f, 0.15f,
    26.0f, 4.0f, 1.6f, 1.0f
};

const steering_line_config_t STEERING_LINE_MODE4 = {
    3.8f, 0.18f, 0.35f, 0.15f, 0.55f,
    26.0f, 2.5f, 1.6f, 1.0f
};

const steering_arc_assist_config_t STEERING_ARC_ASSIST_MODE2 = {
    50U, 2.0f, 3.0f
};

const steering_mix_config_t STEERING_MIX_MODE2 = {
    10.0f, 6.0f, 12.0f, 5.0f, 36.0f, 0.35f, 0.50f
};

const steering_mix_config_t STEERING_MIX_MODE3 = {
    13.0f, 9.0f, 26.0f, 5.0f, 36.0f, 0.35f, 3.0f
};

const steering_mix_config_t STEERING_MIX_MODE4 = {
    15.0f, 10.0f, 26.0f, 5.0f, 36.0f, 0.35f, 2.5f
};
