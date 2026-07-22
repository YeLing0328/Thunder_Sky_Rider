#include "oled_menu.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

static float OledMenu_LimitFloat(float value, float low, float high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

static void OledMenu_WriteLine(
    const oled_menu_t *menu, uint8_t row, const char *source)
{
    char line[OLED_MENU_TEXT_MAX + 1U];
    size_t length;

    if ((menu == NULL) || (menu->display == NULL) ||
        (menu->display->write_line == NULL)) {
        return;
    }

    memset(line, ' ', OLED_MENU_TEXT_MAX);
    line[OLED_MENU_TEXT_MAX] = '\0';
    if (source != NULL) {
        length = strlen(source);
        if (length > OLED_MENU_TEXT_MAX) {
            length = OLED_MENU_TEXT_MAX;
        }
        memcpy(line, source, length);
    }
    menu->display->write_line(row, line);
}

static void OledMenu_FormatValue(
    const oled_menu_item_t *item, char *text, size_t text_size)
{
    if ((item == NULL) || (text == NULL) || (text_size == 0U)) {
        return;
    }

    if ((item->type == OLED_MENU_ITEM_INT) &&
        (item->parameter.value != NULL)) {
        (void)snprintf(text, text_size, "%ld",
                       (long)(*(int32_t *)item->parameter.value));
    } else if ((item->type == OLED_MENU_ITEM_FLOAT) &&
               (item->parameter.value != NULL)) {
        (void)snprintf(text, text_size, "%.*f",
                       item->parameter.decimals,
                       (double)(*(float *)item->parameter.value));
    } else {
        text[0] = '\0';
    }
}

static void OledMenu_DrawList(oled_menu_t *menu)
{
    char line[OLED_MENU_TEXT_MAX + 1U];
    char value[12];
    uint8_t row;
    uint8_t index;

    if ((menu == NULL) || (menu->current_menu == NULL)) {
        return;
    }

    if ((menu->display != NULL) && (menu->display->clear != NULL)) {
        menu->display->clear();
    }

    OledMenu_WriteLine(menu, 0U, "OLED MENU");
    for (row = 0U; row < OLED_MENU_VISIBLE_ROWS; row++) {
        index = (uint8_t)(menu->first_visible + row);
        if (index >= menu->current_count) {
            OledMenu_WriteLine(menu, (uint8_t)(row + 1U), "");
            continue;
        }

        value[0] = '\0';
        OledMenu_FormatValue(&menu->current_menu[index], value, sizeof(value));
        (void)snprintf(
            line, sizeof(line), "%c%-13.13s %6.6s",
            (index == menu->selected) ? '>' : ' ',
            menu->current_menu[index].title,
            value);
        OledMenu_WriteLine(menu, (uint8_t)(row + 1U), line);
    }
}

static void OledMenu_MoveSelection(oled_menu_t *menu, int8_t direction)
{
    if ((menu == NULL) || (menu->current_count == 0U)) {
        return;
    }

    if (direction < 0) {
        menu->selected = (menu->selected == 0U) ?
                         (uint8_t)(menu->current_count - 1U) :
                         (uint8_t)(menu->selected - 1U);
    } else {
        menu->selected = (uint8_t)((menu->selected + 1U) % menu->current_count);
    }

    if (menu->selected < menu->first_visible) {
        menu->first_visible = menu->selected;
    } else if (menu->selected >=
               (uint8_t)(menu->first_visible + OLED_MENU_VISIBLE_ROWS)) {
        menu->first_visible =
            (uint8_t)(menu->selected - OLED_MENU_VISIBLE_ROWS + 1U);
    }
    menu->refresh = OLED_MENU_REFRESH_FULL;
}

static void OledMenu_AdjustParameter(
    oled_menu_t *menu, const oled_menu_item_t *item, int8_t direction)
{
    float value;

    if ((menu == NULL) || (item == NULL) ||
        (item->parameter.value == NULL)) {
        return;
    }

    if (item->type == OLED_MENU_ITEM_INT) {
        int32_t *target = (int32_t *)item->parameter.value;
        value = (float)(*target) + item->parameter.step * (float)direction;
        value = OledMenu_LimitFloat(
            value, item->parameter.min_value, item->parameter.max_value);
        *target = (int32_t)value;
    } else if (item->type == OLED_MENU_ITEM_FLOAT) {
        float *target = (float *)item->parameter.value;
        value = *target + item->parameter.step * (float)direction;
        *target = OledMenu_LimitFloat(
            value, item->parameter.min_value, item->parameter.max_value);
    } else {
        return;
    }

    if (item->parameter.changed != NULL) {
        item->parameter.changed(item->parameter.changed_user);
    }
    menu->refresh = OLED_MENU_REFRESH_FULL;
}

static void OledMenu_Enter(oled_menu_t *menu)
{
    const oled_menu_item_t *item;

    if ((menu == NULL) || (menu->selected >= menu->current_count)) {
        return;
    }
    item = &menu->current_menu[menu->selected];

    if ((item->type == OLED_MENU_ITEM_SUBMENU) &&
        (item->children != NULL) && (item->child_count != 0U) &&
        (menu->depth < 8U)) {
        menu->menu_stack[menu->depth] = menu->current_menu;
        menu->count_stack[menu->depth] = menu->current_count;
        menu->selected_stack[menu->depth] = menu->selected;
        menu->first_stack[menu->depth] = menu->first_visible;
        menu->depth++;

        menu->current_menu = item->children;
        menu->current_count = item->child_count;
        menu->selected = 0U;
        menu->first_visible = 0U;
        menu->refresh = OLED_MENU_REFRESH_FULL;
    } else if ((item->type == OLED_MENU_ITEM_ACTION) &&
               (item->action != NULL)) {
        item->action(item->action_user);
        menu->refresh = OLED_MENU_REFRESH_FULL;
    } else if ((item->type == OLED_MENU_ITEM_CUSTOM) &&
               (item->custom_draw != NULL)) {
        menu->custom_item = item;
        if ((menu->display != NULL) && (menu->display->clear != NULL)) {
            menu->display->clear();
        }
        item->custom_draw(item->custom_user, 1U);
        menu->refresh = OLED_MENU_REFRESH_NONE;
    }
}

static void OledMenu_Back(oled_menu_t *menu)
{
    if (menu == NULL) {
        return;
    }
    if (menu->custom_item != NULL) {
        menu->custom_item = NULL;
        menu->refresh = OLED_MENU_REFRESH_FULL;
        return;
    }
    if (menu->depth == 0U) {
        return;
    }

    menu->depth--;
    menu->current_menu = menu->menu_stack[menu->depth];
    menu->current_count = menu->count_stack[menu->depth];
    menu->selected = menu->selected_stack[menu->depth];
    menu->first_visible = menu->first_stack[menu->depth];
    menu->refresh = OLED_MENU_REFRESH_FULL;
}

void OledMenu_Init(
    oled_menu_t *menu,
    const oled_menu_display_t *display,
    const oled_menu_item_t *root,
    uint8_t root_count)
{
    if (menu == NULL) {
        return;
    }
    memset(menu, 0, sizeof(*menu));
    menu->display = display;
    menu->root = root;
    menu->current_menu = root;
    menu->current_count = root_count;
    menu->refresh = OLED_MENU_REFRESH_FULL;
    menu->pending_key = OLED_MENU_KEY_NONE;
}

void OledMenu_PostKey(oled_menu_t *menu, oled_menu_key_t key)
{
    if (menu != NULL) {
        menu->pending_key = key;
    }
}

void OledMenu_RequestRefresh(oled_menu_t *menu, oled_menu_refresh_t refresh)
{
    if ((menu != NULL) && (refresh > menu->refresh)) {
        menu->refresh = refresh;
    }
}

void OledMenu_Process(oled_menu_t *menu)
{
    oled_menu_key_t key;
    const oled_menu_item_t *item;

    if (menu == NULL) {
        return;
    }

    key = menu->pending_key;
    menu->pending_key = OLED_MENU_KEY_NONE;

    if (menu->custom_item != NULL) {
        if (key == OLED_MENU_KEY_BACK) {
            OledMenu_Back(menu);
        } else if (menu->custom_item->custom_draw != NULL) {
            menu->custom_item->custom_draw(
                menu->custom_item->custom_user, 0U);
        }
    } else if (key == OLED_MENU_KEY_UP) {
        item = &menu->current_menu[menu->selected];
        if ((item->type == OLED_MENU_ITEM_INT) ||
            (item->type == OLED_MENU_ITEM_FLOAT)) {
            OledMenu_AdjustParameter(menu, item, 1);
        } else {
            OledMenu_MoveSelection(menu, -1);
        }
    } else if (key == OLED_MENU_KEY_DOWN) {
        item = &menu->current_menu[menu->selected];
        if ((item->type == OLED_MENU_ITEM_INT) ||
            (item->type == OLED_MENU_ITEM_FLOAT)) {
            OledMenu_AdjustParameter(menu, item, -1);
        } else {
            OledMenu_MoveSelection(menu, 1);
        }
    } else if (key == OLED_MENU_KEY_UP_REPEAT) {
        item = &menu->current_menu[menu->selected];
        OledMenu_AdjustParameter(menu, item, 1);
    } else if (key == OLED_MENU_KEY_DOWN_REPEAT) {
        item = &menu->current_menu[menu->selected];
        OledMenu_AdjustParameter(menu, item, -1);
    } else if (key == OLED_MENU_KEY_BACK) {
        OledMenu_Back(menu);
    } else if (key == OLED_MENU_KEY_ENTER) {
        OledMenu_Enter(menu);
    }

    if (menu->refresh == OLED_MENU_REFRESH_FULL) {
        OledMenu_DrawList(menu);
        menu->refresh = OLED_MENU_REFRESH_NONE;
    } else if (menu->refresh == OLED_MENU_REFRESH_VALUE) {
        OledMenu_DrawList(menu);
        menu->refresh = OLED_MENU_REFRESH_NONE;
    }
}

