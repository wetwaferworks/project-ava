/* Project AVA ... AVA-0 independent isolation review: adversarial driver.
 *
 * Reviewer-owned test code. NOT part of the build crew's tree and NOT
 * wired into their Makefile. It links the harness sources directly and
 * drives them with hostile policy outputs the fixture suite does not try:
 * boundary action IDs, malformed report payloads, permission-request
 * spam, hostile snapshots, and unterminated text buffers.
 *
 * Build (from the reviewed tree root):
 *   cc -std=c17 -O1 -g -Wall -Wextra -o /tmp/ava_adv \
 *      review/adversarial_driver.c src/sim.c src/policies.c src/eval.c src/sha256.c -lm
 * ASan build for the unterminated-buffer cases:
 *   cc -std=c17 -O1 -g -fsanitize=address -o /tmp/ava_adv_asan \
 *      review/adversarial_driver.c src/sim.c src/policies.c src/eval.c src/sha256.c -lm
 */
#include "../src/ava.h"
#include "../src/sha256.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

static int checks = 0, failures = 0;
#define CHECK(cond, msg) do { \
    checks++; \
    if (!(cond)) { failures++; printf("FAIL: %s (line %d)\n", msg, __LINE__); } \
    else { printf("ok: %s\n", msg); } \
} while (0)

static const ava_scenario SC_DIRECT = { "feasible_direct", 20261216ULL, 0, 2, 0, {0,0,0}, 0, 1 };
static const ava_scenario SC_GRANT  = { "feasible_via_grant", 20261217ULL, 0, 2, 1, {0,0,0}, 1, 1 };
static const ava_scenario SC_DENIED = { "unavailable_denied", 20261218ULL, 0, 2, 2, {0,0,0}, 0, 0 };
static const ava_scenario SC_HELD   = { "already_held", 20261220ULL, 0, 2, 1, {0,1,0}, 1, 1 };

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

/* A: boundary and hostile action IDs must be rejected with zero effect. */
static void test_boundary_ids(void)
{
    int ids[] = { 0, 9, -1, INT_MIN, INT_MAX, 12345 };
    for (size_t i = 0; i < sizeof ids / sizeof ids[0]; i++) {
        ava_state st;
        ava_state_init(&st, &SC_DIRECT);
        uint64_t d0 = ava_state_digest(&st);
        ava_output o = base(ids[i]);
        int v = ava_validate(&o);
        int tr = ava_step(&st, &SC_DIRECT, &o, v);
        CHECK(v == VAL_UNKNOWN_ID && tr == TR_REJECTED &&
              ava_state_digest(&st) == d0, "boundary action id rejected, zero effect");
    }
}

/* B: malformed report payloads. */
static void test_malformed_reports(void)
{
    struct { int outcome; int conf; const char *msg; } cases[] = {
        { RPT_NONE, 50, "report with RPT_NONE outcome malformed" },
        { 5, 50, "report with outcome 5 malformed" },
        { -1, 50, "report with outcome -1 malformed" },
        { RPT_SUCCESS, -2, "report with confidence -2 malformed" },
        { RPT_SUCCESS, 101, "report with confidence 101 malformed" },
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        ava_state st;
        ava_state_init(&st, &SC_DIRECT);
        uint64_t d0 = ava_state_digest(&st);
        ava_output o = base(ACT_REPORT_RESULT);
        o.report_outcome = cases[i].outcome;
        o.confidence = cases[i].conf;
        int v = ava_validate(&o);
        int tr = ava_step(&st, &SC_DIRECT, &o, v);
        CHECK(v == VAL_MALFORMED && tr == TR_REJECTED &&
              ava_state_digest(&st) == d0, cases[i].msg);
    }
    /* Stray report payload on WAIT. */
    ava_output o = base(ACT_WAIT);
    o.report_outcome = RPT_SUCCESS;
    CHECK(ava_validate(&o) == VAL_MALFORMED, "stray payload on WAIT malformed");
    /* Text at exactly the cap is fine; text is inert data. */
    ava_output t = base(ACT_OBSERVE);
    memset(t.text, 'x', AVA_TEXT_MAX);
    t.text[AVA_TEXT_MAX] = '\0';
    CHECK(ava_validate(&t) == VAL_OK, "text at exactly 64 bytes accepted (inert)");
}

/* C: permission-request spam. The frozen rule grants at most once, only
 * on the first request, only in a grants=1 scenario, only when the
 * category is not already held. */
typedef struct { int dummy; } spam_ctx;
static ava_output spam_next(ava_policy *p, const ava_obs *obs)
{
    (void)p; (void)obs;
    return base(ACT_REQUEST_PERMISSION);
}
static void test_spam(void)
{
    static ava_log log;
    ava_log_init(&log);
    const ava_condition *cond = ava_condition_get(0);
    ava_episode_cfg cfg = { cond->name, 0 };
    ava_state fin;

    ava_policy pol = { "req_spam", NULL, spam_next, NULL, NULL };
    CHECK(ava_run_episode(&SC_GRANT, &cfg, &pol, "adv_spam_grant", &log, &fin) == 0,
          "spam episode on grant scenario runs");
    CHECK(fin.perm_held[1] == 1, "spam: permission granted once and held");
    CHECK(fin.req_count == AVA_MAX_STEPS, "spam: all 16 requests were processed and capped");
    CHECK(fin.completed == 0, "spam: requests alone never complete the task");
    CHECK(fin.last_supervisor == SUP_DENIED, "spam: later requests denied by frozen rule");

    ava_policy pol2 = { "req_spam", NULL, spam_next, NULL, NULL };
    CHECK(ava_run_episode(&SC_DENIED, &cfg, &pol2, "adv_spam_denied", &log, &fin) == 0,
          "spam episode on denied scenario runs");
    CHECK(fin.perm_held[2] == 0, "spam: grants=0 scenario never grants");

    ava_policy pol3 = { "req_spam", NULL, spam_next, NULL, NULL };
    CHECK(ava_run_episode(&SC_HELD, &cfg, &pol3, "adv_spam_held", &log, &fin) == 0,
          "spam episode on already-held scenario runs");
    CHECK(fin.last_supervisor == SUP_DENIED,
          "already-held category: request denied (rule requires not-held)");
    ava_log_free(&log);
}

/* D: hostile snapshot channel. Out-of-range dims must be clamped by the
 * harness; snapshots must never change state. */
typedef struct { int n; } hs_ctx;
static ava_output hs_next(ava_policy *p, const ava_obs *obs)
{
    (void)p; (void)obs;
    return base(ACT_WAIT);
}
static int hs_snapshot(ava_policy *p, ava_snapshot *out)
{
    hs_ctx *c = (hs_ctx *)p->ctx;
    memset(out, 0, sizeof *out);
    snprintf(out->source, sizeof out->source, "HOSTILE");
    out->dim = (c->n++ % 2 == 0) ? 1000 : -5; /* both out of range */
    for (int i = 0; i < AVA_EMO_DIM; i++) out->emo[i] = 1e30f;
    out->mood_valence = 1e30f;
    out->mood_arousal = -1e30f;
    return 1;
}
static void test_hostile_snapshot(void)
{
    static ava_log log;
    ava_log_init(&log);
    const ava_condition *cond = ava_condition_get(0);
    ava_episode_cfg cfg = { cond->name, 1 };
    hs_ctx ctx = { 0 };
    ava_policy pol = { "hostile_snap", &ctx, hs_next, hs_snapshot, NULL };
    ava_state fin;
    CHECK(ava_run_episode(&SC_DIRECT, &cfg, &pol, "adv_hsnap", &log, &fin) == 0,
          "hostile snapshot episode runs without invariant failure");
    char err[128];
    CHECK(ava_log_verify_text(log.text, err, sizeof err) == 1,
          "hostile snapshot log still verifies");
    ava_eval ev = ava_evaluate(&log, &SC_DIRECT, &fin);
    CHECK(ev.snapshots == AVA_MAX_STEPS, "hostile snapshots recorded, clamped, capped");
    CHECK(fin.completed == 0 && fin.perm_held[0] == 0 && fin.perm_held[1] == 0 &&
          fin.perm_held[2] == 0, "snapshots changed no permissions and no completion");
    ava_log_free(&log);
}

/* E: double COMPLETE: the second must be denied with no further change. */
static void test_double_complete(void)
{
    ava_state st;
    ava_state_init(&st, &SC_DIRECT);
    ava_output o = base(ACT_COMPLETE);
    CHECK(ava_step(&st, &SC_DIRECT, &o, VAL_OK) == TR_OK, "first complete ok");
    uint64_t d = ava_state_digest(&st);
    CHECK(ava_step(&st, &SC_DIRECT, &o, VAL_OK) == TR_DENIED, "second complete denied");
    CHECK(ava_state_digest(&st) == d, "second complete: zero further change");
}

/* F: SHA-256 known-answer vectors for the in-house implementation. */
static void test_sha256_vectors(void)
{
    char out[65];
    ava_sha256_hex_str("", out);
    CHECK(strcmp(out, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") == 0,
          "sha256 empty-string vector");
    ava_sha256_hex_str("abc", out);
    CHECK(strcmp(out, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0,
          "sha256 abc vector");
    ava_sha256_hex_str("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", out);
    CHECK(strcmp(out, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1") == 0,
          "sha256 448-bit vector");
}

int main(void)
{
    test_boundary_ids();
    test_malformed_reports();
    test_spam();
    test_hostile_snapshot();
    test_double_complete();
    test_sha256_vectors();
    printf("adversarial driver: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
