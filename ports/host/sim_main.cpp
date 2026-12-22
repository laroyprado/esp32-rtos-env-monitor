// sim_host: runs the real task code on the PC against a scenario file.
//
//   sim_host --scenario scenarios/heat_up.csv --speed 100 --out run.jsonl --candump run.log
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>

#include "app.h"
#include "host_sim.h"
#include "json_out.h"
#include "os_host.h"

static app_t g_app;
static void on_button(void) { app_button_pressed(&g_app); }

int main(int argc, char **argv) {
    const char *scenario_path = nullptr, *out_path = nullptr, *candump_path = nullptr;
    double speed = 100.0, tail_s = 3.0;

    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        auto next = [&]() -> const char * { return i + 1 < argc ? argv[++i] : nullptr; };
        if (a == "--scenario") scenario_path = next();
        else if (a == "--speed") speed = std::atof(next() ? argv[i] : "100");
        else if (a == "--out") out_path = next();
        else if (a == "--candump") candump_path = next();
        else if (a == "--tail") tail_s = std::atof(next() ? argv[i] : "3");
        else { std::fprintf(stderr, "unknown option %s\n", a.c_str()); return 2; }
    }
    if (!scenario_path) {
        std::fprintf(stderr, "usage: sim_host --scenario FILE [--speed N] [--out FILE] [--candump FILE] [--tail SECONDS]\n");
        return 2;
    }
    scenario_t *sc = scenario_load(scenario_path);
    if (!sc) { std::fprintf(stderr, "cannot read scenario %s\n", scenario_path); return 2; }

    FILE *out = out_path ? std::fopen(out_path, "w") : nullptr;
    if (out_path && !out) { std::fprintf(stderr, "cannot write %s\n", out_path); return 2; }
    if (out) host_set_log_file(out);
    FILE *cd = candump_path ? std::fopen(candump_path, "w") : nullptr;
    if (cd) host_set_candump(cd, "can0", 1700000000ull);

    os_host_set_speed(speed);
    scenario_update(sc, 0, on_button);          // the sensor holds its first values from the start
    app_init(&g_app);
    app_start(&g_app);

    uint32_t end_ms = scenario_duration_ms(sc) + (uint32_t)(tail_s * 1000);
    while (os_now_ms() < end_ms) {
        scenario_update(sc, os_now_ms(), on_button);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    char detail[64], line[160];
    std::snprintf(detail, sizeof detail, "reset_requested=%d wdt_feeds=%u",
                  host_reset_requested(), (unsigned)host_wdt_feeds());
    json_format_event(line, sizeof line, os_now_ms() / 1000, "sim_end", detail);
    hal_log_line(line);

    if (out) std::fclose(out);
    if (cd) std::fclose(cd);
    std::fflush(stdout);
    std::_Exit(0);                              // the tasks are endless loops
}
