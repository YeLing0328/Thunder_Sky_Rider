#ifndef CONTEST_2022_MENU_H
#define CONTEST_2022_MENU_H

#include "contest_2022.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    C22_MENU_WAIT_RELEASE = 0,
    C22_MENU_READY,
    C22_MENU_COUNTDOWN,
    C22_MENU_RUNNING,
    C22_MENU_FINISHED,
    C22_MENU_FAULT
} Contest2022MenuState;

typedef struct
{
    Contest2022 *contest;
    Contest2022MenuState state;
    Contest2022Mission selected_mission;
    uint16_t countdown_ticks;
    uint16_t render_ticks;
    uint8_t release_ticks;
    uint8_t key_stable_mask;
    uint8_t key_candidate_mask;
    uint8_t key_debounce_ticks;
    uint8_t dirty;
    uint8_t emergency_stop;
    bool tof_available;
} Contest2022Menu;

void Contest2022Menu_Init(Contest2022Menu *menu, Contest2022 *contest,
                          Contest2022Mission default_mission,
                          bool tof_available);
void Contest2022Menu_Tick10ms(Contest2022Menu *menu);
bool Contest2022Menu_IsRunning(const Contest2022Menu *menu);

#endif
