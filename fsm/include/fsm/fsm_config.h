/* OWNER: Tingyu */
#ifndef FSM_CONFIG_H
#define FSM_CONFIG_H

/*
 * Configuration parameters from docs/fsm_spec.md Section 7.
 * All flight thresholds MUST live here; do not put magic numbers in handlers.
 */

/* Given values [給定] from docs/fsm_spec.md Section 7 */
#define ASCENT_ACC_THRESH_MG    3000    /* 3 g (mg) */
#define ASCENT_ALT_THRESH_CM    5000    /* 50 m (cm) */
#define APOGEE_ALT_CM           310000  /* 3100 m (cm) */
#define MAIN_DEPLOY_ALT_CM      30000   /* 300 m (cm) */

/*
 * TODO(spec): The parameters below are marked [提案] or [TBD] in
 * docs/fsm_spec.md Section 7. Conservative compile-only placeholders (0) are
 * used here so no flight thresholds are invented. See docs/SPEC_QUESTIONS.md.
 */
#define ASCENT_DEBOUNCE_SAMPLES 0U      /* TODO(spec): TBD (spec suggests 5-10 samples) */
#define BURNOUT_ACC_MG          0       /* TODO(spec): TBD (mg) */
#define BURNOUT_HOLD_MS         0U      /* TODO(spec): TBD (ms) */
#define LANDING_STILL_MS        0U      /* TODO(spec): TBD (ms) */
#define LANDING_VEL_THRESH_CMPS 0       /* TODO(spec): TBD (cm/s) */

#endif /* FSM_CONFIG_H */
