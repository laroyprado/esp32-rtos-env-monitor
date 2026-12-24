/* SSD1306 128x64 OLED, I2C. The driver keeps a frame buffer in RAM and sends it in one go;
   it does not know about I2C itself: the caller gives it a write function. That keeps the
   drawing code testable on the host. */
#ifndef SSD1306_H
#define SSD1306_H
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SSD1306_W      128
#define SSD1306_PAGES  8                 /* 8 rows of 8 pixels */
#define SSD1306_CHARS  (SSD1306_W / 6)   /* 5x7 font, 1 column of space: 21 characters per row */

#define SSD1306_CTRL_CMD  0x00
#define SSD1306_CTRL_DATA 0x40

/* Sends `len` bytes to the display, prefixed by the control byte. Returns 0 on success. */
typedef int (*ssd1306_write_fn)(void *ctx, uint8_t control, const uint8_t *data, size_t len);

typedef struct {
    ssd1306_write_fn write;
    void *ctx;
    uint8_t fb[SSD1306_PAGES][SSD1306_W];
} ssd1306_t;

int  ssd1306_init(ssd1306_t *d, ssd1306_write_fn write, void *ctx);   /* 0 = ok */
void ssd1306_clear(ssd1306_t *d);
/* Draws ASCII text at pixel column x on text row `page` (0..7). Clipped at the right edge. */
void ssd1306_text(ssd1306_t *d, int x, int page, const char *s);
int  ssd1306_flush(ssd1306_t *d);                                      /* 0 = ok */

#ifdef __cplusplus
}
#endif
#endif
