#include "calculator.h"
#include "oled.h"
#include "rpn.h"

#include <stdio.h>
#include <string.h>

static rpn_state state;
static bool g_shift;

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

static void show(rpn_status result)
{
    char value[32];
    if (state.entering) {
        size_t length = strlen(state.entry);
        bool pending = state.entry[length - 1] == 'E' ||
                       (length >= 2 && strcmp(state.entry + length - 2, "E-") == 0);
        snprintf(value, sizeof value, "%s%s", state.entry, pending ? "0" : "");
    } else {
        snprintf(value, sizeof value, "%.12G", state.x);
    }

    const char *status = g_shift ? "G" : "";
    switch (result) {
    case RPN_OK: break;
    case RPN_UNKNOWN_KEY: status = "N/A"; break;
    case RPN_DIVISION_BY_ZERO: status = "DIV0"; break;
    case RPN_DOMAIN_ERROR: status = "DOMAIN"; break;
    case RPN_RANGE_ERROR: status = "RANGE"; break;
    }
    oled_show(value, status);
}

void calculator_init(void)
{
    rpn_reset(&state);
    oled_init();
    show(RPN_OK);
}

void calculator_key(const char *label)
{
    if (strcmp(label, "g") == 0) {
        g_shift = !g_shift;
        show(RPN_OK);
        return;
    }

    int command = command_for(label);
    if (g_shift) {
        command = command == RPN_ENTER ? RPN_LAST_X : command == '\b' ? RPN_CLX : 0;
        g_shift = false;
    }
    show(rpn_press(&state, command));
}
