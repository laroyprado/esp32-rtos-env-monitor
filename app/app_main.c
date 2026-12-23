/* Creates the tasks. Used by the host simulation and, through ports/esp32/main/main.c, by the board. */
#include "app.h"

void app_start(app_t *a) {
    os_task_create("sensor_task",  app_sensor_task,  a, PRIO_SENSOR,  4096);
    os_task_create("process_task", app_process_task, a, PRIO_PROCESS, 4096);
    a->alarm_task = os_task_create("alarm_task", app_alarm_task, a, PRIO_ALARM, 4096);
    os_task_create("display_task", app_display_task, a, PRIO_DISPLAY, 4096);
    os_task_create("logger_task",  app_logger_task,  a, PRIO_LOGGER,  4096);
    os_task_create("supervisor_task", app_supervisor_task, a, PRIO_SUPERVISOR, 4096);
}

void app_button_pressed(app_t *a) {
    if (a->alarm_task) os_task_notify(a->alarm_task);     /* nothing else happens in the interrupt */
}
