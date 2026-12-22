#ifndef OS_HOST_H
#define OS_HOST_H
#ifdef __cplusplus
extern "C" {
#endif
/* Simulated time runs `speed` times faster than the wall clock (default 1). */
void os_host_set_speed(double speed);
double os_host_speed(void);
#ifdef __cplusplus
}
#endif
#endif
