#ifndef CONTEST_2022_PLATFORM_H
#define CONTEST_2022_PLATFORM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Implement these callbacks with the selected MSPM0 hardware modules. */
typedef struct
{
    uint32_t (*millis)(void);
    float (*line_error)(bool outer_path);
    bool (*line_valid)(void);
    bool (*stop_mark_event)(void);
    bool (*front_distance_mm)(uint16_t *distance_mm);
    void (*set_wheel_speed_cmps)(float left_cmps, float right_cmps);
    void (*stop_motors)(void);
    void (*alert)(void);
    bool (*radio_send)(const uint8_t *data, size_t length);
    void (*reset_run_state)(void);
    bool (*encoder_fault)(void);
} Contest2022Platform;

#endif
