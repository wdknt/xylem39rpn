#include "rpn.h"

#include <stdio.h>
#include <stdlib.h>

typedef enum { LIFT_BLOCKED, LIFT_READY, LIFT_UNCHECKED } lift_expectation;

typedef struct {
    int key;
    double x, y, z, t, last_x;
    lift_expectation lift;
    bool entering;
} checkpoint;

static void check(rpn_state *state, checkpoint expected, unsigned section, size_t step)
{
    rpn_status status = rpn_press(state, expected.key);
    if (status == RPN_OK && state->x == expected.x && state->y == expected.y &&
        state->z == expected.z && state->t == expected.t &&
        state->last_x == expected.last_x && state->entering == expected.entering &&
        (expected.lift == LIFT_UNCHECKED ||
         state->lift_enabled == (expected.lift == LIFT_READY))) {
        return;
    }
    fprintf(stderr, "Case %u step %zu failed: status=%d stack=(%.17g, %.17g, %.17g, %.17g)"
            " LAST X=%.17g lift=%d entering=%d\n", section, step, status,
            state->x, state->y, state->z, state->t, state->last_x,
            state->lift_enabled, state->entering);
    exit(EXIT_FAILURE);
}

/* Expected values from the RPN MX39 stack test specification, cases 1–5. */
static const checkpoint case_1[] = {
    { '2', 2, 0, 0, 0, 0, LIFT_UNCHECKED, true },
    { RPN_ENTER, 2, 2, 0, 0, 0, LIFT_BLOCKED, false },
    { '3', 3, 2, 0, 0, 0, LIFT_UNCHECKED, true },
    { '+', 5, 0, 0, 0, 3, LIFT_READY, false },
    { '4', 4, 5, 0, 0, 3, LIFT_UNCHECKED, true },
    { '2', 42, 5, 0, 0, 3, LIFT_UNCHECKED, true },
};

static const checkpoint case_2[] = {
    { RPN_ENTER, 2, 2, 8, 11, 99, LIFT_BLOCKED, false },
    { RPN_ENTER, 2, 2, 2, 8, 99, LIFT_BLOCKED, false },
    { '3', 3, 2, 2, 8, 99, LIFT_UNCHECKED, true },
    { '+', 5, 2, 8, 8, 3, LIFT_READY, false },
    { '+', 7, 8, 8, 8, 5, LIFT_READY, false },
    { '+', 15, 8, 8, 8, 7, LIFT_READY, false },
};

static const checkpoint case_3[] = {
    { '+', 10, 11, 13, 13, 2, LIFT_READY, false },
    { '-', 6, 11, 13, 13, 2, LIFT_READY, false },
    { '*', 16, 11, 13, 13, 2, LIFT_READY, false },
    { '/', 4, 11, 13, 13, 2, LIFT_READY, false },
};

static const checkpoint case_4[] = {
    { RPN_SQRT, 3, 8, 11, 13, 9, LIFT_READY, false },
    { RPN_LAST_X, 9, 3, 8, 11, 9, LIFT_READY, false },
    { RPN_LAST_X, 9, 9, 3, 8, 9, LIFT_READY, false },
};

static const checkpoint case_5[] = {
    { RPN_ENTER, 2, 2, 8, 11, 9, LIFT_BLOCKED, false },
    { RPN_LAST_X, 9, 2, 8, 11, 9, LIFT_READY, false },
    { '4', 4, 9, 2, 8, 9, LIFT_UNCHECKED, true },
};

#define LENGTH(array) (sizeof(array) / sizeof((array)[0]))

static void run_case(unsigned section, const checkpoint *steps, size_t count,
                     rpn_state initial, bool independent)
{
    rpn_state state = initial;
    for (size_t i = 0; i < count; ++i) {
        if (independent) {
            state = initial;
        }
        check(&state, steps[i], section, i + 1);
    }
}

int main(void)
{
    rpn_state reset;
    rpn_reset(&reset);
    if (reset.x || reset.y || reset.z || reset.t || reset.last_x ||
        !reset.lift_enabled || reset.entering) {
        fputs("Reset state failed\n", stderr);
        return EXIT_FAILURE;
    }

    rpn_state seeded = {.x = 2, .y = 8, .z = 11, .t = 13, .last_x = 99,
                        .lift_enabled = true};
    run_case(1, case_1, LENGTH(case_1), reset, false);
    run_case(2, case_2, LENGTH(case_2), seeded, false);
    run_case(3, case_3, LENGTH(case_3), seeded, true);
    run_case(4, case_4, LENGTH(case_4), (rpn_state){
        .x = 9, .y = 8, .z = 11, .t = 13, .last_x = 99, .lift_enabled = true
    }, false);
    seeded.last_x = 9;
    run_case(5, case_5, LENGTH(case_5), seeded, false);

    printf("PASS: 5 cases, %zu checkpoints\n",
           LENGTH(case_1) + LENGTH(case_2) + LENGTH(case_3) +
           LENGTH(case_4) + LENGTH(case_5));
    return EXIT_SUCCESS;
}
