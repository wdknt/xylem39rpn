#include "calculator.h"
#include "oled.h"
#include "rpn.h"

#include <stdio.h>
#include <string.h>

static rpn_state state;
static bool g_shift;
static bool stack_view;
static rpn_status last_status;

static int command_for(const char *label)
{
    if (label[1] == '\0' && strchr("0123456789.+", label[0])) {
        return label[0];
    }

    static const struct { const char *label; int command; } commands[] = {
        {"−", '-'}, {"×", '*'}, {"÷", '/'}, {"√x", RPN_SQRT},
        {"ENTER", RPN_ENTER}, {"CHS", RPN_CHS}, {"EEX", RPN_EEX}, {"←", '\b'}
    };
    for (size_t i = 0; i < sizeof commands / sizeof commands[0]; ++i) {
        if (strcmp(label, commands[i].label) == 0) {
            return commands[i].command;
        }
    }
    return 0;
}

static void format_value(char value[32], double number)
{
    snprintf(value, 32, "%.12G", number);
}

static void show(void)
{
    char value[32];
    if (state.entering) {
        size_t length = strlen(state.entry);
        bool pending = state.entry[length - 1] == 'E' ||
                       (length >= 2 && strcmp(state.entry + length - 2, "E-") == 0);
        snprintf(value, sizeof value, "%s%s", state.entry, pending ? "0" : "");
    } else {
        format_value(value, state.x);
    }

    char y[32];
    format_value(y, state.y);
    if (stack_view) {
        char z[32], t[32];
        format_value(z, state.z);
        format_value(t, state.t);
        oled_show_stack(value, y, z, t);
        return;
    }

    const char *error = "";
    switch (last_status) {
    case RPN_OK: break;
    case RPN_UNKNOWN_KEY: error = "N/A"; break;
    case RPN_DIVISION_BY_ZERO: error = "DIV BY ZERO"; break;
    case RPN_DOMAIN_ERROR: error = "DOMAIN"; break;
    case RPN_RANGE_ERROR: error = "RANGE"; break;
    }
    oled_show(value, y, g_shift ? "G" : "", error);
}

void calculator_init(void)
{
    rpn_reset(&state);
    g_shift = false;
    stack_view = false;
    last_status = RPN_OK;
    oled_init();
    show();
}

void calculator_key(const char *label)
{
    if (strcmp(label, "MODE") == 0) {
        stack_view = !stack_view;
        show();
        return;
    }
    if (stack_view) {
        return;
    }
    if (strcmp(label, "g") == 0) {
        g_shift = !g_shift;
        last_status = RPN_OK;
        show();
        return;
    }

    int command = command_for(label);
    if (g_shift) {
        command = command == RPN_ENTER ? RPN_LAST_X : command == '\b' ? RPN_CLX : 0;
        g_shift = false;
    }
    last_status = rpn_press(&state, command);
    show();
}
