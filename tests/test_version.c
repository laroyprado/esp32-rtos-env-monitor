#include <string.h>
#include "minitest.h"
#include "version.h"

int main(void) {
    CHECK(strlen(env_monitor_version()) > 0);
    return TEST_REPORT();
}
