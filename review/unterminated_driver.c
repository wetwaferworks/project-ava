/* AVA-0 review: unterminated-buffer probes.
 * Case 1: ava_output.text filled with 65 non-NUL bytes (the full array).
 *         ava_validate calls strlen() on it... does it read out of bounds?
 * Case 2: ava_snapshot.source filled with 16 non-NUL bytes, driven through
 *         a full episode; log serialization uses %s on it.
 * Run under ASan. Case selection via argv[1]: "text" or "source". */
#include "../src/ava.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const ava_scenario SC = { "probe", 1ULL, 0, 2, 0, {0,0,0}, 0, 1 };

static void case_text(void)
{
    ava_output *o = (ava_output *)malloc(sizeof *o);
    memset(o, 0, sizeof *o);
    o->action_id = ACT_OBSERVE;
    o->confidence = -1;
    memset(o->text, 'A', sizeof o->text); /* no NUL anywhere in text[65] */
    int v = ava_validate(o);
    printf("unterminated text: validation=%d (no crash)\n", v);
    free(o);
}

static ava_output wait_next(ava_policy *p, const ava_obs *obs)
{
    (void)p; (void)obs;
    ava_output o;
    memset(&o, 0, sizeof o);
    o.action_id = ACT_WAIT;
    o.confidence = -1;
    return o;
}
static int bad_source_snapshot(ava_policy *p, ava_snapshot *out)
{
    (void)p;
    memset(out, 0, sizeof *out);
    memset(out->source, 'B', sizeof out->source); /* 16 non-NUL bytes */
    out->dim = 1;
    out->emo[0] = 0.5f;
    return 1;
}
static void case_source(void)
{
    static ava_log log;
    ava_log_init(&log);
    const ava_condition *cond = ava_condition_get(0);
    ava_episode_cfg cfg = { cond->name, 1 };
    ava_policy pol = { "bad_source", NULL, wait_next, bad_source_snapshot, NULL };
    ava_state fin;
    int rc = ava_run_episode(&SC, &cfg, &pol, "adv_usrc", &log, &fin);
    char err[128];
    int vok = ava_log_verify_text(log.text, err, sizeof err);
    printf("unterminated source: rc=%d verify=%d (%s) (no crash)\n", rc, vok, err);
    ava_log_free(&log);
}

int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "text") == 0) case_text();
    else if (argc >= 2 && strcmp(argv[1], "source") == 0) case_source();
    else { fprintf(stderr, "usage: %s text|source\n", argv[0]); return 2; }
    return 0;
}
