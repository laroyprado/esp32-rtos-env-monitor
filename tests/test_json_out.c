#include <string.h>
#include "minitest.h"
#include "json_out.h"

static void test_sample_line(void) {
    char b[160]; env_sample_t s = {2463, 5120, 101340};
    size_t n = json_format_sample(b, sizeof b, 3721, &s, "normal", 0);
    CHECK(n > 0);
    CHECK_STR(b, "{\"t\":3721,\"temp_c\":24.63,\"hum_pct\":51.2,\"press_hpa\":1013.4,\"state\":\"normal\",\"faults\":0}");
    CHECK_EQ(n, strlen(b));
}

static void test_negative_temperature(void) {
    char b[160]; env_sample_t s = {-5, 5000, 100000};
    json_format_sample(b, sizeof b, 1, &s, "normal", 2);
    CHECK(strstr(b, "\"temp_c\":-0.05,") != NULL);
    s.temp_c100 = -1234;
    json_format_sample(b, sizeof b, 1, &s, "normal", 2);
    CHECK(strstr(b, "\"temp_c\":-12.34,") != NULL);
}

static void test_rounding_of_humidity_and_pressure(void) {
    char b[160]; env_sample_t s = {2000, 5149, 101349};
    json_format_sample(b, sizeof b, 1, &s, "warn", 0);
    CHECK(strstr(b, "\"hum_pct\":51.5,") != NULL);
    CHECK(strstr(b, "\"press_hpa\":1013.5,") != NULL);
}

static void test_buffer_too_small(void) {
    char b[20]; env_sample_t s = {2463, 5120, 101340};
    CHECK_EQ(json_format_sample(b, sizeof b, 1, &s, "normal", 0), 0);
}

static void test_event_lines(void) {
    char b[100];
    json_format_event(b, sizeof b, 3723, "task_stalled", "display_task");
    CHECK_STR(b, "{\"t\":3723,\"event\":\"task_stalled\",\"detail\":\"display_task\"}");
    json_format_event(b, sizeof b, 5, "boot", NULL);
    CHECK_STR(b, "{\"t\":5,\"event\":\"boot\"}");
}

static void test_event_text_is_escaped(void) {
    char b[100];
    json_format_event(b, sizeof b, 1, "x", "a\"b\\c");
    CHECK_STR(b, "{\"t\":1,\"event\":\"x\",\"detail\":\"a\\\"b\\\\c\"}");
}

int main(void) {
    RUN(test_sample_line);
    RUN(test_negative_temperature);
    RUN(test_rounding_of_humidity_and_pressure);
    RUN(test_buffer_too_small);
    RUN(test_event_lines);
    RUN(test_event_text_is_escaped);
    return TEST_REPORT();
}
