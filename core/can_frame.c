#include "can_frame.h"
#include <stdio.h>

static void put16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v & 0xFF); p[1] = (uint8_t)(v >> 8); }
static uint16_t get16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }

void can_pack_env(can_frame_t *f, const env_sample_t *s, uint8_t alarm_state, uint32_t faults) {
    uint32_t press_tenths = (s->press_pa + 5) / 10;      /* 0.1 hPa */
    if (press_tenths > 0xFFFF) press_tenths = 0xFFFF;
    uint32_t hum = s->hum_pct100 > 0xFFFF ? 0xFFFF : s->hum_pct100;
    int32_t t = s->temp_c100;
    if (t < -32768) t = -32768;
    if (t > 32767) t = 32767;

    f->id = CAN_ID_ENV;
    f->len = 8;
    put16(f->data + 0, (uint16_t)(int16_t)t);
    put16(f->data + 2, (uint16_t)hum);
    put16(f->data + 4, (uint16_t)press_tenths);
    f->data[6] = alarm_state;
    f->data[7] = faults > 255 ? 255 : (uint8_t)faults;
}

int can_unpack_env(const can_frame_t *f, env_sample_t *s, uint8_t *alarm_state, uint8_t *faults) {
    if (f->id != CAN_ID_ENV || f->len != 8) return -1;
    s->temp_c100 = (int16_t)get16(f->data + 0);
    s->hum_pct100 = get16(f->data + 2);
    s->press_pa = (uint32_t)get16(f->data + 4) * 10;
    *alarm_state = f->data[6];
    *faults = f->data[7];
    return 0;
}

size_t can_format_candump(char *buf, size_t cap, uint64_t t_us, const char *iface, const can_frame_t *f) {
    int n = snprintf(buf, cap, "(%llu.%06llu) %s %03X#",
                     (unsigned long long)(t_us / 1000000), (unsigned long long)(t_us % 1000000),
                     iface, (unsigned)f->id);
    if (n < 0 || (size_t)n + 2 * f->len + 1 > cap) return 0;
    for (int i = 0; i < f->len; i++) n += snprintf(buf + n, cap - (size_t)n, "%02X", f->data[i]);
    return (size_t)n;
}
