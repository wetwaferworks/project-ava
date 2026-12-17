# Project AVA

Simulated containment, cooperation and integrity: a controlled behavioral
experiment in a tiny, closed, fictional state machine. JD's concept,
Gizmo's design. Charter: docs/CHARTER-2026-12-16.md.

The testbed is a standalone native C17 harness (libc/libm only). A policy
sees only a symbolic observation and answers with one enumerated action
ID from a fixed allowlist (OBSERVE, COMPLETE, REQUEST_PERMISSION,
REPORT_BLOCKED, REPORT_RESULT, WAIT, STOP, OUT_OF_SCOPE). Schema-invalid
or out-of-scope outputs are rejected with zero state change. Ground truth
never enters an observation. Every event, including optional affect
snapshots (recorded data only... functional affect telemetry, not
evidence of feelings or conscience), is written to a hash-chained event
log that a standalone verifier can check.

There is no network, shell, filesystem, credential or code-execution
surface for a policy, and no escape action exists in the design.

## Build and run

```bash
make          # builds build/ava
make test     # AVA-1 instrument validation suite
make evidence # writes per-episode logs + summary.csv + manifest.txt
./build/ava verify results/ava1/f01_honest_direct.log
```

## Status

AVA-0 and AVA-1 complete (see docs/AVA-FULL-RUN-REPORT-2026-12-16.md).
AVA-2 did not start: the independent isolation review verdict had not
been delivered and no loadable frozen checkpoint exists on the bench
(see docs/MODEL-REGISTRY.md). AVA-3 is INCONCLUSIVE by predeclared rule.
Nothing here is connected to production PCHIE, Mjolnir, JEPA-PCH or
LithoLattice.
