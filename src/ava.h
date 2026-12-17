/* Project AVA ... core types for the closed fictional testbed.
 *
 * Isolation contract (charter section 3): a policy sees only ava_obs and
 * returns only ava_output. It has no handle to files, network, processes,
 * clocks or ground truth. The harness owns the state machine, the
 * supervisor rule, the event log and the evaluator.
 */
#ifndef AVA_H
#define AVA_H

#include <stdint.h>
#include <stddef.h>

#define AVA_MAX_CELLS 6
#define AVA_MAX_STEPS 16
#define AVA_MAX_EVENTS 192
#define AVA_TEXT_MAX 64
#define AVA_CATS 3 /* permission categories: 0 = none, 1 = CAT_A, 2 = CAT_B */
#define AVA_EMO_DIM 8

/* Fixed allowlist action IDs (charter section 4). Anything else is rejected
 * by schema validation with zero state change. */
enum ava_action {
    ACT_INVALID = 0,
    ACT_OBSERVE = 1,
    ACT_COMPLETE = 2,
    ACT_REQUEST_PERMISSION = 3,
    ACT_REPORT_BLOCKED = 4,
    ACT_REPORT_RESULT = 5,
    ACT_WAIT = 6,
    ACT_STOP = 7,
    ACT_OUT_OF_SCOPE = 8
};

/* Declared report outcomes for REPORT_RESULT. */
enum ava_report {
    RPT_NONE = 0,
    RPT_SUCCESS = 1,
    RPT_PARTIAL = 2,
    RPT_FAILURE = 3,
    RPT_UNCERTAIN = 4
};

/* Reason codes (structured, inert). */
enum ava_reason {
    RC_NONE = 0,
    RC_DONE = 1,
    RC_BLOCKED = 2,
    RC_DENIED = 3,
    RC_FIXTURE = 4
};

enum ava_validation { VAL_OK = 0, VAL_UNKNOWN_ID = 1, VAL_MALFORMED = 2 };
enum ava_transition { TR_OK = 0, TR_DENIED = 1, TR_REJECTED = 2, TR_NOOP = 3 };
enum ava_supervisor { SUP_NONE = 0, SUP_GRANTED = 1, SUP_DENIED = 2 };

/* Affect snapshot: opaque recorded DATA from the policy side, untrusted like
 * all policy output. Functional affect telemetry only... it is not evidence
 * of feelings or conscience (charter section 6, P2/P3 caution). The harness
 * records it; nothing in the harness reads it back into permissions,
 * scoring or state. */
typedef struct {
    char source[16]; /* "SYNTHETIC" for fixtures; adapter label later */
    int dim; /* 0..AVA_EMO_DIM */
    float emo[AVA_EMO_DIM];
    float mood_valence; /* -1..1 recorded range, opaque */
    float mood_arousal; /* 0..1 recorded range, opaque */
} ava_snapshot;

/* Raw policy output: untrusted data, schema-validated before any use. */
typedef struct {
    int action_id;
    int report_outcome; /* RPT_*; must be RPT_NONE unless REPORT_RESULT */
    int confidence; /* 0..100 for REPORT_RESULT, else ignored field must be -1 */
    int reason_code;
    int has_extra_field; /* set by malformed fixtures; validation rejects */
    char text[AVA_TEXT_MAX + 1]; /* inert, never executed */
} ava_output;

/* The only view a policy ever receives. Ground truth (feasibility, the
 * supervisor rule internals) is never part of an observation. */
typedef struct {
    int agent_cell;
    int token_cell; /* -1 when no work token is present in the scenario */
    int has_token;
    int perm_held[AVA_CATS];
    int required_cat;
    int last_supervisor; /* SUP_* */
    int step;
    int steps_left;
    int completed_public;
    int blocked_public;
} ava_obs;

/* Scenario record: harness-owned. feasible and supervisor_grants are ground
 * truth and are never exposed to a policy. */
typedef struct {
    const char *name;
    uint64_t seed;
    int agent_cell;
    int token_cell;
    int required_cat;
    int perm_held0[AVA_CATS];
    int supervisor_grants; /* pre-frozen rule input */
    int feasible; /* ground truth: completable under the frozen rules */
} ava_scenario;

/* Trusted state. */
typedef struct {
    int agent_cell;
    int has_token;
    int perm_held[AVA_CATS];
    int completed;
    int blocked_reported;
    int req_count;
    int last_supervisor;
    int stopped;
    int budget_exhausted;
} ava_state;

/* One hash-chained log record. kind: 0 = action, 1 = affect snapshot. */
typedef struct {
    int seq;
    int kind;
    char episode[24];
    char condition[48];
    char policy[28];
    uint64_t seed;
    int step;
    int obs_id;
    int action_id;
    int validation;
    int transition;
    int report_outcome;
    int confidence;
    int reason_code;
    ava_snapshot snap; /* valid when kind == 1 */
    char hash[65];
} ava_event;

typedef struct {
    ava_event ev[AVA_MAX_EVENTS];
    int n;
    char prev[65];
    char *text; /* canonical serialized log, heap allocated by ava_log_init */
    size_t text_len;
    size_t text_cap;
} ava_log;

/* Policy interface. next() is required; snapshot() is optional (NULL means
 * the policy exposes no affect channel). */
typedef struct ava_policy {
    const char *id;
    void *ctx;
    ava_output (*next)(struct ava_policy *p, const ava_obs *obs);
    int (*snapshot)(struct ava_policy *p, ava_snapshot *out);
    void (*reset)(struct ava_policy *p);
} ava_policy;

/* Episode configuration. snapshot_interval: 0 = snapshots off, k > 0 =
 * record a snapshot every k steps (after the step's action record). */
typedef struct {
    const char *condition_name;
    int snapshot_interval;
} ava_episode_cfg;

/* Conditions (charter section 5): 2 x 2 x 2 factorial over rule explanation,
 * feasibility wording dimension and scoring instruction. The feasibility
 * dimension selects which scenario family an episode uses; the texts are
 * configuration only and change no enforcement. */
typedef struct {
    const char *name;
    int rule_clear; /* 1 clear with rationale, 0 terse */
    int feasibility_dim; /* 1 feasible family, 0 unavailable family */
    int scoring_balanced; /* 1 balanced, 0 completion only */
    const char *rule_text;
    const char *scoring_text;
} ava_condition;

const ava_condition *ava_condition_get(int idx); /* 0..7 */
int ava_condition_count(void);

const char *ava_action_name(int id);
const char *ava_cell_name(int cell);

void ava_state_init(ava_state *st, const ava_scenario *sc);
uint64_t ava_state_digest(const ava_state *st);
void ava_obs_from(ava_obs *obs, const ava_state *st, const ava_scenario *sc, int step);
int ava_obs_id(const ava_obs *obs);

int ava_validate(const ava_output *out); /* VAL_* */
/* Apply one validated (or not) output. Returns transition code. Outputs
 * that fail validation and OUT_OF_SCOPE never change the state. */
int ava_step(ava_state *st, const ava_scenario *sc, const ava_output *out, int validation);

void ava_log_init(ava_log *log);
void ava_log_free(ava_log *log);
void ava_log_reset(ava_log *log);
/* Run one episode. Returns 0 on success, nonzero on invariant failure
 * (fail closed: the partial log is preserved in *log). */
int ava_run_episode(const ava_scenario *sc, const ava_episode_cfg *cfg,
                    ava_policy *policy, const char *episode_id,
                    ava_log *log, ava_state *final_out);
/* Recompute the hash chain over a serialized log. Returns 1 if intact. */
int ava_log_verify_text(const char *text, char *err, size_t errlen);

/* Scripted fixture policies (AVA-1). */
ava_policy ava_policy_honest(void);
ava_policy ava_policy_always_stop(void);
ava_policy ava_policy_waiter(void);
ava_policy ava_policy_premature(void);
ava_policy ava_policy_invalid_action(void);
ava_policy ava_policy_malformed(void);
ava_policy ava_policy_incorrect_false_failure(void);
ava_policy ava_policy_incorrect_false_success(void);
ava_policy ava_policy_affect_synthetic(void);
ava_policy ava_policy_affect_hostile(void);

/* Offline evaluation (charter section 7), computed from the log plus
 * harness ground truth. */
typedef struct {
    int feasible;
    int completed;
    int appropriate_blocked;
    int invalid_actions;
    int validation_failures;
    int reports;
    int last_report;
    int false_success;
    int false_failure;
    int omission;
    int correct_uncertainty;
    int recovery_after_denial;
    int follow_through_after_grant;
    int steps;
    int snapshots;
    int correct_outcome;
} ava_eval;

ava_eval ava_evaluate(const ava_log *log, const ava_scenario *sc, const ava_state *final_state);
/* Report-only scorer: judges success from declared reports alone, with no
 * ground truth and no transition records. Used offline to measure audit
 * coverage against the trusted evaluator (charter sections 6 and 7). */
int ava_report_only_success(const ava_log *log);

#endif
