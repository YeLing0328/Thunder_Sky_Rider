#include "line_follow.h"

/*
 * 本文件只展示接入方式，不会自动加入当前Keil工程。
 * gray_mask应由实际灰度驱动更新：bit0=最左，bit7=最右。
 */

static line_follow_config_t g_line_config;
static line_follow_state_t g_line_state;

void App_LineFollowInit(void)
{
    LineFollow_LoadDefault8(&g_line_config);
    LineFollow_Reset(&g_line_state);

    /* 可按车型修改。 */
    g_line_config.kp = 2.4f;
    g_line_config.kd = 0.30f;
    g_line_config.lost_mode = LINE_FOLLOW_LOST_HOLD_LAST;
}

void App_LineFollow5ms(uint16_t gray_mask)
{
    const uint16_t center_mask =
        (uint16_t)((1U << 3) | (1U << 4));
    line_follow_output_t result;

    result = LineFollow_Update(
        &g_line_config,
        &g_line_state,
        gray_mask,
        center_mask);

    /* 接入当前工程时可对应：
     * v_target_l = result.left_target;
     * v_target_r = result.right_target;
     */

    if (result.lost_confirmed != 0U) {
        /* 在这里通知上层状态机：持续丢线，可能到达弧线出口。 */
    }
}

