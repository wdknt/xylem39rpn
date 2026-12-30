#include "oled.h"

#include <string.h>
#include "hardware/spi.h"
#include "pico/stdlib.h"

enum {
    WIDTH = 256, HEIGHT = 64,
    OLED_SCK = 2, OLED_TX = 3, OLED_DC = 4, OLED_CS = 5, OLED_RESET = 6
};
static uint8_t frame[HEIGHT][WIDTH / 2];

static void send(bool data, const uint8_t *bytes, size_t count)
{
    gpio_put(OLED_DC, data);
    gpio_put(OLED_CS, false);
    spi_write_blocking(spi0, bytes, count);
    gpio_put(OLED_CS, true);
}

static void command(uint8_t code, uint8_t count, uint8_t a, uint8_t b)
{
    uint8_t args[] = {a, b};
    send(false, &code, 1);
    if (count) {
        send(true, args, count);
    }
}

static void flush(void)
{
    command(0x15, 2, 0x1c, 0x5b);  /* Visible segment groups, four pixels per group. */
    command(0x75, 2, 0x00, 0x3f);
    command(0x5c, 0, 0, 0);
    send(true, frame[0], sizeof frame);
}

void oled_init(void)
{
    const uint pins[] = {OLED_DC, OLED_CS, OLED_RESET};
    for (size_t i = 0; i < sizeof pins / sizeof pins[0]; ++i) {
        gpio_init(pins[i]);
        gpio_put(pins[i], true);
        gpio_set_dir(pins[i], GPIO_OUT);
    }
    spi_init(spi0, 2000000);
    spi_set_format(spi0, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_set_function(OLED_SCK, GPIO_FUNC_SPI);
    gpio_set_function(OLED_TX, GPIO_FUNC_SPI);

    sleep_ms(20);
    gpio_put(OLED_RESET, false);
    sleep_ms(10);
    gpio_put(OLED_RESET, true);
    sleep_ms(20);

    /* NHD-3.12-25664UCW2, 64 MUX and dual COM. Start at reduced contrast. */
    static const uint8_t init[][4] = {
        {0xfd,1,0x12,0}, {0xae,0,0,0}, {0xb3,1,0x91,0},
        {0xca,1,0x3f,0}, {0xa2,1,0,0}, {0xa1,1,0,0},
        {0xa0,2,0x14,0x11}, {0xb5,1,0,0}, {0xab,1,0x01,0},
        {0xb4,2,0xa0,0xfd}, {0xc1,1,0x50,0}, {0xc7,1,0x07,0},
        {0xb9,0,0,0}, {0xb1,1,0xe2,0}, {0xd1,2,0x82,0x20},
        {0xbb,1,0x1f,0}, {0xb6,1,0x08,0}, {0xbe,1,0x07,0},
        {0xa6,0,0,0}, {0xa9,0,0,0}
    };
    for (size_t i = 0; i < sizeof init / sizeof init[0]; ++i) {
        command(init[i][0], init[i][1], init[i][2], init[i][3]);
    }
    flush();
    command(0xaf, 0, 0, 0);
}

static const struct { char character; uint8_t rows[7]; } glyphs[] = {
    {'0',{14,17,19,21,25,17,14}}, {'1',{4,12,4,4,4,4,14}},
    {'2',{14,17,1,2,4,8,31}}, {'3',{30,1,1,14,1,1,30}},
    {'4',{2,6,10,18,31,2,2}}, {'5',{31,16,16,30,1,1,30}},
    {'6',{14,16,16,30,17,17,14}}, {'7',{31,1,2,4,8,8,8}},
    {'8',{14,17,17,14,17,17,14}}, {'9',{14,17,17,15,1,1,14}},
    {'.',{0,0,0,0,0,6,6}}, {'-',{0,0,0,31,0,0,0}},
    {'+',{0,4,4,31,4,4,0}}, {'/',{1,1,2,4,8,16,16}},
    {'A',{14,17,17,31,17,17,17}}, {'D',{30,17,17,17,17,17,30}},
    {'E',{31,16,16,30,16,16,31}}, {'G',{14,17,16,23,17,17,15}},
    {'I',{14,4,4,4,4,4,14}}, {'M',{17,27,21,21,17,17,17}},
    {'N',{17,25,21,19,17,17,17}}, {'O',{14,17,17,17,17,17,14}},
    {'R',{30,17,17,30,20,18,17}}, {'V',{17,17,17,17,17,10,4}},
    {'B',{30,17,17,30,17,17,30}}, {'T',{31,4,4,4,4,4,4}},
    {'X',{17,17,10,4,10,17,17}}, {'Y',{17,17,10,4,4,4,4}},
    {'Z',{31,1,2,4,8,16,31}}
};

static void draw_text(const char *text, uint x, uint y, uint scale)
{
    for (; *text; ++text, x += 6 * scale) {
        for (size_t i = 0; i < sizeof glyphs / sizeof glyphs[0]; ++i) {
            if (glyphs[i].character != *text) {
                continue;
            }
            for (uint row = 0; row < 7; ++row) {
                for (uint col = 0; col < 5; ++col) {
                    if (!(glyphs[i].rows[row] & (16u >> col))) {
                        continue;
                    }
                    for (uint dy = 0; dy < scale; ++dy) {
                        for (uint dx = 0; dx < scale; ++dx) {
                            uint px = x + col * scale + dx;
                            uint py = y + row * scale + dy;
                            frame[py][px / 2] |= px % 2 ? 0x0f : 0xf0;
                        }
                    }
                }
            }
            break;
        }
    }
}

static void draw_right(const char *text, uint y, uint scale, uint minimum_x)
{
    size_t length = strlen(text);
    if (length == 0) {
        return;
    }
    size_t available = WIDTH - 6 - minimum_x;
    while (scale > 1 && (6 * length - 1) * scale > available) {
        --scale;
    }
    size_t width = (6 * length - 1) * scale;
    if (width <= available) {
        draw_text(text, WIDTH - 6 - width, y, scale);
    }
}

void oled_show(const char *x, const char *y, const char *status, const char *error)
{
    memset(frame, 0, sizeof frame);
    draw_right(status, 3, 1, 6);
    uint x_scale = strlen(x) > 13 ? 2 : 3;
    draw_right(x, 12 + (34 - 7 * x_scale) / 2, x_scale, 6);

    if (*error) {
        draw_text(error, 6, 48, 2);
    } else {
        draw_text("Y", 6, 48, 2);
        draw_right(y, 48, 2, 24);
    }
    flush();
}

void oled_show_stack(const char *x, const char *y, const char *z, const char *t)
{
    memset(frame, 0, sizeof frame);
    const char *labels[] = {"X", "Y", "Z", "T"};
    const char *values[] = {x, y, z, t};
    for (uint row = 0; row < 4; ++row) {
        uint top = row * 16 + 1;
        draw_text(labels[row], 6, top, 2);
        draw_right(values[row], top, 2, 24);
    }
    flush();
}
