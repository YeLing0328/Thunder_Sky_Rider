#include "oled_menu.h"

#include <stddef.h>

/* 以下OLED函数由具体工程提供。 */
extern void OLED_CLS(void);
extern void display_6_8_string(unsigned char x, unsigned char y, const char *text);

static float speed_kp = 0.30f;
static float speed_ki = 0.06f;
static int32_t task_number = 0;
static oled_menu_t app_menu;

static void Display_Clear(void)
{
    OLED_CLS();
}

static void Display_WriteLine(uint8_t row, const char *text)
{
    display_6_8_string(0U, row, text);
}

static void StartTask(void *user)
{
    task_number = (int32_t)(uintptr_t)user;
    /* 在这里调用具体任务启动函数。 */
}

static const oled_menu_item_t motor_parameters[] = {
    {
        "Speed Kp", OLED_MENU_ITEM_FLOAT, NULL, 0U,
        NULL, NULL, NULL, NULL,
        {&speed_kp, 0.0f, 5.0f, 0.01f, 2U, NULL, NULL}
    },
    {
        "Speed Ki", OLED_MENU_ITEM_FLOAT, NULL, 0U,
        NULL, NULL, NULL, NULL,
        {&speed_ki, 0.0f, 2.0f, 0.01f, 2U, NULL, NULL}
    }
};

static const oled_menu_item_t task_menu[] = {
    {"Task 1", OLED_MENU_ITEM_ACTION, NULL, 0U,
     StartTask, (void *)(uintptr_t)1U, NULL, NULL, {0}},
    {"Task 2", OLED_MENU_ITEM_ACTION, NULL, 0U,
     StartTask, (void *)(uintptr_t)2U, NULL, NULL, {0}},
    {"Task 3", OLED_MENU_ITEM_ACTION, NULL, 0U,
     StartTask, (void *)(uintptr_t)3U, NULL, NULL, {0}},
    {"Task 4", OLED_MENU_ITEM_ACTION, NULL, 0U,
     StartTask, (void *)(uintptr_t)4U, NULL, NULL, {0}}
};

static const oled_menu_item_t root_menu[] = {
    {"Tasks", OLED_MENU_ITEM_SUBMENU,
     task_menu, 4U, NULL, NULL, NULL, NULL, {0}},
    {"Motor Params", OLED_MENU_ITEM_SUBMENU,
     motor_parameters, 2U, NULL, NULL, NULL, NULL, {0}}
};

static const oled_menu_display_t display_port = {
    Display_Clear,
    Display_WriteLine
};

void AppMenu_Init(void)
{
    OledMenu_Init(&app_menu, &display_port, root_menu, 2U);
}

void AppMenu_KeyCallback(unsigned char original_key)
{
    /* 对照当前工程：K1=上、K2=下、K3=返回、K4=进入/确认。 */
    switch (original_key) {
        case 1U: OledMenu_PostKey(&app_menu, OLED_MENU_KEY_UP); break;
        case 2U: OledMenu_PostKey(&app_menu, OLED_MENU_KEY_DOWN); break;
        case 3U: OledMenu_PostKey(&app_menu, OLED_MENU_KEY_BACK); break;
        case 4U: OledMenu_PostKey(&app_menu, OLED_MENU_KEY_ENTER); break;
        default: break;
    }
}

void AppMenu_Process(void)
{
    OledMenu_Process(&app_menu);
}
