/* OWNER: Tingyu */
#include "fsm/fsm_util.h"

#include <stddef.h>

bool fsm_debounce_update(fsm_debounce_t *d, bool condition, uint16_t required_samples)
{
    if (d == NULL) {
        return false;
    }

    if (!condition || (required_samples == 0U)) {
        d->count = 0U;
        return false;
    }

    if (d->count < required_samples) {
        d->count++;
    }

    return (d->count >= required_samples);
}

void fsm_debounce_reset(fsm_debounce_t *d)
{
    if (d == NULL) {
        return;
    }

    d->count = 0U;
}
