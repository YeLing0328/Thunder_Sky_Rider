#include "contest_2022_menu.h"

#include "contest_2022_config.h"
#include "drv_oled.h"
#include "hal_gray.h"
#include "hal_key.h"
#include "mt_flag.h"
#include "contest_2022_jdy31.h"

#define C22_MENU_KEY_DEBOUNCE_TICKS  3U
#define C22_MENU_COUNTDOWN_TICKS   300U
#define C22_MENU_RENDER_TICKS       10U

#define C22_KEY_K1 0x01U
#define C22_KEY_K2 0x02U
#define C22_KEY_K3 0x04U
#define C22_KEY_K4 0x08U

static uint8_t MenuReadKeys(void)
{
    uint8_t mask = 0U;

    if (DL_GPIO_readPins(K1_PORT, K1_PIN) == 0U) mask |= C22_KEY_K1;
    if (DL_GPIO_readPins(K2_PORT, K2_PIN) == 0U) mask |= C22_KEY_K2;
    if (DL_GPIO_readPins(K3_PORT, K3_PIN) == 0U) mask |= C22_KEY_K3;
    if (DL_GPIO_readPins(K4_PORT, K4_PIN) == 0U) mask |= C22_KEY_K4;
    return mask;
}

static uint8_t MenuKeyPressEvents(Contest2022Menu *menu)
{
    uint8_t raw = MenuReadKeys();
    uint8_t events = 0U;

    if (raw != menu->key_candidate_mask)
    {
        menu->key_candidate_mask = raw;
        menu->key_debounce_ticks = 0U;
    }
    else if (menu->key_debounce_ticks < C22_MENU_KEY_DEBOUNCE_TICKS)
    {
        ++menu->key_debounce_ticks;
        if (menu->key_debounce_ticks == C22_MENU_KEY_DEBOUNCE_TICKS)
        {
            events = (uint8_t)(raw & (uint8_t)~menu->key_stable_mask);
            menu->key_stable_mask = raw;
        }
    }
    return events;
}

static void MenuLine(uint8_t row, char *text)
{
    LCD_clear_L(0U, row);
    display_6_8_string(0U, row, text);
}

static float MenuMissionSpeed(Contest2022Mission mission)
{
    float speed;
    switch (mission)
    {
        case C22_MISSION_1: speed = C22_SPEED_Q1_CMPS; break;
        case C22_MISSION_2: speed = C22_SPEED_Q2_CMPS; break;
        case C22_MISSION_3: speed = C22_SPEED_Q3_DEFAULT_CMPS; break;
        case C22_MISSION_4: speed = C22_SPEED_Q4_CMPS; break;
        default: speed = 0.0f; break;
    }
#if C22_SAFE_TEST_MODE
    if (speed > C22_SAFE_MAX_SPEED_CMPS) speed = C22_SAFE_MAX_SPEED_CMPS;
#endif
    return speed;
}

static void MenuRenderHeader(const Contest2022Menu *menu)
{
    MenuLine(0U, (menu->contest->role == C22_ROLE_LEADER)
                    ? "2022 LEADER" : "2022 FOLLOWER");
}

static void MenuRenderReady(const Contest2022Menu *menu)
{
    MenuRenderHeader(menu);
    MenuLine(1U, "MISSION:");
    display_6_8_number(54U, 1U, (float)menu->selected_mission);
    MenuLine(2U, "SPEED CM/S:");
    display_6_8_number(72U, 2U, MenuMissionSpeed(menu->selected_mission));
    MenuLine(3U, (Flag.gray_worse != 0) ? "GRAY: CHECK" : "GRAY: OK");
    if (menu->contest->role == C22_ROLE_FOLLOWER)
    {
        MenuLine(4U, menu->tof_available ? "TOF: READY" : "TOF: MISSING");
    }
    else
    {
        MenuLine(4U, "RADIO: JDY31 TX");
    }
    MenuLine(5U, "K1/K2 SELECT");
    MenuLine(6U, ((menu->contest->role == C22_ROLE_FOLLOWER) &&
                  !menu->tof_available) ? "START DISABLED" : "K4 START");
    MenuLine(7U, "K3 STOP IN RUN");
}

static void MenuRenderCountdown(const Contest2022Menu *menu)
{
    uint8_t seconds = (uint8_t)((menu->countdown_ticks + 99U) / 100U);

    MenuRenderHeader(menu);
    MenuLine(1U, "MISSION:");
    display_6_8_number(54U, 1U, (float)menu->selected_mission);
    MenuLine(2U, "READY");
    MenuLine(3U, "START IN:");
    display_6_8_number(60U, 3U, (float)seconds);
    MenuLine(4U, "MOTORS LOCKED");
    MenuLine(5U, "K3 CANCEL");
    MenuLine(6U, "");
    MenuLine(7U, "");
}

static void MenuRenderRunning(const Contest2022Menu *menu)
{
    uint32_t now = menu->contest->io.millis();

    MenuLine(0U, (menu->contest->role == C22_ROLE_LEADER)
                    ? "2022 LEADER RUN" : "2022 FOLLOW RUN");
    MenuLine(1U, "MISSION:");
    display_6_8_number(54U, 1U, (float)menu->contest->mission);
    MenuLine(2U, "LAP:");
    display_6_8_number(30U, 2U, (float)menu->contest->lap);
    display_6_8_string(48U, 2U, "/");
    display_6_8_number(60U, 2U, (float)menu->contest->target_laps);
    MenuLine(3U, (menu->contest->path == C22_PATH_INNER)
                    ? "PATH: INNER" : "PATH: OUTER");
    MenuLine(4U, "TARGET:");
    display_6_8_number(48U, 4U, menu->contest->base_speed_cmps);
    if (menu->contest->role == C22_ROLE_FOLLOWER)
    {
        MenuLine(5U, "TOF MM:");
        display_6_8_number(48U, 5U, (float)menu->contest->tof_last_mm);
        MenuLine(6U, ((uint32_t)(now - menu->contest->last_radio_ms) <=
                      C22_RADIO_TIMEOUT_MS) ? "RADIO: OK" : "RADIO: TIMEOUT");
    }
    else
    {
        MenuLine(5U, "LINE:");
        display_6_8_number(36U, 5U, gray_status);
        MenuLine(6U, "RADIO: TX");
    }
    MenuLine(7U, "K3 EMERGENCY STOP");
}

static void MenuRenderStopped(const Contest2022Menu *menu)
{
    char *fault_text = "CONTROL FAULT";

    switch (menu->contest->fault)
    {
        case C22_FAULT_LINE_LOST: fault_text = "LINE LOST"; break;
        case C22_FAULT_RADIO_TIMEOUT: fault_text = "RADIO TIMEOUT"; break;
        case C22_FAULT_TOF_INVALID: fault_text = "TOF INVALID"; break;
        case C22_FAULT_TOF_TOO_CLOSE: fault_text = "TOF TOO CLOSE"; break;
        case C22_FAULT_ENCODER: fault_text = "ENCODER FAULT"; break;
        case C22_FAULT_PROTOCOL: fault_text = "RADIO FRAME"; break;
        case C22_FAULT_RADIO_TX: fault_text = "RADIO TX FAIL"; break;
        case C22_FAULT_START_CONFIG: fault_text = "START CONFIG"; break;
        default: break;
    }

    MenuRenderHeader(menu);
    if (menu->state == C22_MENU_FINISHED)
    {
        MenuLine(1U, "FINISHED");
    }
    else if (menu->emergency_stop != 0U)
    {
        MenuLine(1U, "!!! STOPPED !!!");
        MenuLine(2U, "EMERGENCY STOP");
    }
    else
    {
        MenuLine(1U, "!!! FAULT !!!");
        MenuLine(2U, fault_text);
    }
    MenuLine(3U, "MOTORS OFF");
    MenuLine(4U, "K4 ACK");
    MenuLine(5U, "BAD FRAME:");
    display_6_8_number(66U, 5U, (float)menu->contest->radio_invalid_frames);
    MenuLine(6U, "RX DROP:");
    display_6_8_number(54U, 6U, (float)JDY31_DroppedBytes());
    MenuLine(7U, "");
}

static void MenuRender(Contest2022Menu *menu)
{
    if (menu->state == C22_MENU_READY) MenuRenderReady(menu);
    else if (menu->state == C22_MENU_COUNTDOWN) MenuRenderCountdown(menu);
    else if (menu->state == C22_MENU_RUNNING) MenuRenderRunning(menu);
    else if ((menu->state == C22_MENU_FINISHED) ||
             (menu->state == C22_MENU_FAULT)) MenuRenderStopped(menu);
    else
    {
        MenuRenderHeader(menu);
        MenuLine(1U, "RELEASE ALL KEYS");
        MenuLine(2U, "MOTORS LOCKED");
    }
    menu->dirty = 0U;
}

void Contest2022Menu_Init(Contest2022Menu *menu, Contest2022 *contest,
                          Contest2022Mission default_mission,
                          bool tof_available)
{
    menu->contest = contest;
    menu->state = C22_MENU_WAIT_RELEASE;
    menu->selected_mission = ((default_mission >= C22_MISSION_1) &&
                              (default_mission <= C22_MISSION_4))
                                 ? default_mission : C22_MISSION_1;
    menu->countdown_ticks = 0U;
    menu->render_ticks = 0U;
    menu->release_ticks = 0U;
    menu->key_stable_mask = MenuReadKeys();
    menu->key_candidate_mask = menu->key_stable_mask;
    menu->key_debounce_ticks = 0U;
    menu->dirty = 1U;
    menu->emergency_stop = 0U;
    menu->tof_available = tof_available;
    contest->io.stop_motors();
    MenuRender(menu);
}

void Contest2022Menu_Tick10ms(Contest2022Menu *menu)
{
    uint8_t events = MenuKeyPressEvents(menu);

    if (menu->state != C22_MENU_RUNNING)
    {
        menu->contest->io.stop_motors();
    }

    if (menu->state == C22_MENU_WAIT_RELEASE)
    {
        if (menu->key_stable_mask == 0U)
        {
            if (++menu->release_ticks >= C22_MENU_KEY_DEBOUNCE_TICKS)
            {
                menu->state = C22_MENU_READY;
                menu->dirty = 1U;
            }
        }
        else
        {
            menu->release_ticks = 0U;
        }
    }
    else if (menu->state == C22_MENU_READY)
    {
        if ((events & C22_KEY_K1) != 0U)
        {
            menu->selected_mission = (menu->selected_mission == C22_MISSION_4)
                                         ? C22_MISSION_1
                                         : (Contest2022Mission)(menu->selected_mission + 1);
            menu->dirty = 1U;
        }
        if ((events & C22_KEY_K2) != 0U)
        {
            menu->selected_mission = (menu->selected_mission == C22_MISSION_1)
                                         ? C22_MISSION_4
                                         : (Contest2022Mission)(menu->selected_mission - 1);
            menu->dirty = 1U;
        }
        if (((events & C22_KEY_K4) != 0U) &&
            !((menu->contest->role == C22_ROLE_FOLLOWER) && !menu->tof_available))
        {
            menu->countdown_ticks = C22_MENU_COUNTDOWN_TICKS;
            menu->state = C22_MENU_COUNTDOWN;
            menu->dirty = 1U;
        }
    }
    else if (menu->state == C22_MENU_COUNTDOWN)
    {
        if ((events & C22_KEY_K3) != 0U)
        {
            menu->state = C22_MENU_READY;
            menu->countdown_ticks = 0U;
            menu->dirty = 1U;
        }
        else if (menu->countdown_ticks > 0U)
        {
            --menu->countdown_ticks;
            if ((menu->countdown_ticks % 100U) == 0U) menu->dirty = 1U;
            if (menu->countdown_ticks == 0U)
            {
                if (Contest2022_Start(menu->contest, menu->selected_mission))
                {
                    menu->state = C22_MENU_RUNNING;
                }
                else
                {
                    menu->contest->fault = C22_FAULT_START_CONFIG;
                    menu->state = C22_MENU_FAULT;
                }
                menu->dirty = 1U;
            }
        }
    }
    else if (menu->state == C22_MENU_RUNNING)
    {
        if ((events & C22_KEY_K3) != 0U)
        {
            Contest2022_Stop(menu->contest);
            menu->contest->io.stop_motors();
            menu->emergency_stop = 1U;
            menu->state = C22_MENU_FAULT;
            menu->dirty = 1U;
        }
        else if (menu->contest->state == C22_STATE_FINISHED)
        {
            menu->state = C22_MENU_FINISHED;
            menu->dirty = 1U;
        }
        else if (menu->contest->state == C22_STATE_FAULT)
        {
            menu->state = C22_MENU_FAULT;
            menu->dirty = 1U;
        }
    }
    else if (((menu->state == C22_MENU_FINISHED) ||
              (menu->state == C22_MENU_FAULT)) &&
             ((events & C22_KEY_K4) != 0U))
    {
        menu->contest->io.stop_motors();
        menu->emergency_stop = 0U;
        Contest2022_ResetForReady(menu->contest);
        menu->state = C22_MENU_READY;
        menu->dirty = 1U;
    }

    if (++menu->render_ticks >= C22_MENU_RENDER_TICKS)
    {
        menu->render_ticks = 0U;
        if ((menu->state == C22_MENU_RUNNING) || (menu->dirty != 0U))
        {
            MenuRender(menu);
        }
    }
}

bool Contest2022Menu_IsRunning(const Contest2022Menu *menu)
{
    return menu->state == C22_MENU_RUNNING;
}
