#include <stdio.h>
#include <string.h>

#include "ws281x.h"
#include "ws281x_params.h"
#include "xtimer.h"
#include "lcd_font_5x7.h"
#include "font_3x5.h"
#include "shell.h"

static char line_buf[120];

static ws281x_t dev;

static const color_rgb_t rainbow[] = {
    {.r = 0x94, .g = 0x00, .b = 0xd3},
    {.r = 0x4b, .g = 0x00, .b = 0x82},
    {.r = 0x00, .g = 0x00, .b = 0xff},
    {.r = 0x00, .g = 0xff, .b = 0x00},
    {.r = 0xff, .g = 0xff, .b = 0x00},
    {.r = 0xff, .g = 0x7f, .b = 0xd3},
    {.r = 0xff, .g = 0x00, .b = 0x00},
};

#define RAINBOW_LEN     ARRAY_SIZE(rainbow)

static const uint8_t riot_logo[] = {
    0x30, 0x70, 0x58, 0x48, 0x48, 0x40, 0x7e,
    0x3f, 0x01, 0x09, 0x09, 0x2d, 0x67, 0x46,   /* R */
    0x00, 0x00, 0x78, 0x00, 0x00,               /* i */
    0x30, 0x48, 0x48, 0x48, 0x30,               /* o */
    0x00, 0x00,
    0x08, 0x08, 0x78, 0x08, 0x08,               /* t */
    0x00, 0x00,
};

#define RIOT_LOGO_LEN     ARRAY_SIZE(riot_logo)

static const color_rgb_t riot_logo_red = { .r = 0xbd, .g = 0x20, .b = 0x2c };
static const color_rgb_t riot_logo_green = { .r = 0x3f, .g = 0xa7, .b = 0x88 };

void shift_buf(void) {
    for (unsigned i = 0; i < 56 - 7; ++i) {
        ws281x_buf[i * 3 + 0] = ws281x_buf[((i / 7 + 1) * 7 + 6 - i % 7) * 3 + 0];
        ws281x_buf[i * 3 + 1] = ws281x_buf[((i / 7 + 1) * 7 + 6 - i % 7) * 3 + 1];
        ws281x_buf[i * 3 + 2] = ws281x_buf[((i / 7 + 1) * 7 + 6 - i % 7) * 3 + 2];
    }
}

void write_logo(ws281x_t *dev) {
    for (unsigned i = 0; i < RIOT_LOGO_LEN; ++i) {
        shift_buf();
        color_rgb_t fg = (i < 14) ? riot_logo_red : riot_logo_green;
        color_rgb_t bg = {.r = 0x40, .g = 0x40, .b = 0x40};
        uint8_t col = riot_logo[i];
        ws281x_set(dev, 55, (col & (1 << 6)) ? fg : bg);
        ws281x_set(dev, 54, (col & (1 << 5)) ? fg : bg);
        ws281x_set(dev, 53, (col & (1 << 4)) ? fg : bg);
        ws281x_set(dev, 52, (col & (1 << 3)) ? fg : bg);
        ws281x_set(dev, 51, (col & (1 << 2)) ? fg : bg);
        ws281x_set(dev, 50, (col & (1 << 1)) ? fg : bg);
        ws281x_set(dev, 49, (col & 1) ? fg : bg);
        ws281x_write(dev);
        xtimer_msleep(40);
    }
}

void write_char(ws281x_t *dev, uint8_t ascii) {
    uint8_t id = ascii - 0x20;
    color_rgb_t fg = {.r = 0xff/4, .g = 0xff/4, .b = 0xff/4};
    color_rgb_t bg = {.r = 0, .g = 0, .b = 0};

    if ((ascii == 0xc2) | (ascii == 0xc3)) return;
    if (ascii > 0x7f) {
        switch (ascii) {
            case 0xb0: id = 0x60; break;
            case 0x80: id = 0x61; break;
            case 0x87: id = 0x62; break;
            case 0x88: id = 0x63; break;
            case 0x89: id = 0x64; break;
            case 0x8a: id = 0x65; break;
            case 0x8b: id = 0x66; break;
            case 0x8e: id = 0x67; break;
            case 0x8f: id = 0x68; break;
            case 0x94: id = 0x69; break;
            case 0x96: id = 0x6a; break;
            case 0x9b: id = 0x6b; break;
            case 0x9c: id = 0x6c; break;
            case 0xa0: id = 0x6d; break;
            case 0xa2: id = 0x6e; break;
            case 0xa7: id = 0x6f; break;
            case 0xa8: id = 0x70; break;
            case 0xa9: id = 0x71; break;
            case 0xaa: id = 0x72; break;
            case 0xab: id = 0x73; break;
            case 0xae: id = 0x74; break;
            case 0xaf: id = 0x75; break;
            case 0xb4: id = 0x76; break;
            case 0xb6: id = 0x77; break;
            case 0xbb: id = 0x78; break;
            case 0xbc: id = 0x79; break;
            default: return;
        }
    }

    for (unsigned i = 0; i < 3; ++i) {
        shift_buf();
        uint8_t col = font_3x5[id][i];
        ws281x_set(dev, 49, (col & 1) ? fg : bg);
        ws281x_set(dev, 50, (col & (1 << 1)) ? fg : bg);
        ws281x_set(dev, 51, (col & (1 << 2)) ? fg : bg);
        ws281x_set(dev, 52, (col & (1 << 3)) ? fg : bg);
        ws281x_set(dev, 53, (col & (1 << 4)) ? fg : bg);
        ws281x_set(dev, 54, (col & (1 << 5)) ? fg : bg);
        ws281x_set(dev, 55, (col & (1 << 6)) ? fg : bg);
        ws281x_write(dev);
        xtimer_msleep(42);
    }
    shift_buf();
    ws281x_set(dev, 49, bg);
    ws281x_set(dev, 50, bg);
    ws281x_set(dev, 51, bg);
    ws281x_set(dev, 52, bg);
    ws281x_set(dev, 53, bg);
    ws281x_set(dev, 54, bg);
    ws281x_set(dev, 55, bg);
    ws281x_write(dev);
}

void write_string(ws281x_t *dev, char* str) {
    uint8_t len = strlen(str);
    for (uint8_t i = 0; i < len; i++) {
        write_char(dev, str[i]);
        //~ printf("%c (0x%x)\n", str[i], str[i]);
    }
}

void moving_rainbow(ws281x_t *dev){
    unsigned offset = 0;
    xtimer_ticks32_t last_wakeup = xtimer_now();
    for (unsigned i = 0; i < 100; i++) {
        for (uint16_t j = 0; j < dev->params.numof; j++) {
            ws281x_set(dev, j, rainbow[(j + offset) % RAINBOW_LEN]);
        }
        offset++;
        ws281x_write(dev);
        xtimer_periodic_wakeup(&last_wakeup, 40 * US_PER_MS);
    }    
}

static int cmd_write(int argc, char **argv)
{
    for (int i = 1; i < argc; ++i) {
        write_string(&dev, " ");
        write_string(&dev, argv[i]);
    }
    return 0;
}

static int cmd_logo(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    write_logo(&dev);
    return 0;
}

static int cmd_rainbow(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    moving_rainbow(&dev);
    return 0;
}
static const shell_command_t shell_commands[] = {
    { "logo", "Write the Riot logo to the led panel", cmd_logo },
    { "write", "Write a string to the led panel", cmd_write },
    { "rainbow", "Animation: Moving rainbow", cmd_rainbow },
    { NULL, NULL, NULL }
};

int main(void)
{
    //~ int retval;

    ws281x_init(&dev, &ws281x_params[0]);

    //~ write_string(&dev, "This is ");
    //~ write_logo(&dev);
    //~ write_string(&dev, "! Welcome to the friendly Operating System for the Internet of Things.  ");

    moving_rainbow(&dev);

    shell_run(shell_commands, line_buf, sizeof(line_buf));

    while (1) {
        puts("\nAnimation: Fading rainbow...");
        last_wakeup = xtimer_now();
        for (unsigned i = 0; i < RAINBOW_LEN; i++) {
            for (unsigned j = 0; j < 255; j++) {
                color_rgb_t col;
                color_rgb_set_brightness(&rainbow[i], &col, j);
                for (uint16_t k = 0; k < dev.params.numof; k++) {
                    ws281x_set(&dev, k, col);
                }
                ws281x_write(&dev);
                xtimer_periodic_wakeup(&last_wakeup, 10 * US_PER_MS);
            }
            for (unsigned j = 255; j > 0; j--) {
                color_rgb_t col;
                color_rgb_set_brightness(&rainbow[i], &col, j);
                for (uint16_t k = 0; k < dev.params.numof; k++) {
                    ws281x_set(&dev, k, col);
                }
                ws281x_write(&dev);
                xtimer_periodic_wakeup(&last_wakeup, 10 * US_PER_MS);
            }
        }

        puts("\nAnimation: 100 rainbows. (You'll need a long chain for this)");
        uint8_t buf[RAINBOW_LEN * WS281X_BYTES_PER_DEVICE];
        for (unsigned i = 0; i < RAINBOW_LEN; i++) {
            ws281x_set_buffer(buf, i, rainbow[i]);
        }

        ws281x_prepare_transmission(&dev);
        for (unsigned i = 0; i < 100; i++) {
            ws281x_write_buffer(&dev, buf, sizeof(buf));
        }
        ws281x_end_transmission(&dev);

        /* wait some time to allow testers to verify the result */
        xtimer_sleep(1);
    }

    return 0;
}
