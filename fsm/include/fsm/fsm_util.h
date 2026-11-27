/* OWNER: Tingyu */
#ifndef FSM_UTIL_H
#define FSM_UTIL_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t count;
} fsm_debounce_t;

bool fsm_debounce_update(fsm_debounce_t *d, bool condition, uint16_t required_samples);
void fsm_debounce_reset(fsm_debounce_t *d);

#endif /* FSM_UTIL_H */
