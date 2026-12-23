#include <string.h>
#include "minitest.h"
#include "ssd1306.h"

/* A fake display: records everything the driver sends. */
typedef struct {
    uint8_t cmd[64];   size_t ncmd;
    uint8_t data[SSD1306_PAGES * SSD1306_W];   size_t ndata;
    int calls;
    int fail_after;    /* -1: never fail */
} fake_t;

static int fake_write(void *ctx, uint8_t control, const uint8_t *data, size_t len) {
    fake_t *f = ctx;
    if (f->fail_after >= 0 && f->calls >= f->fail_after) return -1;
    f->calls++;
    if (control == SSD1306_CTRL_CMD) { memcpy(f->cmd + f->ncmd, data, len); f->ncmd += len; }
    else { memcpy(f->data + f->ndata, data, len); f->ndata += len; }
    return 0;
}

static void test_init_sequence(void) {
    fake_t f = { .fail_after = -1 };
    ssd1306_t d;
    CHECK_EQ(ssd1306_init(&d, fake_write, &f), 0);
    CHECK_EQ(f.cmd[0], 0xAE);                    /* off first */
    CHECK_EQ(f.cmd[f.ncmd - 1], 0xAF);           /* on last */
    CHECK_EQ(f.ndata, 0);
}

static void test_glyph_pixels(void) {
    ssd1306_t d; fake_t f = { .fail_after = -1 };
    ssd1306_init(&d, fake_write, &f);
    ssd1306_text(&d, 0, 0, "A");
    const uint8_t a[6] = { 0x7E, 0x11, 0x11, 0x11, 0x7E, 0x00 };
    CHECK(memcmp(d.fb[0], a, 6) == 0);
    ssd1306_text(&d, 6, 0, "1");                 /* next cell: 6 pixels to the right */
    CHECK_EQ(d.fb[0][6 + 2], 0x7F);
    CHECK_EQ(d.fb[1][0], 0);                     /* other rows untouched */
}

static void test_clipping(void) {
    ssd1306_t d; fake_t f = { .fail_after = -1 };
    ssd1306_init(&d, fake_write, &f);
    char long_line[64];
    memset(long_line, 'W', sizeof long_line - 1); long_line[sizeof long_line - 1] = 0;
    ssd1306_text(&d, 0, 2, long_line);           /* more than 21 characters: no overflow */
    CHECK_EQ(d.fb[2][SSD1306_W - 1], 0);         /* the 22nd cell does not fit and is dropped */
    CHECK_EQ(d.fb[2][SSD1306_CHARS * 6 - 2], 0x3F);   /* last pixel column of the 21st 'W' */
    ssd1306_text(&d, 0, 9, "x");                 /* page out of range: ignored */
    ssd1306_text(&d, -4, 0, "x");                /* negative column: ignored */
    ssd1306_text(&d, 200, 0, "x");               /* off the right edge: ignored */
    CHECK_EQ(d.fb[0][0], 0);
}

static void test_unknown_characters(void) {
    ssd1306_t d; fake_t f = { .fail_after = -1 };
    ssd1306_init(&d, fake_write, &f);
    ssd1306_text(&d, 0, 0, "\xC2\xB0");           /* a UTF-8 degree sign: shown as '?' */
    const uint8_t q[5] = { 0x02, 0x01, 0x51, 0x09, 0x06 };
    CHECK(memcmp(d.fb[0], q, 5) == 0);
    CHECK(memcmp(d.fb[0] + 6, q, 5) == 0);
}

static void test_flush_sends_the_whole_buffer(void) {
    ssd1306_t d; fake_t f = { .fail_after = -1 };
    ssd1306_init(&d, fake_write, &f);
    ssd1306_text(&d, 0, 7, "z");
    f.ncmd = 0;
    CHECK_EQ(ssd1306_flush(&d), 0);
    CHECK_EQ(f.ndata, SSD1306_PAGES * SSD1306_W);
    CHECK(memcmp(f.data, d.fb, sizeof d.fb) == 0);
    CHECK_EQ(f.cmd[0], 0x21);                    /* window set before the data */
    CHECK_EQ(f.cmd[2], 127);
    CHECK_EQ(f.cmd[5], 7);
}

static void test_bus_error_is_reported(void) {
    ssd1306_t d; fake_t f = { .fail_after = 3 };
    CHECK_EQ(ssd1306_init(&d, fake_write, &f), 0);        /* write 1 */
    CHECK(ssd1306_flush(&d) != 0);                        /* window = write 2, page 0 = 3, page 1 fails */
    CHECK_EQ(f.ndata, SSD1306_W);                         /* it stopped at the first failure */
    f.calls = 0; f.fail_after = 0;
    CHECK(ssd1306_init(&d, fake_write, &f) != 0);         /* a missing display is reported at init */
}

int main(void) {
    RUN(test_init_sequence);
    RUN(test_glyph_pixels);
    RUN(test_clipping);
    RUN(test_unknown_characters);
    RUN(test_flush_sends_the_whole_buffer);
    RUN(test_bus_error_is_reported);
    return TEST_REPORT();
}
