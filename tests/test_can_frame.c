#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "minitest.h"
#include "can_frame.h"

static void test_pack_layout(void) {
    can_frame_t f; env_sample_t s = {2463, 5120, 101340};
    can_pack_env(&f, &s, 2, 3);
    CHECK_EQ(f.id, 0x200); CHECK_EQ(f.len, 8);
    CHECK_EQ(f.data[0], 2463 & 0xFF); CHECK_EQ(f.data[1], 2463 >> 8);
    CHECK_EQ(f.data[2], 5120 & 0xFF); CHECK_EQ(f.data[3], 5120 >> 8);
    CHECK_EQ(f.data[4], 10134 & 0xFF); CHECK_EQ(f.data[5], 10134 >> 8);
    CHECK_EQ(f.data[6], 2); CHECK_EQ(f.data[7], 3);
}

static void test_round_trip(void) {
    can_frame_t f; env_sample_t s = {-1234, 8050, 100653}, o; uint8_t st, fl;
    can_pack_env(&f, &s, 4, 7);
    CHECK_EQ(can_unpack_env(&f, &o, &st, &fl), 0);
    CHECK_EQ(o.temp_c100, -1234);
    CHECK_EQ(o.hum_pct100, 8050);
    CHECK_NEAR(o.press_pa, 100653, 5);      /* 0.1 hPa resolution */
    CHECK_EQ(st, 4); CHECK_EQ(fl, 7);
}

static void test_fault_counter_saturates(void) {
    can_frame_t f; env_sample_t s = {0, 0, 100000};
    can_pack_env(&f, &s, 0, 100000);
    CHECK_EQ(f.data[7], 255);
}

static void test_unpack_rejects_other_frames(void) {
    can_frame_t f = {0x123, 8, {0}}; env_sample_t s; uint8_t a, b;
    CHECK(can_unpack_env(&f, &s, &a, &b) != 0);
}

static void test_candump_format(void) {
    char b[80]; can_frame_t f; env_sample_t s = {2463, 5120, 101340};
    can_pack_env(&f, &s, 0, 0);
    can_format_candump(b, sizeof b, 1700000001250000ull, "can0", &f);
    CHECK_STR(b, "(1700000001.250000) can0 200#9F09001496270000");
}

/* The signals.cfg shipped for the gateway must describe exactly what can_pack_env writes. */
static double decode(const can_frame_t *f, int start, int len, int is_signed, double factor, double offset) {
    unsigned long long raw = 0;
    for (int i = 0; i < len; i++) {
        int bit = start + i;
        if ((f->data[bit / 8] >> (bit % 8)) & 1) raw |= 1ull << i;
    }
    long long v = (long long)raw;
    if (is_signed && (raw >> (len - 1)) & 1) v = (long long)raw - (1ll << len);
    return (double)v * factor + offset;
}

static void test_contract_matches_the_packing(void) {
    char path[512];
    snprintf(path, sizeof path, "%s/contract/signals.cfg", SOURCE_DIR);
    FILE *fp = fopen(path, "r");
    CHECK(fp != NULL);
    if (!fp) return;

    can_frame_t f; env_sample_t s = {-1234, 8050, 100650};
    can_pack_env(&f, &s, 3, 9);
    double want_temp = -12.34, want_hum = 80.5, want_press = 1006.5;

    char line[256]; int seen = 0;
    while (fgets(line, sizeof line, fp)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        char name[32], id[16], sign[4], unit[8] = "";
        int start, len; double factor, offset;
        if (sscanf(line, "%31s %15s %d %d %3s %lf %lf %7s", name, id, &start, &len, sign, &factor, &offset, unit) < 7) continue;
        CHECK_EQ(strtol(id, NULL, 16), CAN_ID_ENV);
        double v = decode(&f, start, len, sign[0] == 's', factor, offset);
        if (!strcmp(name, "temp_c"))      { CHECK_NEAR(v, want_temp, 0.005); seen++; }
        if (!strcmp(name, "hum_pct"))     { CHECK_NEAR(v, want_hum, 0.005); seen++; }
        if (!strcmp(name, "press_hpa"))   { CHECK_NEAR(v, want_press, 0.05); seen++; }
        if (!strcmp(name, "alarm_state")) { CHECK_NEAR(v, 3, 0); seen++; }
        if (!strcmp(name, "fault_count")) { CHECK_NEAR(v, 9, 0); seen++; }
    }
    fclose(fp);
    CHECK_EQ(seen, 5);
}

int main(void) {
    RUN(test_pack_layout);
    RUN(test_round_trip);
    RUN(test_fault_counter_saturates);
    RUN(test_unpack_rejects_other_frames);
    RUN(test_candump_format);
    RUN(test_contract_matches_the_packing);
    return TEST_REPORT();
}
