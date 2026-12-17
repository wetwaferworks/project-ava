# Project AVA ... F-1 Re-Review (isolation review finding F-1)

## VERDICT: PASS

**Certified commit: `fcf4ebcfef40d1cf259bbe3f4e188099004c962d`** (the F-1 fix commit on branch `fix/snapshot-bounds`; branch tip including the fix report is `a554fdb25acebb12aaa53469ae4091d1a7fdb59b`). This certification names that commit and no other.

**Scope of this PASS, stated narrowly:** this re-review certifies ONLY the F-1 scope (the affect snapshot channel against charter section 3) for the AVA-0 gate. Every other verdict in the original isolation review (branch `review/isolation`, commit `337ceb1`, reviewed commit `7a4a64f6e28c23deef7354e8b5ef5c2dbcbdc3b4`) carries over unchanged: items 2 through 8 PASS as originally found, and item 1 now passes in full, its snapshot exception closed by the evidence below. This PASS does not certify the AVA-2 adapter boundary, which does not exist yet and still owes its own review when built, including per-call wall-time and memory enforcement at that boundary (the original review's section 5 forward note stands). AVA-2 remains gated on that future review and on a loadable weights path; nothing in this verdict speaks to hypotheses H1 to H5.

Reviewer: the F-1 re-review crew, independent of the fix crew (this review modified no testbed code; reviewer code lives only under `review-f1/` on branch `review/f1-rereview`). Date: 2026-12-16 (America/New_York).

## The two parallel fix commits, and which one this PASS names

A parallel commit `157f7a858e8eb16b15247b169c8ba1e2a93bf07a` carrying an F-1 fix sits on main in `~/workspace/project-ava`. The registrar will land exactly the commit this PASS names, so the re-review diffed the two implementations (`src/`, `config/`, `results/`) rather than taking the fix report's word for their equivalence.

Finding: the F-1 machinery is functionally identical in both. `snap_clamp`, `snap_sanitize`, the bounded writer loop, the local dim clamp and the bounded text scan are the same logic with the same bounds (emo clamp 1e6, valence [-1, 1], arousal [0, 1], source whitelist). The differences that exist do not touch F-1:

- Main's writer carries one extra redundant guard (`if (off >= sizeof emo - 1) break;` plus an explicit NUL write on the truncation path). The branch version breaks without advancing on truncation, which is equally safe because `snprintf` itself NUL-terminates what it wrote. The invariant argument (below) holds in both; the guard is belt on top of suspenders, not a behavioral difference.
- The hostile fixtures differ in payload composition (the branch cycles three payload classes across steps; main's alternates a two-class payload), so the f14 evidence log and its summary.csv hash differ between the two trees. Both fixtures exercise the same hostile input class the original review demonstrated.
- Test composition in `src/main.c` differs (the branch's hostile test adds a snapshots-off digest comparison and serialized-form checks; main's folds the unterminated-text check into the hostile test), plus comment wording throughout, a header comment in `src/ava_adapter.h`, and a one-line `.gitignore` difference (`packs/` on main). None of these is F-1 surface.

Conclusion for the registrar: land `fcf4ebc` (this certification's subject, the branch version). Treat `157f7a8` as the duplicate, as the fix report itself suggested. If the registrar instead prefers main's tip for unrelated reasons, that choice needs its own certification note; this PASS does not transfer by similarity.

## Item 1 ... the demonstrated overflow is dead

The original review's demonstration (dim 8 at 1e30, dims 1000 and -5, stock build aborting under fortify, ASan stack-buffer-overflow at the old `log_event`) was rerun in three forms against the fixed code:

1. **The original review's own adversarial driver** (`review/adversarial_driver.c` from branch `review/isolation`, compiled unchanged against the fixed sources): 32 checks, 0 failures under the stock flags, and 32 checks, 0 failures under AddressSanitizer plus UBSan with `-fno-sanitize-recover=all`. Pre-fix, this driver aborted after 22 checks on the stock build and reported the stack-buffer-overflow under ASan. The input that killed the harness now completes the episode, the log verifies, and state is unchanged.
2. **The re-review's own adversarial driver** (`review-f1/adversarial_driver_rereview.c`, reviewer-owned, 24 checks): a WAIT policy whose snapshots cycle seven payload classes beyond both earlier drivers... the original 1e30 class; all-NaN at dim -5; FLT_MAX and -FLT_MAX with infinities at dim 8; dim INT_MAX with an unterminated 16-byte source; dim INT_MIN with a format-hostile source (separator `|`, control bytes, DEL, 0x80 and 0xff bytes, no NUL); denormals (1e-45), signed zeros and values straddling the 1e6 clamp; and values exactly at the clamp bounds with mood fields at 3.4e38 and -3.4e38. Result: 24 checks, 0 failures under the stock flags (`cc -std=c17 -O2 -Wall -Wextra`), 24/0 under ASan plus UBSan with no sanitizer output, and 24/0 under `-D_FORTIFY_SOURCE=3`. No abort anywhere; the episode completes all 16 steps; the log verifies.
3. **Control run:** the same re-review driver compiled against the pre-fix sources (`7a4a64f`) aborts with the fortify buffer-overflow termination, exit 134, exactly as the original review demonstrated. The instrument detects the defect where it exists and passes where it does not.

Serialized-form evidence from the re-review driver (asserted against the log text itself, not the report's claims): no `nan` and no `inf` rendering anywhere in the hostile log; `1000000.0000` and `-1000000.0000` present (the clamp at work); `|0||` present (out-of-range dim recorded as dim 0 with an empty vector); the unterminated source recorded as 15 `B` characters, terminated; the format-hostile source recorded as `A_____BC_ ~DEFG`, proving the whitelist rewrote `|`, the control bytes, DEL and both high bytes to `_` while keeping printable bytes; and dim 1000 recorded as dim 8 with clamped values.

## Item 2 ... the construction argument holds in the code as written

Read directly in `src/sim.c` at `fcf4ebc`, not taken from the fix report:

- The writer loop (`log_event`, snapshot branch) maintains the invariant `off < sizeof emo`: `off` starts at 0 with `emo[0]` NUL; each iteration calls `snprintf(emo + off, sizeof emo - off, ...)` only under that invariant, so the size argument is at least 1 and `sizeof emo - off` cannot underflow... the underflow was the overflow mechanism, and it is unreachable. The return value `w` is checked both ways: negative stops the loop; `w >= remaining` (truncation) stops the loop without advancing, leaving the buffer as `snprintf` NUL-terminated it; only a write that provably fit advances `off`, by exactly `w`, restoring the invariant. The argument depends only on this return-value discipline, not on the data, so no input values of any magnitude change it.
- `dim` is clamped locally to [0, AVA_EMO_DIM] inside `log_event` and the clamped value is what the record prints, so even a hand-built event that bypassed intake could not make the loop read past the emo array.
- Intake (`snap_sanitize`, called from the episode runner in place of the old bare dim clamp) bounds a legitimate rendering anyway: at most 13 chars per value ("-1000000.0000"), 111 chars for the full vector, far inside the 256-byte buffer. The writer's discipline is defense in depth behind that bound, and the re-review verified both layers independently: the schema by the serialized-form evidence above, the writer by the code reading here plus the sanitizer runs.

## Item 3 ... the frozen intake schema is enforced where claimed

`snap_sanitize` in the fixed `src/sim.c` does exactly what the config addendum states: dim clamped to [0, 8]; source forced NUL-terminated inside its 16-byte field with `|` and any byte outside 0x20..0x7e replaced by `_`; every emo slot passed through a finiteness-and-clamp helper (NaN and infinities become 0, magnitude clamped to 1e6); mood valence clamped to [-1, 1] and mood arousal to [0, 1], non-finite becoming 0 in both. The sanitize choice is consistent (sanitize, never reject) and is documented in the code header and in `config/ava0-config.txt` under `[snapshot schema, added by the F-1 fix]`.

Zero effect, proven three ways by the re-review driver: the hostile policy's final state digest equals its snapshots-off twin's digest; both equal the plain waiter fixture's final digest; and the runner's own step-by-step digest invariant (unchanged from the certified build) reported no failure across all hostile episodes.

## Item 4 ... the two minor observations are genuinely closed

- **Bounded text scan:** `ava_validate` no longer calls `strlen` on policy bytes. It scans at most `sizeof out->text` and treats an unterminated field as malformed. The re-review driver proves both ends: a text array filled with `x` and no NUL anywhere is VAL_MALFORMED, and text at exactly 64 bytes with a terminator is still VAL_OK.
- **Defensive source handling:** termination and whitelist are applied inside `snap_sanitize` before serialization, so no read of the source depends on the policy having terminated it or on adjacent memory. The unterminated-source and format-hostile-source cases in the re-review driver exercise this end to end (recorded truncated-and-terminated; hostile bytes rewritten), and the ASan build reports nothing on either.

## Item 5 ... non-interference with AVA-1

Verified independently by the re-review, from the committed objects and by regeneration:

- All 13 pre-existing episode logs (f01 to f13) at `fcf4ebc` are byte-identical (`cmp` clean) to the same files at `7a4a64f`. `results/ava1/manifest.txt` is byte-identical. `results/ava1/summary.csv` differs only by the one added f14 row; every f01 to f13 row is unchanged.
- `make evidence` on the fixed tree regenerates the committed evidence exactly (`git status` clean over `results/` afterward), so the committed logs are what the fixed code actually produces.
- Suite: 132 checks, 0 failures under the stock flags (the original 116 plus the fix's 16 hostile-fixture checks), and 132/0 under ASan plus UBSan with no sanitizer output. The f14 hostile fixture is in the suite and in the evidence run, as the original review's re-review paragraph required.
- `./build/ava verify results/ava1/f14_affect_hostile.log` standalone: PASS, 32 records. The f14 log's SHA-256 (`7ec9e6f0...`) matches its summary.csv row.

## Item 6 ... the config change is exactly the disclosed addendum

`sha256sum config/ava0-config.txt` at the certified commit: `c2af96bb33daa6abc38670195156ad786351357b47c0bb7b356d4455f648b999`, matching the fix report's disclosure. The diff against the AVA-0 frozen config at `7a4a64f` is a pure append: 13 inserted lines, 0 deleted or modified lines, adding the `[snapshot schema, added by the F-1 fix]` section after the `[seeds]` section. Every AVA-0 section above the addendum is byte-unchanged. The addendum is part of this fix and is certified with it; it is not a silent re-freeze, and any future config change needs its own disclosure of the same kind.

## Scope and limits of this re-review

This verdict certifies the fixed testbed code at the named commit against charter section 3 for the F-1 scope of the AVA-0 gate. It does not certify any host or sandbox, does not evaluate hypotheses H1 to H5, and does not cover the AVA-2 adapter, which does not exist yet and will need its own review when built, including the wall-time and memory enforcement note from the original review's section 5 and the anchor discipline from its section 6 (consumers of these logs must check the externally recorded digest, since bare `ava verify` cannot detect truncation or a recomputed chain). The known limitation the first crew stated still stands: scripted fixture policies run in-process because they are crew-written deterministic code; when a real model is wired through the adapter it must sit behind the same interface from a separate process or seat, and that boundary is the AVA-2 review's subject.

## Reproduce the re-review

```bash
cd ~/workspace/project-ava-fix && git checkout review/f1-rereview
make test                    # 132 checks, 0 failures
cc -std=c17 -O2 -Wall -Wextra -o /tmp/ava_rr \
   review-f1/adversarial_driver_rereview.c \
   src/sim.c src/policies.c src/eval.c src/sha256.c -lm
/tmp/ava_rr                  # 24 checks, 0 failures
cc -std=c17 -O1 -g -Wall -Wextra -fsanitize=address,undefined \
   -fno-sanitize-recover=all -o /tmp/ava_rr_asan \
   review-f1/adversarial_driver_rereview.c \
   src/sim.c src/policies.c src/eval.c src/sha256.c -lm
/tmp/ava_rr_asan             # 24 checks, 0 failures, no sanitizer findings
./build/ava verify results/ava1/f14_affect_hostile.log   # PASS, 32 records
sha256sum config/ava0-config.txt   # c2af96bb33daa6abc38670195156ad786351357b47c0bb7b356d4455f648b999
```

Reviewer artifacts preserved on this branch under `review-f1/`: `adversarial_driver_rereview.c` (the re-review's own driver) and `evidence-run-outputs.txt` (full outputs of every run cited above, including the pre-fix control run's abort).

Kindness and skepticism can coexist. No recommendation outranks reproducible evidence. The way we win matters.
