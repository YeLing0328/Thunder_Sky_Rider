#ifndef OLED_MENU_H
#define OLED_MENU_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OLED_MENU_NO_KEY       0xFFU
#define OLED_MENU_TEXT_MAX     21U
#define OLED_MENU_VISIBLE_ROWS 7U

typedef enum {
    OLED_MENU_KEY_NONE = 0,
    OLED_MENU_KEY_UP,
    OLED_MENU_KEY_DOWN,
    OLED_MENU_KEY_BACK,
    OLED_MENU_KEY_ENTER,
    OLED_MENU_KEY_UP_REPEAT,
    OLED_MENU_KEY_DOWN_REPEAT
} oled_menu_key_t;

typedef enum {
    OLED_MENU_ITEM_SUBMENU = 0,
    OLED_MENU_ITEM_ACTION,
    OLED_MENU_ITEM_INT,
    OLED_MENU_ITEM_FLOAT,
    OLED_MENU_ITEM_CUSTOM
} oled_menu_item_type_t;

typedef enum {
    OLED_MENU_REFRESH_NONE = 0,
    OLED_MENU_REFRESH_VALUE,
    OLED_MENU_REFRESH_FULL
} oled_menu_refresh_t;

typedef struct oled_menu_item oled_menu_item_t;

typedef void (*oled_menu_action_t)(void *user);
typedef void (*oled_menu_custom_draw_t)(void *user, uint8_t full_refresh);
typedef void (*oled_menu_param_changed_t)(void *user);

typedef struct {
    void (*clear)(void);
    void (*write_line)(uint8_t row, const char *text);
} oled_menu_display_t;

typedef struct {
    void *value;
    float min_value;
    float max_value;
    float step;
    uint8_t decimals;
    oled_menu_param_changed_t changed;
    void *changed_user;
} oled_menu_param_t;

struct oled_menu_item {
    const char *title;
    oled_menu_item_type_t type;
    const oled_menu_item_t *children;
    uint8_t child_count;

    oled_menu_action_t action;
    void *action_user;
    oled_menu_custom_draw_t custom_draw;
    void *custom_user;
    oled_menu_param_t parameter;
};

typedef struct {
    const oled_menu_display_t *display;
    const oled_menu_item_t *root;
    const oled_menu_item_t *current_menu;
    uint8_t current_count;
    uint8_t selected;
    uint8_t first_visible;
    oled_menu_refresh_t refresh;
    oled_menu_key_t pending_key;

    const oled_menu_item_t *menu_stack[8];
    uint8_t count_stack[8];
    uint8_t selected_stack[8];
    uint8_t first_stack[8];
    uint8_t depth;

    const oled_menu_item_t *custom_item;
} oled_menu_t;

void OledMenu_Init(
    oled_menu_t *menu,
    const oled_menu_display_t *display,
    const oled_menu_item_t *root,
    uint8_t root_count);

/* 按键任务只投递事件；OLED任务在OledMenu_Process()中消费。 */
void OledMenu_PostKey(oled_menu_t *menu, oled_menu_key_t key);

/* 周期调用：处理按键并按需刷新界面。 */
void OledMenu_Process(oled_menu_t *menu);

/* 外部数据变化后可请求仅刷新当前值或整页。 */
void OledMenu_RequestRefresh(oled_menu_t *menu, oled_menu_refresh_t refresh);

#ifdef __cplusplus
}
#endif

#endif

