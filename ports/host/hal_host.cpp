// The rest of hal.h on the host: outputs are recorded or printed, faults can be injected.
#include "hal.h"
#include "host_sim.h"
#include "os.h"
#include "can_frame.h"

#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>

namespace {
std::mutex g_out;                   // keeps lines from different tasks apart
FILE *g_log = nullptr;
FILE *g_candump = nullptr;
std::string g_iface = "can0";
uint64_t g_epoch = 1700000000;

std::atomic<int> g_led{0}, g_buzzer{0}, g_reset{0};
std::atomic<uint32_t> g_draws{0}, g_feeds{0};
std::atomic<bool> g_hold_display{false};
std::string g_reset_reason;

std::mutex g_freeze_m;
std::string g_frozen[8];
}  // namespace

extern "C" void host_set_log_file(FILE *f) { std::lock_guard<std::mutex> lk(g_out); g_log = f; }
extern "C" void host_set_candump(FILE *f, const char *iface, uint64_t epoch_s) {
    std::lock_guard<std::mutex> lk(g_out);
    g_candump = f; g_iface = iface; g_epoch = epoch_s;
}
extern "C" int host_led(void) { return g_led; }
extern "C" int host_buzzer(void) { return g_buzzer; }
extern "C" uint32_t host_display_draws(void) { return g_draws; }
extern "C" int host_reset_requested(void) { return g_reset; }
extern "C" const char *host_reset_reason(void) { return g_reset_reason.c_str(); }
extern "C" uint32_t host_wdt_feeds(void) { return g_feeds; }

extern "C" void hal_led_set(int on) { g_led = on; }
extern "C" void hal_buzzer_set(int on) { g_buzzer = on; }

extern "C" void hal_display_draw(const char *, const char *, const char *) {
    os_delay_ms(20);                                   // a real OLED refresh takes a while
    while (g_hold_display) os_delay_ms(50);            // fault injection: bus stays busy
    g_draws++;
}
extern "C" void host_hold_display(int on) { g_hold_display = on != 0; }

extern "C" void hal_log_line(const char *line) {
    std::lock_guard<std::mutex> lk(g_out);
    std::fprintf(g_log ? g_log : stdout, "%s\n", line);
}

extern "C" void hal_can_send(uint32_t id, const uint8_t *data, uint8_t len, uint32_t t_ms) {
    std::lock_guard<std::mutex> lk(g_out);
    if (!g_candump) return;
    can_frame_t f;
    f.id = id; f.len = len;
    std::memcpy(f.data, data, len);
    char line[96];
    if (can_format_candump(line, sizeof line, g_epoch * 1000000ull + (uint64_t)t_ms * 1000ull, g_iface.c_str(), &f))
        std::fprintf(g_candump, "%s\n", line);
}

extern "C" void host_freeze_task(const char *name, int on) {
    std::lock_guard<std::mutex> lk(g_freeze_m);
    for (auto &s : g_frozen) if (on ? s.empty() : s == name) { s = on ? name : ""; if (on) break; }
}

extern "C" void hal_fault_point(const char *task_name) {
    for (;;) {
        bool frozen = false;
        {
            std::lock_guard<std::mutex> lk(g_freeze_m);
            for (auto &s : g_frozen) if (s == task_name) frozen = true;
        }
        if (!frozen) return;
        os_delay_ms(50);
    }
}

extern "C" void hal_wdt_feed(void) { g_feeds++; }
extern "C" void hal_wdt_expect_reset(const char *reason) { g_reset_reason = reason; g_reset = 1; }
