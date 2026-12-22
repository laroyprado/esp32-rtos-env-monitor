// A BME280 that lives on the fake I2C bus. It answers the same registers as the real chip,
// building the raw ADC words from physical values by inverting the compensation formulas.
#include "hal.h"
#include "host_sim.h"
#include "bme280_regs.h"

#include <atomic>
#include <cstring>
#include <mutex>

namespace {
std::mutex g_m;
int32_t  g_temp = 2000;
uint32_t g_hum = 5000, g_press = 101300;
bool g_nack = false;
uint8_t g_id = BME280_CHIP_ID;

// Same values as the unit tests of the compensation.
bme280_calib_t calib() {
    bme280_calib_t c{};
    c.T1 = 27504; c.T2 = 26435; c.T3 = -1000;
    c.P1 = 36477; c.P2 = -10685; c.P3 = 3024; c.P4 = 2855; c.P5 = 140;
    c.P6 = -7; c.P7 = 15500; c.P8 = -14600; c.P9 = 6000;
    c.H1 = 75; c.H2 = 362; c.H3 = 0; c.H4 = 317; c.H5 = 50; c.H6 = 30;
    return c;
}

void put16(uint8_t *p, int v) { p[0] = (uint8_t)(v & 0xFF); p[1] = (uint8_t)((v >> 8) & 0xFF); }

void calib_regs(uint8_t a[BME280_CALIB_A_LEN], uint8_t b[BME280_CALIB_B_LEN]) {
    bme280_calib_t c = calib();
    std::memset(a, 0, BME280_CALIB_A_LEN);
    std::memset(b, 0, BME280_CALIB_B_LEN);
    put16(a + 0, c.T1); put16(a + 2, c.T2); put16(a + 4, c.T3);
    put16(a + 6, c.P1); put16(a + 8, c.P2); put16(a + 10, c.P3); put16(a + 12, c.P4);
    put16(a + 14, c.P5); put16(a + 16, c.P6); put16(a + 18, c.P7); put16(a + 20, c.P8); put16(a + 22, c.P9);
    a[25] = c.H1;
    put16(b + 0, c.H2);
    b[2] = c.H3;
    b[3] = (uint8_t)(c.H4 >> 4);
    b[4] = (uint8_t)(((c.H5 & 0x0F) << 4) | (c.H4 & 0x0F));
    b[5] = (uint8_t)(c.H5 >> 4);
    b[6] = (uint8_t)c.H6;
}

// Find the ADC word in [0, hi] whose compensated value is closest to `target`.
// `rising` says whether the compensated value grows with the ADC word.
template <typename F>
int32_t invert(F value_of, double target, int32_t hi, bool rising) {
    int32_t lo = 0, up = hi;
    while (lo < up) {
        int32_t mid = lo + (up - lo) / 2;
        bool below = rising ? value_of(mid) < target : value_of(mid) > target;
        if (below) lo = mid + 1; else up = mid;
    }
    return lo;
}

void burst(uint8_t out[BME280_DATA_LEN]) {
    bme280_calib_t c = calib();
    int32_t tf = 0;
    int32_t adc_t = invert([&](int32_t a) { int32_t f; return (double)bme280_comp_temp(&c, a, &f); },
                           (double)g_temp, 0xFFFFF, true);
    bme280_comp_temp(&c, adc_t, &tf);
    int32_t adc_p = invert([&](int32_t a) { return bme280_comp_press(&c, a, tf) / 256.0; },
                           (double)g_press, 0xFFFFF, false);
    int32_t adc_h = invert([&](int32_t a) { return bme280_comp_hum(&c, a, tf) * 100.0 / 1024.0; },
                           (double)g_hum, 0xFFFF, true);
    out[0] = (uint8_t)(adc_p >> 12); out[1] = (uint8_t)(adc_p >> 4); out[2] = (uint8_t)((adc_p & 0x0F) << 4);
    out[3] = (uint8_t)(adc_t >> 12); out[4] = (uint8_t)(adc_t >> 4); out[5] = (uint8_t)((adc_t & 0x0F) << 4);
    out[6] = (uint8_t)(adc_h >> 8);  out[7] = (uint8_t)adc_h;
}
}  // namespace

extern "C" void fake_bme280_set(int32_t t, uint32_t h, uint32_t p) {
    std::lock_guard<std::mutex> lk(g_m); g_temp = t; g_hum = h; g_press = p;
}
extern "C" void fake_bme280_set_nack(int on) { std::lock_guard<std::mutex> lk(g_m); g_nack = on != 0; }
extern "C" void fake_bme280_set_chip_id(uint8_t id) { std::lock_guard<std::mutex> lk(g_m); g_id = id; }

extern "C" int hal_i2c_read(uint8_t addr, uint8_t reg, uint8_t *buf, size_t len) {
    std::lock_guard<std::mutex> lk(g_m);
    if (g_nack) return -1;
    if (addr == 0x3C) { std::memset(buf, 0, len); return 0; }      // the display just answers
    if (addr != BME280_ADDR_SDO_GND) return -1;

    uint8_t a[BME280_CALIB_A_LEN], b[BME280_CALIB_B_LEN], d[BME280_DATA_LEN];
    if (reg == BME280_REG_ID && len == 1) { buf[0] = g_id; return 0; }
    if (reg == BME280_REG_CALIB_A && len <= sizeof a) { calib_regs(a, b); std::memcpy(buf, a, len); return 0; }
    if (reg == BME280_REG_CALIB_B && len <= sizeof b) { calib_regs(a, b); std::memcpy(buf, b, len); return 0; }
    if (reg == BME280_REG_DATA && len <= sizeof d) { burst(d); std::memcpy(buf, d, len); return 0; }
    return -2;
}

extern "C" int hal_i2c_write(uint8_t addr, uint8_t, uint8_t) {
    std::lock_guard<std::mutex> lk(g_m);
    if (g_nack) return -1;
    return (addr == BME280_ADDR_SDO_GND || addr == 0x3C) ? 0 : -1;
}
