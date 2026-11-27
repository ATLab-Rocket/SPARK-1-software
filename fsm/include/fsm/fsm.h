/* OWNER: Tingyu */
#ifndef FSM_H
#define FSM_H

#include "fsm/fsm_types.h"

void fsm_init(fsm_context_t *ctx);
void fsm_update(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);

#endif /* FSM_H */
