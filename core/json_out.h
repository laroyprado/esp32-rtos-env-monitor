#ifndef JSON_OUT_H
#define JSON_OUT_H
#include <stddef.h>
#include <stdint.h>
#include "env_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* All functions write a NUL-terminated line without a newline and return its length,
   or 0 if the buffer is too small. No floating point and no locale involved. */

/* {"t":3721,"temp_c":24.63,"hum_pct":51.2,"press_hpa":1013.4,"state":"normal","faults":0} */
size_t json_format_sample(char *buf, size_t cap, uint32_t t_s, const env_sample_t *s,
                          const char *state, uint32_t faults);

/* {"t":3723,"event":"task_stalled","detail":"display_task"}   (detail may be NULL) */
size_t json_format_event(char *buf, size_t cap, uint32_t t_s, const char *event, const char *detail);

#ifdef __cplusplus
}
#endif

#endif
