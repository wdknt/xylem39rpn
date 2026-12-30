#ifndef RPN_MX39_RPN_H
#define RPN_MX39_RPN_H

#include <stdbool.h>

enum { RPN_ENTRY_CAPACITY = 20 };

typedef struct {
    double x, y, z, t;
    double last_x;
    bool lift_enabled;
    bool entering;
    char entry[RPN_ENTRY_CAPACITY];
} rpn_state;

typedef enum {
    RPN_ENTER = 256,
    RPN_LAST_X,
    RPN_SQRT,
    RPN_CHS,
    RPN_EEX,
    RPN_CLX
} rpn_command;

typedef enum {
    RPN_OK,
    RPN_UNKNOWN_KEY,
    RPN_DIVISION_BY_ZERO,
    RPN_DOMAIN_ERROR,
    RPN_RANGE_ERROR
} rpn_status;

void rpn_reset(rpn_state *state);

/* Accepts '0' through '9', '.', '+', '-', '*', '/', '\b', or an rpn_command.
 * On error, preserves the entire state, including any pending input.
 */
rpn_status rpn_press(rpn_state *state, int key);

#endif
