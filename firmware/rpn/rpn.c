#include "rpn.h"

#include <math.h>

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

static rpn_status enter_digit(rpn_state *state, int digit)
{
    double value = state->entering ? state->x * 10.0 + digit : digit;
    if (!isfinite(value)) {
        return RPN_RANGE_ERROR;
    }
    if (!state->entering && state->lift_enabled) {
        lift(state);
    }
    state->x = value;
    state->entering = true;
    return RPN_OK;
}

rpn_status rpn_press(rpn_state *state, int key)
{
    if (key >= '0' && key <= '9') {
        return enter_digit(state, key - '0');
    }

    double x = state->x;
    double y = state->y;
    double result;

    switch (key) {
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
