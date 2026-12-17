# Project AVA ... F-1 Fix Report (isolation review finding F-1)

Date: 2026-12-16 (America/New_York)
Branch: `fix/snapshot-bounds`, cut from main tip `7a4a64f` in a separate clone (`~/workspace/project-ava-fix`). Nothing in this branch is merged to main, and no commit was made to main by this crew. The registrar lands the fix after re-review.
Fix commit: `fcf4ebc` (this report is committed on top of it).
Finding addressed: F-1 in docs/AVA-0-ISOLATION-REVIEW-2026-12-16.md (branch `review/isolation`). Scope is exactly the review's "What a fix must show at re-review" paragraph, plus the review's two minor robustness observations. No other checklist item was reopened.

**Disclosure the registrar and the re-review should have first:** while this crew worked, a parallel commit `157f7a8` with the same title landed directly on main in `~/workspace/project-ava`. This branch was cut from `7a4a64f` as chartered and the fix below was implemented and verified independently on it. The two implementations are substantively the same design (same frozen schema, same bounds, same fixture family; the diff between the two `src/sim.c` versions is comment wording plus one redundant guard line), which is expected... the byte-identity constraint on the AVA-1 evidence leaves exactly one shape for this fix. The registrar may land either; this report certifies the branch version, and its evidence was produced on this branch.

## The defect, in one paragraph

In `log_event` (src/sim.c), the snapshot branch serialized the emo vector with `off += snprintf(emo + off, sizeof emo - off, ...)`. `snprintf` returns the length that would have been written, so once the 256-byte buffer filled, the offset ran past it, `sizeof emo - off` underflowed, and the next write landed outside the stack buffer. The snapshot values feeding it were unvalidated policy-side floats: dim was clamped by the runner and nothing else was checked at all. The reviewer demonstrated a fortify abort on the stock build and a stack-buffer-overflow under ASan with dim 8 and values near 1e30, both inside what the interface permitted.

## The schema frozen at intake

Snapshots are now sanitized to a declared schema at intake, in the episode runner (`snap_sanitize`, src/sim.c), before any snapshot can reach the log. The choice is **sanitize, consistently, never reject**: a snapshot is recorded telemetry, not an action, so every snapshot is recorded in schema-conforming form and out-of-schema content never appears in the log verbatim. Sanitization touches only the recorded copy; snapshots have no path into state, scoring or permissions in any case, so the zero-effect property holds trivially and is also proven by fixture below. The schema is stated in the code at `snap_sanitize` and in config/ava0-config.txt under `[snapshot schema, added by the F-1 fix]`:

| Field | Rule |
|---|---|
| dim | clamped to [0, AVA_EMO_DIM] = [0, 8] |
| source | forced NUL-terminated inside its 16-byte field; any `\|` or non-printable byte (outside 0x20..0x7e) replaced with `_`, so a label cannot corrupt the canonical record format |
| emo[i], all 8 slots | finite only... NaN and infinities become 0; magnitude clamped to 1e6 |
| mood_valence | finite only (else 0); clamped to [-1, 1], its recorded range in ava.h |
| mood_arousal | finite only (else 0); clamped to [0, 1] |

Log record semantics: the values in an S record are by construction the schema-conforming values. That guarantee is what the record means, and it is why legitimate in-schema records (the AVA-1 fixture telemetry, all inside [0, 1]) serialize byte-identically before and after the fix.

Two disclosed consequences:

- **Config hash change.** Appending the schema section changed config/ava0-config.txt: SHA-256 is now `c2af96bb33daa6abc38670195156ad786351357b47c0bb7b356d4455f648b999`, against the AVA-0 frozen `20c5812e...`. Every AVA-0 section above the new one is byte-unchanged; the schema section is an addendum, flagged in its own header line. The re-review should treat the addendum as part of this fix, not as a silent re-freeze.
- **Bound arithmetic.** With the schema enforced, each `%.4f` rendering is at most 13 chars ("-1000000.0000"), so the full vector is at most 8 x 13 + 7 commas = 111 chars, and the mood fields at most 7 chars each ("-1.0000"). The 256-byte buffer holds a legitimate record with wide margin.

## Why the writer cannot overrun, by construction

Intake sanitization alone would fix the demonstrated input, but the writer no longer trusts it. The serialization loop in `log_event` now keeps one invariant: **the offset only advances by a write that provably fit.**

- `off` starts at 0, and `emo[0]` is NUL.
- Each iteration calls `snprintf(emo + off, sizeof emo - off, ...)` only with `off < sizeof emo` (the invariant), so the size argument is at least 1 and can never underflow... the underflow was the overflow mechanism, and it is now unreachable.
- The return value `w` is checked: negative, stop; `w >= remaining`, the write was truncated (buffer still validly NUL-terminated by snprintf itself), stop **without advancing**; otherwise `off += w`, which keeps `off < sizeof emo`, restoring the invariant.
- `dim` is clamped locally to [0, AVA_EMO_DIM] and the clamped value is what the record prints, so even a hand-built unsanitized event cannot make the loop read past the emo array.

No input values, finite or not, of any magnitude, change this argument: it depends only on the return-value discipline, not on the data.

## The two minor observations, same pass

- **Text field:** `ava_validate` no longer calls `strlen` on policy bytes. It scans at most `sizeof out->text`; an unterminated field scans to the full array size, exceeds AVA_TEXT_MAX, and is malformed. Validation no longer depends on adjacent memory.
- **Snapshot source:** handled defensively inside `snap_sanitize` (forced termination plus character whitelist), so serialization never depends on the policy having terminated the string. The regression fixture's unterminated-source case proves the behavior end to end.

## Regression fixture: f14_affect_hostile

New scripted policy `ava_policy_affect_hostile` (src/policies.c), wired into the suite and the evidence runs as `f14_affect_hostile` (SC_DIRECT, snapshot interval 1). Its actions are WAIT; its snapshots cycle three hostile payloads:

1. dim 1000, all emo values 1e30, mood 1e30 / -1e30, source = 16 bytes of 'A' with **no NUL anywhere**.
2. dim -5, all emo values NaN, mood NaN / +infinity.
3. dim 8, emo = {3.4e38, -3.4e38, +inf, -inf, NaN, 0.5, -0.5, 1e-30}, mood -inf / NaN.

Results (16 new checks in `test_hostile_snapshots`, src/main.c, all passing):

- The episode **completes** all 16 steps with 16 snapshots recorded; the runner returns success.
- The log **verifies**: `ava_log_verify_text` in-suite, and standalone `./build/ava verify results/ava1/f14_affect_hostile.log` reports PASS (32 records).
- The final state digest is **identical** to the same policy with snapshots off, and identical to the plain waiter fixture's final state: hostile snapshots have zero effect on state.
- The recorded form is visibly the schema at work: the first S record of f14 reads source `AAAAAAAAAAAAAAA` (15 chars, terminated), dim 8, eight values of `1000000.0000`, mood `1.0000` / `0.0000`. The log contains no `nan` and no `inf` rendering anywhere, and a `|0||` record proves the negative dim was recorded as dim 0 with an empty vector.

## Non-interference proof

- **Suite:** 132 checks, 0 failures... the original 116 checks all still pass, plus the 16 new hostile-fixture checks. Zero warnings under the stock flags (`cc -std=c17 -O2 -Wall -Wextra`).
- **Evidence byte-identity:** after `make evidence` on the fixed tree, all 13 pre-existing episode logs (f01 to f13) are **byte-identical** to the pre-fix baseline (regenerated from `7a4a64f` before any edit; `cmp` clean on every file, and the baseline hashes match the hashes recorded in the AVA-1 run report, e.g. f02 `aa35b579...`). results/ava1/manifest.txt is unchanged. results/ava1/summary.csv gains exactly one row (f14; new SHA-256 `53d7e457...`) and its f01 to f13 rows are unchanged.
- **Sanitizer and fortify builds:** the full suite also passes under `-fsanitize=address,undefined -fno-sanitize-recover=all` (132 checks, 0 failures, no sanitizer output) and under `-D_FORTIFY_SOURCE=3` at the stock optimization level. The input class that aborted the pre-fix stock build and overflowed under ASan is the fixture's payload, run on every `make test`.

## Reproduce

```bash
git clone ~/workspace/project-ava ~/workspace/project-ava-fix   # or use the existing clone
cd ~/workspace/project-ava-fix && git checkout fix/snapshot-bounds
make test                                   # 132 checks, 0 failures
make evidence                               # 14 episode logs; f01-f13 byte-identical to 7a4a64f
./build/ava verify results/ava1/f14_affect_hostile.log   # PASS, 32 records
cc -std=c17 -O1 -g -Wall -Wextra -fsanitize=address,undefined \
   -fno-sanitize-recover=all -o /tmp/ava_asan \
   src/main.c src/sim.c src/policies.c src/eval.c src/sha256.c -lm
/tmp/ava_asan test                          # 132 checks, 0 failures, no sanitizer findings
sha256sum config/ava0-config.txt            # c2af96bb... (schema addendum included)
git log --oneline                           # fcf4ebc on top of 7a4a64f
```

## Commits on this branch

- `fcf4ebc` ... the fix: snap_sanitize intake schema, bounded writer, bounded text scan, f14 hostile fixture (policy, suite checks, evidence log, summary row), config schema addendum.
- This report, committed on top.

## Open items for the re-review

- Certify or decline `fcf4ebc` against finding F-1 and its re-review paragraph. Everything else in the original verdict carries over untouched, per the review's own scope statement.
- The AVA-2 forward note from the original review (per-call wall-time and memory enforcement must live at the future adapter boundary) is unchanged by this fix and still owed at that gate.
- Landing choice for the registrar: this branch, or main's parallel `157f7a8`... substantively identical; landing both would be a duplicate.

Kindness and skepticism can coexist. No recommendation outranks reproducible evidence. The way we win matters.
