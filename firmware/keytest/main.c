#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "pico/stdlib.h"
#include "pico/stdio_usb.h"

#ifdef MX39_CALCULATOR
#include "calculator.h"
#endif

enum { ROWS = 5, COLS = 8, SETTLE_US = 100, SCAN_MS = 2, DEBOUNCE_MS = 12 };

static const uint row_gpio[ROWS] = {26, 27, 28, 29, 24};
static const uint col_gpio[COLS] = {25, 22, 23, 20, 7, 11, 10, 9};

typedef struct {
    const char *label;
    const char *position;
    const char *switch_ref;
    const char *diode_ref;
} key_info_t;

static const key_info_t keymap[ROWS][COLS] = {
#include "keymap.inc"
};

typedef struct {
    bool candidate;
    bool stable;
    uint64_t changed_us;
} debounce_t;

static debounce_t states[ROWS][COLS];

static void matrix_init(void)
{
    for (uint row = 0; row < ROWS; ++row) {
        gpio_init(row_gpio[row]);
        gpio_disable_pulls(row_gpio[row]);
        gpio_put(row_gpio[row], false);
        gpio_set_dir(row_gpio[row], GPIO_IN);
    }

    for (uint col = 0; col < COLS; ++col) {
        gpio_init(col_gpio[col]);
        gpio_set_dir(col_gpio[col], GPIO_IN);
        gpio_disable_pulls(col_gpio[col]);
    }
}

static void matrix_read(bool samples[ROWS][COLS])
{
    for (uint row = 0; row < ROWS; ++row) {
        uint pin = row_gpio[row];
        gpio_set_dir(pin, GPIO_OUT);
        sleep_us(SETTLE_US);

        for (uint col = 0; col < COLS; ++col) {
            samples[row][col] = !gpio_get(col_gpio[col]);
        }

        gpio_set_dir(pin, GPIO_IN);
    }
}

static void report_changes(const bool samples[ROWS][COLS], uint64_t now)
{
    for (uint row = 0; row < ROWS; ++row) {
        for (uint col = 0; col < COLS; ++col) {
            debounce_t *state = &states[row][col];
            bool pressed = samples[row][col];
            if (pressed != state->candidate) {
                state->candidate = pressed;
                state->changed_us = now;
                continue;
            }
            if (pressed == state->stable ||
                now - state->changed_us < DEBOUNCE_MS * 1000u) {
                continue;
            }

            state->stable = pressed;
            const char *event = pressed ? "DOWN" : "UP";
            const key_info_t *key = &keymap[row][col];
#ifdef MX39_CALCULATOR
            if (pressed && key->label) {
                calculator_key(key->label);
            }
            if (!stdio_usb_connected()) {
                continue;
            }
#endif
            if (key->label) {
                printf("%s  %s  %s  R%u/C%u  %s %s\n", event, key->label,
                       key->position, row, col, key->switch_ref, key->diode_ref);
            } else {
                printf("WARN %s  R%u/C%u  unpopulated\n", event, row, col);
            }
        }
    }
}

int main(void)
{
    stdio_init_all();
    matrix_init();

#ifdef MX39_CALCULATOR
    calculator_init();
    for (;;) {
        bool samples[ROWS][COLS];
        matrix_read(samples);
        report_changes(samples, time_us_64());
        sleep_ms(SCAN_MS);
    }
#else
    for (;;) {
        while (!stdio_usb_connected()) {
            sleep_ms(50);
        }

        puts("RPN MX39 key test | 39 keys | rows R0-R4, columns C0-C7");
        puts("Press and release each key. R4/C4 should never trigger.");
        for (uint row = 0; row < ROWS; ++row) {
            for (uint col = 0; col < COLS; ++col) {
                states[row][col] = (debounce_t){0};
            }
        }

        while (stdio_usb_connected()) {
            bool samples[ROWS][COLS];
            matrix_read(samples);
            report_changes(samples, time_us_64());
            sleep_ms(SCAN_MS);
        }
    }
#endif
}
