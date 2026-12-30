#include "rpn.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

void rpn_reset(rpn_state *state)
{
    *state = (rpn_state){.lift_enabled = true};
}

static void lift(rpn_state *state)
{
    state->t = state->z;
    state->z = state->y;
    state->y = state->x;
}

static rpn_status set_entry(rpn_state *state, const char *entry)
{
    /* strtod treats a trailing E or E- as an incomplete exponent, so
       the numeric value remains that of the mantissa until digits arrive. */
    double value = strtod(entry, NULL);
    if (!isfinite(value)) {
        return RPN_RANGE_ERROR;
    }
    if (!state->entering && state->lift_enabled) {
        lift(state);
    }
    strcpy(state->entry, entry);
    state->x = value;
    state->entering = true;
    return RPN_OK;
}

static rpn_status append_entry(rpn_state *state, int key)
{
    char entry[RPN_ENTRY_CAPACITY] = "";
    if (state->entering) {
        strcpy(entry, state->entry);
    }
    char *exponent = strchr(entry, 'E');
    if ((key == '.' && (exponent || strchr(entry, '.'))) ||
        (key == RPN_EEX && exponent)) {
        return RPN_OK;
    }

    size_t length = strlen(entry);
    if (length == 0 && key == '.') {
        entry[length++] = '0';
    } else if (length == 0 && key == RPN_EEX) {
        entry[length++] = '1';
    }
    /* Reserve room for the optional sign and the terminating null. */
    if (length >= sizeof entry - 2) {
        return RPN_RANGE_ERROR;
    }
    entry[length++] = key == RPN_EEX ? 'E' : (char)key;
    entry[length] = '\0';
    return set_entry(state, entry);
}

static rpn_status change_sign(rpn_state *state)
{
    if (!state->entering) {
        state->x = -state->x;
        state->lift_enabled = true;
        return RPN_OK;
    }

    char entry[RPN_ENTRY_CAPACITY];
    strcpy(entry, state->entry);
    char *exponent = strchr(entry, 'E');
    char *sign = exponent ? exponent + 1 : entry;
    if (*sign == '-') {
        memmove(sign, sign + 1, strlen(sign));
    } else {
        if (strlen(entry) >= sizeof entry - 1) {
            return RPN_RANGE_ERROR;
        }
        memmove(sign + 1, sign, strlen(sign) + 1);
        *sign = '-';
    }
    return set_entry(state, entry);
}

static rpn_status clear_entry(rpn_state *state, bool backspace)
{
    if (backspace && state->entering) {
        char entry[RPN_ENTRY_CAPACITY];
        strcpy(entry, state->entry);
        entry[strlen(entry) - 1] = '\0';
        if (entry[0] != '\0' && strcmp(entry, "-") != 0) {
            return set_entry(state, entry);
        }
    }
    state->x = 0;
    state->entering = false;
    state->lift_enabled = false;
    return RPN_OK;
}

rpn_status rpn_press(rpn_state *state, int key)
{
    if ((key >= '0' && key <= '9') || key == '.' || key == RPN_EEX) {
        return append_entry(state, key);
    }

    double x = state->x;
    double y = state->y;
    double result;

    switch (key) {
    case RPN_CHS:
        return change_sign(state);
    case '\b':
    case RPN_CLX:
        return clear_entry(state, key == '\b');
    case RPN_ENTER:
        lift(state);
        state->entering = false;
        state->lift_enabled = false;
        return RPN_OK;
    case RPN_LAST_X:
        if (state->lift_enabled || state->entering) {
            lift(state);
        }
        state->x = state->last_x;
        state->entering = false;
        state->lift_enabled = true;
        return RPN_OK;
    case RPN_SQRT:
        if (x < 0.0) {
            return RPN_DOMAIN_ERROR;
        }
        state->x = sqrt(x);
        state->last_x = x;
        state->entering = false;
        state->lift_enabled = true;
        return RPN_OK;
    case '+':
        result = y + x;
        break;
    case '-':
        result = y - x;
        break;
    case '*':
        result = y * x;
        break;
    case '/':
        if (x == 0.0) {
            return RPN_DIVISION_BY_ZERO;
        }
        result = y / x;
        break;
    default:
        return RPN_UNKNOWN_KEY;
    }

    if (!isfinite(result)) {
        return RPN_RANGE_ERROR;
    }
    state->last_x = x;
    state->x = result;
    state->y = state->z;
    state->z = state->t;
    state->entering = false;
    state->lift_enabled = true;
    return RPN_OK;
}
