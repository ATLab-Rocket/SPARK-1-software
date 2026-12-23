/* OWNER: Tingyu */
#ifndef FSM_CONFIG_H
#define FSM_CONFIG_H

/*
 * Configuration parameters from docs/fsm_spec.md Section 7
 * (sourced from ATLab SPARK-1 presentation p.2, p.9, p.10, p.14, p.16).
 * All flight thresholds MUST live here; do not put magic numbers in handlers.
 */

/* Given / decided values [給定 / 已定案] from docs/fsm_spec.md Section 7 */
#define ASCENT_ACC_THRESH_MG      3000    /* 3 g (mg) */
#define ASCENT_ALT_THRESH_CM      5000    /* 50 m (cm) */
#define ASCENT_DEBOUNCE_SAMPLES   7U      /* 7 consecutive samples (decided) */
#define BURNOUT_DEBOUNCE_SAMPLES  5U      /* 5 consecutive samples with d(acc)/dt < 0 */
#define BURNOUT_FLIGHT_TIME_MS    7600U   /* 7.6 s since liftoff (ms) */
#define APOGEE_ALT_CM             310000  /* 3100 m (cm) */
#define APOGEE_VEL_THRESH_CMPS    2500    /* 25 m/s (cm/s) */
#define APOGEE_FLIGHT_TIME_MS     26100U  /* 26.1 s since liftoff (ms) */
#define MAIN_DEPLOY_ALT_CM        30000   /* 300 m (cm) */

/*
 * TODO(spec): The parameters below are still [TBD] pending water-surface sensor
 * simulation tests. Conservative compile-only placeholders (0) are used here so
 * no flight thresholds are invented. See docs/SPEC_QUESTIONS.md (Q7).
 */
#define LANDING_STILL_MS          0U      /* TODO(spec): [TBD] landing stillness duration (ms) */
#define LANDING_VEL_THRESH_CMPS   0       /* TODO(spec): [TBD] landing vel threshold (cm/s); main-chute v = 7.48 m/s */

#endif /* FSM_CONFIG_H */
