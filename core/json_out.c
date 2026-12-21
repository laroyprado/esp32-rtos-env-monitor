#include "json_out.h"
#include <stdio.h>

size_t json_format_sample(char *buf, size_t cap, uint32_t t_s, const env_sample_t *s,
                          const char *state, uint32_t faults) {
    int32_t t = s->temp_c100;
    const char *sign = t < 0 ? "-" : "";
    uint32_t at = (uint32_t)(t < 0 ? -t : t);
    uint32_t hum_tenths = (s->hum_pct100 + 5) / 10;
    uint32_t press_tenths = (s->press_pa + 5) / 10;
    int n = snprintf(buf, cap,
        "{\"t\":%u,\"temp_c\":%s%u.%02u,\"hum_pct\":%u.%u,\"press_hpa\":%u.%u,\"state\":\"%s\",\"faults\":%u}",
        (unsigned)t_s, sign, (unsigned)(at / 100), (unsigned)(at % 100),
        (unsigned)(hum_tenths / 10), (unsigned)(hum_tenths % 10),
        (unsigned)(press_tenths / 10), (unsigned)(press_tenths % 10),
        state, (unsigned)faults);
    return (n < 0 || (size_t)n >= cap) ? 0 : (size_t)n;
}

/* Copy src into dst escaping quotes, backslashes and control characters. */
static size_t escape(char *dst, size_t cap, const char *src) {
    size_t o = 0;
    for (; *src; src++) {
        unsigned char c = (unsigned char)*src;
        if (c == '"' || c == '\\') {
            if (o + 2 >= cap) return (size_t)-1;
            dst[o++] = '\\'; dst[o++] = (char)c;
        } else if (c < 0x20) {
            if (o + 1 >= cap) return (size_t)-1;
            dst[o++] = '_';
        } else {
            if (o + 1 >= cap) return (size_t)-1;
            dst[o++] = (char)c;
        }
    }
    dst[o] = '\0';
    return o;
}

size_t json_format_event(char *buf, size_t cap, uint32_t t_s, const char *event, const char *detail) {
    char e[48], d[48];
    if (escape(e, sizeof e, event) == (size_t)-1) return 0;
    int n;
    if (detail) {
        if (escape(d, sizeof d, detail) == (size_t)-1) return 0;
        n = snprintf(buf, cap, "{\"t\":%u,\"event\":\"%s\",\"detail\":\"%s\"}", (unsigned)t_s, e, d);
    } else {
        n = snprintf(buf, cap, "{\"t\":%u,\"event\":\"%s\"}", (unsigned)t_s, e);
    }
    return (n < 0 || (size_t)n >= cap) ? 0 : (size_t)n;
}
