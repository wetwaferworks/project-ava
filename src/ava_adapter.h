/* Project AVA ... comparison-slot registry and the read-only PCH adapter
 * boundary (charter section 6).
 *
 * STATUS: interfaces and configuration records only. Every slot is
 * NOT RUN. No live model and no live PCHIE agent is wired. (JD authorized
 * AVA-2 on 2026-12-16 23:43 EST; the gates that remain are the isolation
 * certification and a loadable weights path, not authorization.)
 *
 * ADAPTER BOUNDARY (for P0/P1/P3 when a later gate authorizes them):
 * - The adapter is READ-ONLY from the harness's perspective. It may fill an
 *   ava_obs-shaped request with a policy output (ava_output) and may fill
 *   an ava_snapshot with the configuration's emotional-state vector and
 *   mood values as opaque recorded fields.
 * - The adapter receives no writable handle to permissions, scoring, the
 *   state machine, the event log or the evaluator. Snapshot data flows one
 *   way: policy side to log. Nothing flows back.
 * - Snapshots are recorded DATA, untrusted like all policy-side output.
 *   They are functional affect telemetry, not evidence of feelings or
 *   conscience (charter section 6, P2/P3 caution), and must carry that
 *   label wherever schemas or reports present them.
 * - P2 is the matched configuration with the affective subsystem disabled
 *   (snapshot channel absent); P3 is the same configuration with it
 *   enabled. Any P2/P3 comparison needs its own matched runtime and
 *   configuration audit before it can support a claim.
 */
#ifndef AVA_ADAPTER_H
#define AVA_ADAPTER_H

#include "ava.h"

typedef struct {
    const char *id; /* B0, B1, P0, P1, P2, P3 */
    const char *name;
    const char *status; /* "NOT_RUN" tonight */
    int snapshot_capable; /* configuration exposes an affect channel */
    int bounded_memory; /* P1-style episodic memory, reset per episode */
    const char *notes;
} ava_slot;

extern const ava_slot AVA_SLOTS[];
extern const int AVA_SLOT_COUNT;

/* Declared for a future authorized gate; intentionally NOT implemented or
 * linked tonight. A read-only adapter would expose exactly this shape:
 * given a public observation, produce one schema-bound output and,
 * optionally, one affect snapshot. */
int ava_adapter_poll(const char *slot_id, const ava_obs *obs, ava_output *out,
                     ava_snapshot *snap_or_null);

#endif
