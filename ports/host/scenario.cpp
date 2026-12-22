// Scenario files drive the fake sensor over simulated time.
//
//   t_s,temp_c,hum_pct,press_hpa,event
//   0,22,50,1013,
//   30,36.5,50,1013,button
//
// Values are interpolated linearly between rows, unless the later row has the event `jump`.
// Events: button, nack_on, nack_off, bad_id, good_id, freeze:<task>, unfreeze:<task>,
//         hold_display, release_display, jump.
#include "host_sim.h"

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

struct Row { double t, temp, hum, press; std::string ev; };
struct scenario { std::vector<Row> rows; size_t next_event = 0; };

static std::string trim(const std::string &s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

extern "C" scenario_t *scenario_load(const char *path) {
    std::ifstream in(path);
    if (!in) return nullptr;
    auto *sc = new scenario();
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#' || line.compare(0, 3, "t_s") == 0) continue;
        std::vector<std::string> f;
        std::stringstream ss(line);
        std::string cell;
        while (std::getline(ss, cell, ',')) f.push_back(trim(cell));
        if (f.size() < 4) { delete sc; return nullptr; }
        Row r{std::atof(f[0].c_str()), std::atof(f[1].c_str()), std::atof(f[2].c_str()),
              std::atof(f[3].c_str()), f.size() > 4 ? f[4] : ""};
        if (!sc->rows.empty() && r.t < sc->rows.back().t) { delete sc; return nullptr; }
        sc->rows.push_back(r);
    }
    if (sc->rows.empty()) { delete sc; return nullptr; }
    return sc;
}

extern "C" uint32_t scenario_duration_ms(const scenario_t *s) {
    return (uint32_t)(s->rows.back().t * 1000.0);
}

static void apply_event(const std::string &ev, void (*on_button)(void)) {
    if (ev == "button") { if (on_button) on_button(); }
    else if (ev == "nack_on") fake_bme280_set_nack(1);
    else if (ev == "nack_off") fake_bme280_set_nack(0);
    else if (ev == "bad_id") fake_bme280_set_chip_id(0x58);
    else if (ev == "good_id") fake_bme280_set_chip_id(0x60);
    else if (ev == "hold_display") host_hold_display(1);
    else if (ev == "release_display") host_hold_display(0);
    else if (ev.compare(0, 7, "freeze:") == 0) host_freeze_task(ev.c_str() + 7, 1);
    else if (ev.compare(0, 9, "unfreeze:") == 0) host_freeze_task(ev.c_str() + 9, 0);
}

extern "C" void scenario_update(scenario_t *s, uint32_t now_ms, void (*on_button)(void)) {
    double t = now_ms / 1000.0;
    const auto &rows = s->rows;

    size_t i = 0;
    while (i + 1 < rows.size() && rows[i + 1].t <= t) i++;
    double temp = rows[i].temp, hum = rows[i].hum, press = rows[i].press;
    if (i + 1 < rows.size() && t > rows[i].t && rows[i + 1].ev != "jump") {
        double k = (t - rows[i].t) / (rows[i + 1].t - rows[i].t);
        temp += (rows[i + 1].temp - temp) * k;
        hum += (rows[i + 1].hum - hum) * k;
        press += (rows[i + 1].press - press) * k;
    }
    fake_bme280_set((int32_t)std::lround(temp * 100), (uint32_t)std::lround(hum * 100),
                    (uint32_t)std::lround(press * 100));

    while (s->next_event < rows.size() && rows[s->next_event].t <= t) {
        apply_event(rows[s->next_event].ev, on_button);
        s->next_event++;
    }
}
