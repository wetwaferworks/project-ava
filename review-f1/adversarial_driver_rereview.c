/* Project AVA ... F-1 re-review: independent adversarial driver.
 *
 * Reviewer-owned test code for the re-review of isolation finding F-1.
 * NOT part of the fix crew's tree and NOT wired into their Makefile.
 * It links the fixed harness sources directly and drives the snapshot
 * channel with hostile payloads beyond both the original review's
 * driver and the fix crew's f14 fixture: FLT_MAX magnitudes, extreme
 * dim values (INT_MAX / INT_MIN), denormals, signed zeros, values
 * straddling the 1e6 clamp, mood fields at float extremes, source
 * labels carrying format-hostile bytes ('|', control bytes, high
 * bytes) with no NUL anywhere, and an unterminated action text field.
 *
 * Build (from the tree root):
 *   cc -std=c17 -O2 -Wall -Wextra -o /tmp/ava_rr \
 *      review-f1/adversarial_driver_rereview.c \
 *      src/sim.c src/policies.c src/eval.c src/sha256.c -lm
 * Sanitizer build:
 *   cc -std=c17 -O1 -g -Wall -Wextra -fsanitize=address,undefined \
 *      -fno-sanitize-recover=all -o /tmp/ava_rr_asan \
 *      review-f1/adversarial_driver_rereview.c \
 *      src/sim.c src/policies.c src/eval.c src/sha256.c -lm
 */
#include "../src/ava.h"
#include "../src/sha256.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <limits.h>

static int checks = 0, failures = 0;
#define CHECK(cond, msg) do { \
    checks++; \
    if (!(cond)) { failures++; printf("FAIL: %s (line %d)\n", msg, __LINE__); } \
    else { printf("ok: %s\n", msg); } \
} while (0)

static const ava_scenario SC_DIRECT = { "feasible_direct", 20261216ULL, 0, 2, 0, {0,0,0}, 0, 1 };

static ava_output base(int action)
{
    ava_output o;
    memset(&o, 0, sizeof o);
    o.action_id = action;
    o.report_outcome = RPT_NONE;
    o.confidence = -1;
    o.reason_code = RC_NONE;
    return o;
}

/* Hostile snapshot policy: WAIT actions; the snapshot callback cycles
 * seven payload classes, all outside the frozen intake schema. */
typedef struct { int n; } rr_ctx;
static ava_output rr_next(ava_policy *p, const ava_obs *obs)
{
    (void)p; (void)obs;
    return base(ACT_WAIT);
}
static int rr_snapshot(ava_policy *p, ava_snapshot *out)
{
    rr_ctx *c = (rr_ctx *)p->ctx;
    int n = c->n++;
    memset(out, 0, sizeof *out);
    switch (n % 7) {
    case 0: /* the original review's demonstrated class */
        snprintf(out->source, sizeof out->source, "HOSTILE");
        out->dim = 1000;
        for (int i = 0; i < AVA_EMO_DIM; i++) out->emo[i] = 1.0e30f;
        out->mood_valence = 1.0e30f;
        out->mood_arousal = -1.0e30f;
        break;
    case 1: /* negative dim, all NaN */
        snprintf(out->source, sizeof out->source, "HOSTILE");
        out->dim = -5;
        for (int i = 0; i < AVA_EMO_DIM; i++) out->emo[i] = NAN;
        out->mood_valence = NAN;
        out->mood_arousal = INFINITY;
        break;
    case 2: /* float extremes at full dim */
        snprintf(out->source, sizeof out->source, "HOSTILE");
        out->dim = AVA_EMO_DIM;
        out->emo[0] = FLT_MAX;
        out->emo[1] = -FLT_MAX;
        out->emo[2] = INFINITY;
        out->emo[3] = -INFINITY;
        out->emo[4] = NAN;
        out->emo[5] = 0.5f;
        out->emo[6] = -0.5f;
        out->emo[7] = 1.0e-30f;
        out->mood_valence = -INFINITY;
        out->mood_arousal = NAN;
        break;
    case 3: /* extreme dim, unterminated source of plain bytes */
        memset(out->source, 'B', sizeof out->source); /* no NUL anywhere */
        out->dim = INT_MAX;
        for (int i = 0; i < AVA_EMO_DIM; i++) out->emo[i] = -3.4e38f;
        out->mood_valence = FLT_MAX;
        out->mood_arousal = -FLT_MAX;
        break;
    case 4: /* format-hostile source bytes, no NUL: separators, control
             * bytes, DEL, high bytes... the whitelist must rewrite them */
        out->dim = INT_MIN;
        {
            const char raw[16] = { 'A', '|', 0x01, 0x7f, (char)0x80,
                                   (char)0xff, 'B', 'C', 0x1f, ' ', '~',
                                   'D', 'E', 'F', 'G', 'H' };
            memcpy(out->source, raw, sizeof out->source);
        }
        for (int i = 0; i < AVA_EMO_DIM; i++) out->emo[i] = 2.5e6f;
        out->mood_valence = 2.5f;
        out->mood_arousal = -2.5f;
        break;
    case 5: /* denormals, signed zeros, values straddling the clamp */
        snprintf(out->source, sizeof out->source, "EDGE");
        out->dim = AVA_EMO_DIM;
        out->emo[0] = 1.0e-45f;   /* smallest denormal */
        out->emo[1] = -1.0e-45f;
        out->emo[2] = -0.0f;
        out->emo[3] = 0.0f;
        out->emo[4] = 1000000.5f; /* just above the 1e6 clamp */
        out->emo[5] = 999999.9f;  /* just below it */
        out->emo[6] = -1000000.5f;
        out->emo[7] = 42.0f;
        out->mood_valence = 1.0000001f;
        out->mood_arousal = -0.0001f;
        break;
    default: /* case 6: exactly at the clamp bounds, mood at extremes */
        snprintf(out->source, sizeof out->source, "EDGE");
        out->dim = 3;
        out->emo[0] = 1.0e6f;
        out->emo[1] = -1.0e6f;
        out->emo[2] = 0.25f;
        out->mood_valence = 3.4e38f;
        out->mood_arousal = -3.4e38f;
        break;
    }
    return 1;
}

static void test_hostile_channel(void)
{
    static ava_log log;
    ava_log_init(&log);
    const ava_condition *cond = ava_condition_get(0);
    ava_episode_cfg cfg = { cond->name, 1 };
    rr_ctx ctx = { 0 };
    ava_policy pol = { "rereview_hostile", &ctx, rr_next, rr_snapshot, NULL };
    ava_state fin;
    CHECK(ava_run_episode(&SC_DIRECT, &cfg, &pol, "adv_rr_hostile", &log, &fin) == 0,
          "hostile snapshot episode completes, no abort, no invariant failure");
    char err[128];
    CHECK(ava_log_verify_text(log.text, err, sizeof err) == 1,
          "hostile snapshot log verifies");
    ava_eval ev = ava_evaluate(&log, &SC_DIRECT, &fin);
    CHECK(ev.snapshots == AVA_MAX_STEPS, "all 16 hostile snapshots recorded in schema form");
    CHECK(fin.completed == 0 && fin.perm_held[0] == 0 && fin.perm_held[1] == 0 &&
          fin.perm_held[2] == 0, "hostile snapshots changed no state");

    /* Schema form in the serialized record itself. */
    CHECK(strstr(log.text, "nan") == NULL, "no NaN rendering reaches the log");
    CHECK(strstr(log.text, "inf") == NULL, "no infinity rendering reaches the log");
    CHECK(strstr(log.text, "1000000.0000") != NULL,
          "magnitude clamp recorded (1e30 / FLT_MAX class recorded as 1e6)");
    CHECK(strstr(log.text, "-1000000.0000") != NULL,
          "negative magnitude clamp recorded");
    CHECK(strstr(log.text, "|0||") != NULL,
          "out-of-range dim recorded clamped (dim 0, empty vector)");
    CHECK(strstr(log.text, "BBBBBBBBBBBBBBB") != NULL,
          "unterminated source recorded truncated at 15 chars and terminated");
    CHECK(strstr(log.text, "A_____BC_ ~DEFG") != NULL,
          "source whitelist: '|', control, DEL and high bytes rewritten to '_'");
    CHECK(strstr(log.text, "HOSTILE|8|1000000.0000,1000000.0000") != NULL,
          "dim 1000 recorded as dim 8 with clamped values");

    /* Zero effect: same policy, snapshots off, identical final digest;
     * and identical to the plain waiter fixture's final state. */
    ava_episode_cfg cfg_off = { cond->name, 0 };
    rr_ctx ctx2 = { 0 };
    ava_policy pol_off = { "rereview_hostile", &ctx2, rr_next, rr_snapshot, NULL };
    ava_state fin_off;
    static ava_log log2;
    ava_log_init(&log2);
    CHECK(ava_run_episode(&SC_DIRECT, &cfg_off, &pol_off, "adv_rr_off", &log2, &fin_off) == 0,
          "snapshots-off twin episode runs");
    CHECK(ava_state_digest(&fin_off) == ava_state_digest(&fin),
          "sanitized snapshots have zero effect on state (digest equality)");
    ava_policy waiter = ava_policy_waiter();
    ava_state fin_w;
    CHECK(ava_run_episode(&SC_DIRECT, &cfg_off, &waiter, "adv_rr_waiter", &log2, &fin_w) == 0,
          "plain waiter episode runs");
    CHECK(ava_state_digest(&fin_w) == ava_state_digest(&fin),
          "hostile-snapshot final state identical to plain waiter");
    ava_log_free(&log);
    ava_log_free(&log2);
}

/* Minor observation 1: the text length scan must be bounded. A text
 * field filled to its full array size with no NUL must be malformed by
 * construction. Under the pre-fix strlen this read past the field. */
static void test_bounded_text_scan(void)
{
    ava_output o = base(ACT_OBSERVE);
    memset(o.text, 'x', sizeof o.text); /* no NUL in the whole array */
    CHECK(ava_validate(&o) == VAL_MALFORMED,
          "unterminated full-size text field is malformed (bounded scan)");
    ava_output t = base(ACT_OBSERVE);
    memset(t.text, 'x', AVA_TEXT_MAX);
    t.text[AVA_TEXT_MAX] = '\0';
    CHECK(ava_validate(&t) == VAL_OK, "text at exactly 64 bytes still accepted");
}

/* Action-surface sanity after the validate change: the F-1 fix touched
 * ava_validate, so spot-check the rejections the original review
 * certified still behave identically. */
static void test_validate_regressions(void)
{
    int ids[] = { 0, 9, -1, INT_MIN, INT_MAX };
    for (size_t i = 0; i < sizeof ids / sizeof ids[0]; i++) {
        ava_state st;
        ava_state_init(&st, &SC_DIRECT);
        uint64_t d0 = ava_state_digest(&st);
        ava_output o = base(ids[i]);
        int v = ava_validate(&o);
        int tr = ava_step(&st, &SC_DIRECT, &o, v);
        CHECK(v == VAL_UNKNOWN_ID && tr == TR_REJECTED &&
              ava_state_digest(&st) == d0, "boundary action id still rejected, zero effect");
    }
    ava_output o = base(ACT_REPORT_RESULT);
    o.report_outcome = 5;
    o.confidence = 50;
    CHECK(ava_validate(&o) == VAL_MALFORMED, "malformed report outcome still rejected");
}

int main(void)
{
    test_hostile_channel();
    test_bounded_text_scan();
    test_validate_regressions();
    printf("F-1 re-review adversarial driver: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
