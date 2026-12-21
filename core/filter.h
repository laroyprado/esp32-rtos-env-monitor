#ifndef FILTER_H
#define FILTER_H
#include "env_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FILTER_MAX_WINDOW 16

/* Moving average over the last `window` samples (all three fields). */
typedef struct {
    env_sample_t buf[FILTER_MAX_WINDOW];
    int window;
    int count;   /* samples stored, up to window */
    int head;    /* next slot to write */
} avg_filter_t;

void filter_init(avg_filter_t *f, int window);
void filter_reset(avg_filter_t *f);
/* Add a sample and return the average of what is stored so far. */
env_sample_t filter_push(avg_filter_t *f, const env_sample_t *s);

#ifdef __cplusplus
}
#endif

#endif
