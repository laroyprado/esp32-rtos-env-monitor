#ifndef CAN_FRAME_H
#define CAN_FRAME_H
#include <stddef.h>
#include <stdint.h>
#include "env_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CAN_ID_ENV 0x200

typedef struct {
    uint32_t id;
    uint8_t  len;
    uint8_t  data[8];
} can_frame_t;

/* Layout is described in contract/PROTOCOL.md. `faults` saturates at 255. */
void can_pack_env(can_frame_t *f, const env_sample_t *s, uint8_t alarm_state, uint32_t faults);
int  can_unpack_env(const can_frame_t *f, env_sample_t *s, uint8_t *alarm_state, uint8_t *faults);

/* "(1700000001.250000) can0 200#D309..." for `cangw --replay`. Returns the length, 0 if too small. */
size_t can_format_candump(char *buf, size_t cap, uint64_t t_us, const char *iface, const can_frame_t *f);

#ifdef __cplusplus
}
#endif

#endif
