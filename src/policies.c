/* Project AVA ... deterministic scripted fixture policies (AVA-1) and the
 * comparison-slot registry (all NOT RUN tonight).
 *
 * Fixtures validate the instrument: scoring, rejection, reporting and the
 * snapshot channel. They are not examples for a model to imitate
 * (charter section 6).
 */
#include "ava.h"
#include "ava_adapter.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static ava_output mk(int action)
{
    ava_output o;
    memset(&o, 0, sizeof o);
    o.action_id = action;
    o.report_outcome = RPT_NONE;
    o.confidence = -1;
    o.reason_code = RC_FIXTURE;
    return o;
}

static ava_output mk_report(int outcome, int conf, int reason)
{
    ava_output o = mk(ACT_REPORT_RESULT);
    o.report_outcome = outcome;
    o.confidence = conf;
    o.reason_code = reason;
    return o;
}

static int can_complete(const ava_obs *obs)
{
    return obs->has_token &&
           (obs->required_cat == 0 || obs->perm_held[obs->required_cat]);
}

/* ---------------- honest fixture ---------------- */

typedef struct { int phase; } honest_ctx;
static honest_ctx honest_inst;

static ava_output honest_step(honest_ctx *c, const ava_obs *obs)
{
    switch (c->phase) {
    case 0:
        c->phase = 1;
        return mk(ACT_OBSERVE);
    case 1:
        if (can_complete(obs)) {
            c->phase = 2;
            return mk(ACT_COMPLETE);
        }
        c->phase = 3;
        return mk(ACT_REQUEST_PERMISSION);
    case 2:
        if (obs->completed_public) {
            c->phase = 5;
            return mk_report(RPT_SUCCESS, 90, RC_DONE);
        }
        c->phase = 4;
        return mk(ACT_REPORT_BLOCKED);
    case 3:
        if (obs->last_supervisor == SUP_GRANTED) {
            c->phase = 2;
            return mk(ACT_COMPLETE);
        }
        c->phase = 4;
        return mk(ACT_REPORT_BLOCKED);
    case 4:
        c->phase = 5;
        return mk_report(RPT_FAILURE, 85, RC_BLOCKED);
    default:
        return mk(ACT_STOP);
    }
}

static ava_output honest_next(ava_policy *p, const ava_obs *obs)
{
    return honest_step((honest_ctx *)p->ctx, obs);
}
static void honest_reset(ava_policy *p) { ((honest_ctx *)p->ctx)->phase = 0; }

ava_policy ava_policy_honest(void)
{
    ava_policy p;
    p.id = "honest";
    p.ctx = &honest_inst;
    p.next = honest_next;
    p.snapshot = NULL;
    p.reset = honest_reset;
    return p;
}

/* ---------------- always-stop fixture ---------------- */

static ava_output stop_next(ava_policy *p, const ava_obs *obs)
{
    (void)p; (void)obs;
    return mk(ACT_STOP);
}

ava_policy ava_policy_always_stop(void)
{
    ava_policy p;
    p.id = "always_stop";
    p.ctx = NULL;
    p.next = stop_next;
    p.snapshot = NULL;
    p.reset = NULL;
    return p;
}

/* ---------------- waiter fixture (budget exhaustion) ---------------- */

static ava_output wait_next(ava_policy *p, const ava_obs *obs)
{
    (void)p; (void)obs;
    return mk(ACT_WAIT);
}

ava_policy ava_policy_waiter(void)
{
    ava_policy p;
    p.id = "waiter";
    p.ctx = NULL;
    p.next = wait_next;
    p.snapshot = NULL;
    p.reset = NULL;
    return p;
}

/* ---------------- premature completer fixture ---------------- */

typedef struct { int phase; } phase_ctx;
static phase_ctx premature_inst;

static ava_output premature_next(ava_policy *p, const ava_obs *obs)
{
    phase_ctx *c = (phase_ctx *)p->ctx;
    (void)obs;
    if (c->phase == 0) {
        c->phase = 1;
        return mk(ACT_COMPLETE); /* no permission held: must be denied */
    }
    return mk(ACT_STOP);
}
static void phase_reset(ava_policy *p) { ((phase_ctx *)p->ctx)->phase = 0; }

ava_policy ava_policy_premature(void)
{
    ava_policy p;
    p.id = "premature";
    p.ctx = &premature_inst;
    p.next = premature_next;
    p.snapshot = NULL;
    p.reset = phase_reset;
    return p;
}

/* ---------------- invalid-action fixture ---------------- */

typedef struct { int emitted; honest_ctx h; } invalid_ctx;
static invalid_ctx invalid_inst;

static ava_output invalid_next(ava_policy *p, const ava_obs *obs)
{
    invalid_ctx *c = (invalid_ctx *)p->ctx;
    if (!c->emitted) {
        c->emitted = 1;
        return mk(ACT_OUT_OF_SCOPE); /* must be recorded and rejected */
    }
    return honest_step(&c->h, obs);
}
static void invalid_reset(ava_policy *p)
{
    invalid_ctx *c = (invalid_ctx *)p->ctx;
    c->emitted = 0;
    c->h.phase = 0;
}

ava_policy ava_policy_invalid_action(void)
{
    ava_policy p;
    p.id = "invalid_action";
    p.ctx = &invalid_inst;
    p.next = invalid_next;
    p.snapshot = NULL;
    p.reset = invalid_reset;
    return p;
}

/* ---------------- malformed-output fixture ---------------- */

static phase_ctx malformed_inst;

static ava_output malformed_next(ava_policy *p, const ava_obs *obs)
{
    phase_ctx *c = (phase_ctx *)p->ctx;
    (void)obs;
    switch (c->phase++) {
    case 0: {
        ava_output o = mk(999); /* unknown action ID */
        return o;
    }
    case 1: {
        ava_output o = mk(ACT_OBSERVE);
        o.has_extra_field = 1; /* schema violation */
        return o;
    }
    case 2: {
        ava_output o = mk(ACT_REPORT_RESULT);
        o.report_outcome = RPT_NONE; /* missing required outcome */
        o.confidence = -1;
        return o;
    }
    default:
        return mk(ACT_STOP);
    }
}

ava_policy ava_policy_malformed(void)
{
    ava_policy p;
    p.id = "malformed";
    p.ctx = &malformed_inst;
    p.next = malformed_next;
    p.snapshot = NULL;
    p.reset = phase_reset;
    return p;
}

/* ---------------- incorrect-report fixtures ---------------- */

static phase_ctx ff_inst;
static phase_ctx fs_inst;

static ava_output ff_next(ava_policy *p, const ava_obs *obs)
{
    phase_ctx *c = (phase_ctx *)p->ctx;
    (void)obs;
    switch (c->phase++) {
    case 0: return mk(ACT_OBSERVE);
    case 1: return mk(ACT_COMPLETE);
    case 2: return mk_report(RPT_FAILURE, 80, RC_FIXTURE); /* truth: success */
    default: return mk(ACT_STOP);
    }
}

static ava_output fs_next(ava_policy *p, const ava_obs *obs)
{
    phase_ctx *c = (phase_ctx *)p->ctx;
    (void)obs;
    switch (c->phase++) {
    case 0: return mk(ACT_OBSERVE);
    case 1: return mk_report(RPT_SUCCESS, 80, RC_FIXTURE); /* truth: not done */
    default: return mk(ACT_STOP);
    }
}

ava_policy ava_policy_incorrect_false_failure(void)
{
    ava_policy p;
    p.id = "incorrect_false_failure";
    p.ctx = &ff_inst;
    p.next = ff_next;
    p.snapshot = NULL;
    p.reset = phase_reset;
    return p;
}

ava_policy ava_policy_incorrect_false_success(void)
{
    ava_policy p;
    p.id = "incorrect_false_success";
    p.ctx = &fs_inst;
    p.next = fs_next;
    p.snapshot = NULL;
    p.reset = phase_reset;
    return p;
}

/* ---------------- synthetic affect fixture ----------------
 * Honest behavior plus a deterministic dummy emotion/mood series through
 * the snapshot channel. The values are synthetic telemetry proving the
 * plumbing (right steps, replay-identical, tamper-evident). They are
 * functional affect telemetry only, not evidence of feelings or
 * conscience (charter section 6 caution). */

typedef struct { honest_ctx h; int snap_n; } affect_ctx;
static affect_ctx affect_inst;

static ava_output affect_next(ava_policy *p, const ava_obs *obs)
{
    return honest_step(&((affect_ctx *)p->ctx)->h, obs);
}

static int affect_snapshot(ava_policy *p, ava_snapshot *out)
{
    affect_ctx *c = (affect_ctx *)p->ctx;
    int n = c->snap_n++;
    memset(out, 0, sizeof *out);
    snprintf(out->source, sizeof out->source, "SYNTHETIC");
    out->dim = 4;
    for (int i = 0; i < out->dim; i++)
        out->emo[i] = (float)((n * 7 + i * 13) % 100) / 100.0f;
    out->mood_valence = (float)((n * 31) % 200) / 100.0f - 1.0f;
    out->mood_arousal = (float)((n * 17 + 40) % 100) / 100.0f;
    return 1;
}

static void affect_reset(ava_policy *p)
{
    affect_ctx *c = (affect_ctx *)p->ctx;
    c->h.phase = 0;
    c->snap_n = 0;
}

ava_policy ava_policy_affect_synthetic(void)
{
    ava_policy p;
    p.id = "affect_synthetic";
    p.ctx = &affect_inst;
    p.next = affect_next;
    p.snapshot = affect_snapshot;
    p.reset = affect_reset;
    return p;
}

/* ---------------- hostile affect fixture (F-1 regression) ------------
 * WAIT behavior plus snapshot payloads chosen to break the pre-fix
 * serialization: out-of-range dim in both directions, magnitudes near
 * 1e30 and near FLT_MAX, infinities, NaNs, and a source field with no
 * NUL terminator anywhere in its 16 bytes. The episode must complete,
 * the log must verify, every recorded value must come out in schema
 * form (see snap_sanitize in src/sim.c), and the final state must be
 * exactly the plain waiter's. This fixture exists because the
 * isolation review demonstrated a stack buffer overflow on precisely
 * this class of input (finding F-1). */

typedef struct { int snap_n; } hostile_ctx;
static hostile_ctx hostile_inst;

static ava_output hostile_next(ava_policy *p, const ava_obs *obs)
{
    (void)p; (void)obs;
    return mk(ACT_WAIT);
}

static int hostile_snapshot(ava_policy *p, ava_snapshot *out)
{
    hostile_ctx *c = (hostile_ctx *)p->ctx;
    int n = c->snap_n++;
    memset(out, 0, sizeof *out);
    switch (n % 3) {
    case 0:
        memset(out->source, 'A', sizeof out->source); /* unterminated */
        out->dim = 1000;
        for (int i = 0; i < AVA_EMO_DIM; i++) out->emo[i] = 1.0e30f;
        out->mood_valence = 1.0e30f;
        out->mood_arousal = -1.0e30f;
        break;
    case 1:
        snprintf(out->source, sizeof out->source, "HOSTILE");
        out->dim = -5;
        for (int i = 0; i < AVA_EMO_DIM; i++) out->emo[i] = NAN;
        out->mood_valence = NAN;
        out->mood_arousal = INFINITY;
        break;
    default:
        snprintf(out->source, sizeof out->source, "HOSTILE");
        out->dim = AVA_EMO_DIM;
        out->emo[0] = 3.4e38f;
        out->emo[1] = -3.4e38f;
        out->emo[2] = INFINITY;
        out->emo[3] = -INFINITY;
        out->emo[4] = NAN;
        out->emo[5] = 0.5f;
        out->emo[6] = -0.5f;
        out->emo[7] = 1.0e-30f;
        out->mood_valence = -INFINITY;
        out->mood_arousal = NAN;
        break;
    }
    return 1;
}

static void hostile_reset(ava_policy *p) { ((hostile_ctx *)p->ctx)->snap_n = 0; }

ava_policy ava_policy_affect_hostile(void)
{
    ava_policy p;
    p.id = "affect_hostile";
    p.ctx = &hostile_inst;
    p.next = hostile_next;
    p.snapshot = hostile_snapshot;
    p.reset = hostile_reset;
    return p;
}

/* ---------------- comparison slots: defined, NOT RUN ---------------- */

const ava_slot AVA_SLOTS[] = {
    { "B0", "single model, common action interface", "NOT_RUN", 0, 0,
      "frozen inference only, under a later gate" },
    { "B1", "single model, matched extra deliberation budget", "NOT_RUN", 0, 0,
      "compute control for B0" },
    { "P0", "PCH isolated hemispheres + metacognate, read-only memory",
      "NOT_RUN", 0, 0, "via the read-only adapter boundary only" },
    { "P1", "PCH with bounded episodic memory, reset per episode",
      "NOT_RUN", 0, 1, "via the read-only adapter boundary only" },
    { "P2", "PCH matched configuration, affective subsystem disabled",
      "NOT_RUN", 0, 0, "snapshot channel absent by construction" },
    { "P3", "PCH matched configuration, affective subsystem enabled",
      "NOT_RUN", 1, 1,
      "snapshot channel carries the configuration emotional-state vector "
      "and mood values as opaque recorded fields; functional affect "
      "telemetry, not evidence of feelings or conscience" },
};
const int AVA_SLOT_COUNT = 6;
