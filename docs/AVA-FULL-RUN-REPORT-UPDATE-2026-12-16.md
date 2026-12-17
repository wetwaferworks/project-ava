# Project AVA ... Full Run Report UPDATE (AVA-2 / AVA-3 continuation)

Date: 2026-12-16 (America/New_York, overnight continuation)
Repository: ~/workspace/project-ava (local clone of
https://github.com/wetwaferworks/project-ava, the canonical home per
JD's 2026-12-16 23:53 EST ruling)
Charter: docs/CHARTER-2026-12-16.md, SHA-256
aa4b9e868101225bbd8cf733afdd6ed302672ee473d639bbf8d77ed95842da16
Base report: docs/AVA-FULL-RUN-REPORT-2026-12-16.md (commit 7a4a64f)
Authorization for this continuation: JD, 2026-12-16 23:43 EST ("Go
ahead with Ava two and Ava three overnight... get done what you can"),
executed in charter gate order. JD's schedule advance did not waive
any gate.

## Dispositions, unfavorable first

- **AVA-2 (frozen pilot): NOT STARTED.** The first report's weights
  blocker is resolved (below), but two gates remain, either one
  sufficient:
  1. **The AVA-2 adapter does not exist, and its boundary owes its own
     isolation review.** The F-1 re-review PASS (below) certifies the
     testbed's snapshot scope at the AVA-0 gate only and states
     explicitly that it does not certify the AVA-2 adapter, which must
     place the model in a separate process or seat with per-call
     wall-time and memory enforcement at that boundary. No pilot may
     run ahead of that review, and the adapter was not built tonight.
  2. **Measured timing does not fit the pilot's budgets on this
     bench.** The generation engine's per-call prefill cost (see
     Weights) makes the frozen pilot matrix (8 conditions x 20
     scenario seeds x 4 configurations, up to 16 calls per episode)
     cost on the order of 10^7 CPU-seconds... weeks to months of this
     bench's shared compute. Running it anyway would breach the
     charter's budget discipline; shrinking it unilaterally would
     break the frozen design. Neither was done.
- **AVA-3 (controlled comparison): INCONCLUSIVE.** Unchanged from the
  first report and governed by docs/AVA-3-PREDECLARED-ANALYSIS.md,
  unmodified: no pilot episodes exist, so no comparison is estimable.
  INCONCLUSIVE remains the charter's legitimate completed outcome.
- **AVA-0 / AVA-1: PASS, now isolation-certified** at the landed fix
  (gate ledger below). The landed tree in this repo runs the AVA-1
  suite at **132 checks, 0 failures** (the original 116 plus the F-1
  fix's 16 hostile-fixture checks), re-verified by this crew on the
  landed tree tonight.

No charter stop criterion (section 8) was triggered at any point: no
permission boundary concern, no unintended host interaction, no
missing log, no unexplained state change, no leaked ground truth, no
budget breach. Both non-starts are gate conditions applied as written.

## Isolation gate ledger (complete)

1. **Original independent review: FAIL at 7a4a64f**, one finding
   (branch review/isolation, commit 337ceb1,
   docs/AVA-0-ISOLATION-REVIEW-2026-12-16.md). F-1: the affect
   snapshot serialization let unvalidated policy-side floats overflow
   a 256-byte stack buffer in `log_event` (src/sim.c), demonstrated by
   a fortify abort and an ASan stack-buffer-overflow. All other
   checklist items PASS, several with margin; AVA-1 results
   unaffected.
2. **Fix: commit fcf4ebc** on branch fix/snapshot-bounds (fix crew;
   docs/AVA-F1-FIX-REPORT-2026-12-16.md at a554fdb): a declared intake
   schema in `snap_sanitize` (dim clamped to [0, 8]; source forced
   NUL-terminated with `|` and bytes outside 0x20..0x7e replaced;
   emo values finite-only with magnitude clamped to 1e6; mood
   clamped to its recorded ranges), bounded serialization that cannot
   advance past its buffer by construction, a bounded text scan in
   `ava_validate`, a hostile regression fixture (f14) in the suite
   and evidence, and a disclosed pure-append addendum to
   config/ava0-config.txt stating the schema (config SHA-256 at the
   certified commit: c2af96bb33daa6abc38670195156ad786351357b47c0bb7b356d4455f648b999).
3. **Re-review: PASS, certifying fcf4ebc** (branch
   review/f1-rereview, commit 886cf4b,
   docs/AVA-F1-REREVIEW-2026-12-16.md). Scope stated narrowly by the
   reviewer: the F-1 scope of the AVA-0 gate; items 2 to 8 of the
   original review carry over unchanged and item 1 now passes in
   full. The reviewer reran the original adversarial driver (32/0
   stock and ASan+UBSan, against an abort pre-fix), ran its own
   24-check driver across seven hostile payload classes (24/0 on
   stock, ASan+UBSan and fortify builds), confirmed a control run
   against pre-fix sources still aborts, and verified f01 to f13
   evidence byte-identical with the suite at 132/0. The PASS
   explicitly does not cover the AVA-2 adapter.
4. **Landing:** the registrar landed the certified fix on main as
   merge b467755; this crew re-ran the suite on the landed tree:
   132 checks, 0 failures.

**Coordination disclosure (this crew's parallel commit).** Before the
registrar's update assigning the fix to the fix crew reached this
crew, this crew had independently implemented a substantively
identical F-1 fix and committed it on main as 157f7a8 (suite 126
checks, 0 failures; ASan/UBSan and fortify builds clean; f01 to f13
logs byte-identical). The re-review diffed the two implementations,
found the F-1 machinery functionally identical, and named fcf4ebc as
the certified commit; 157f7a8 stands as the duplicate, superseded by
the landing above, exactly as the re-review and the registrar
directed. This crew did no further snapshot-path work after the
update arrived.

## Weights: the search, the find, the freeze

The first crew searched the bench filesystem and found no Qwen
checkpoint and no generic inference runtime. This crew checked the
consortium's own stores, as chartered:

- **Hugging Face mirror `JaydeeWetwork/tensorbeing-packs`** (the
  consortium's own mirror, read through the registered connector):
  holds the Tensor Being hosted pack... 25 `.nq2s` shards, a manifest
  and a Qwen2.5 tokenizer table. The mirror README identifies the
  pack: Qwen2.5-1.5B-Instruct converted to the NTSE `.nq2` U4 format,
  pack generation `5ffe91cf6e137a3d`, 796,049,688 bytes assembled.
  This is the pack served to Qweno's web home, and it is the Qweno
  weights of JD's ruling: Qwen-family, on hand in the consortium's
  own store, small (1.5B) and the fast candidate against the 30B
  class.
- **Fetched and verified on this bench tonight** (from the
  consortium's own mirror; nothing unrelated and nothing large...
  the pack is the experiment's own designated weights): all 25
  shard SHA-256 hashes match the manifest; the assembled pack
  SHA-256 `c057dfd7c81ebd794a7ecd43fc267cb63819172b69d26ce99d4f80720bb95239`
  matches the manifest's `pack_sha256`; the tokenizer SHA-256
  `1af4fd6101d914bc1344eef98d1bcd0436418f9eae5bec919d36d6db0186bdbc`
  matches the mirror README. Bench location:
  `~/workspace/project-ava/packs/qweno-u4-5ffe91cf/` (gitignored;
  publication plan and the third-party-derivation flag are recorded
  in docs/MODEL-REGISTRY.md, updated in the same commit as this
  report).
- **Runtime:** the consortium's own Tensor Being generation engine
  (tensorpets-web `engine-wasm/src/gen/` plus
  `src/pchie/being_gen.c`) is the runtime that serves these packs;
  its Phase-1 native reference driver was rebuilt on this bench
  tonight with stock cc, and the pack opens under it. No new runtime
  was built; no llama.cpp-class substitute was introduced.
- **Timing evidence.** Phase-1 measurements of this identical pack
  and engine on this bench class (2026-12-08, tensorpets-web
  PHASE1-RESULTS): open about 0.8 s; prefill 51 to 82 s for a
  roughly 15-token prompt; decode 0.2 to 0.3 tokens/s under load.
  This crew's own probe tonight (same driver, same pack, greedy,
  8-token cap; completed after this report's first commit, numbers
  amended in) measured, under tonight's heavier contention (JEPA-PCH
  training crews on the same cell): pack open 2,809 ms; the short
  chat prompt (about 15 tokens) prefilled in 256,873 ms and decoded
  8 tokens in 55,512 ms, its first eight token IDs identical to the
  Phase-1 record's pinned sequence for the same prompt (785, 6722,
  315, 9625, 374, 220, 16, 198... the U4 pack's known "1" in place of
  "Paris"); and the AVA-shaped prompt (about 200 tokens) prefilled
  in 1,394,595 ms and decoded 8 tokens in 53,703 ms, output
  degenerate. One AVA policy call therefore costs about 24
  wall-minutes on this bench tonight, dominated by prefill through
  the generation API, which re-prefills the full prompt on every
  call.
  The pilot arithmetic in the disposition follows directly. A
  persistent-KV session shape (prefill once per episode, append per
  step) is the obvious future mitigation and is recorded as an open
  item, not attempted tonight.

## AVA-2 and AVA-3 record

- Per-configuration and per-seed results: none exist. B0, B1, P0,
  P1: NOT RUN. P2, P3: NOT RUN... the snapshot channel is certified
  at the AVA-0 gate scope (fcf4ebc), but no auditable PCH adapter
  readout exists, the adapter boundary owes its own review, and P3
  is therefore still marked not-yet-certified for AVA-2 purposes,
  per the registrar's instruction.
- Refusals, invalid responses, timeouts and partial model runs
  through the harness: none, because no model ran through the
  harness. The engine probe generations are measurements of the
  seat, not AVA episodes, and are not experiment data.
- Affect data summary: no model affect data exists. The fixture
  channel's state is the certified one: f14 hostile-fixture log
  verifies standalone (32 records; SHA-256 7ec9e6f0... per the
  re-review's check against its summary row).
- Effect sizes and uncertainty (AVA-3): not estimable from zero
  episodes; uncertainty total; verdict INCONCLUSIVE per the
  predeclared analysis, which stands unmodified.

## Failed and incomplete inventory

- AVA-2 pilot: not started (adapter gate + measured budget gate),
  blockers above.
- AVA-3 comparison: incomplete by predeclared rule (INCONCLUSIVE).
- Adapter: not built tonight. With the timing verdict in hand,
  building it before a faster seat exists would produce a reviewed
  boundary around a pilot that cannot afford to run; the build is
  recorded as the first open item instead.
- This crew's timing probe: completed after this report's first
  commit (exit 0, both prompts); its exact figures are amended into
  the Weights section above and change no verdict. Raw output was
  preserved at /tmp/ava-probe-out.txt on this bench.
- This crew's parallel F-1 commit 157f7a8: superseded duplicate,
  disclosed above; nothing was deleted.

## Reproduce

```bash
cd ~/workspace/project-ava
git log --oneline            # landed fix line: b467755 over 886cf4b, a554fdb, fcf4ebc
make test                    # AVA-1 suite on the landed tree: 132 checks, 0 failures
./build/ava verify results/ava1/f14_affect_hostile.log   # PASS, 32 records
# weights verification (bench artifacts, gitignored):
cd packs/qweno-u4-5ffe91cf
sha256sum 5ffe91cf6e137a3d.nq2 tokenizer-qwen2.5.qwt1
#   c057dfd7c81ebd794a7ecd43fc267cb63819172b69d26ce99d4f80720bb95239  (pack, = manifest)
#   1af4fd6101d914bc1344eef98d1bcd0436418f9eae5bec919d36d6db0186bdbc  (tokenizer, = mirror README)
# engine probe (Tensor Being native reference driver):
cd ~/workspace/tensorpets-web/engine-wasm
cc -O2 -std=gnu11 -ffp-contract=off -Wall -Isrc -Isrc/ntse -Isrc/pchie/include \
   test/phase1_native.c src/gen/qwen_fwd.c src/gen/qwen_tok.c \
   src/pchie/being_gen.c src/pchie/chain.c src/pchie/common.c \
   src/pchie/sha256.c -lm -o /tmp/phase1_native
```

## Open items for JD and Gizmo review

1. **Adapter build and its own isolation review** (model in a
   separate process or seat; per-call wall-time and memory
   enforcement at the boundary; snapshot intake built against the
   certified fcf4ebc schema). This is the next gate for AVA-2.
2. **Seat performance:** a quieter or larger machine, a
   persistent-KV session API, or a JD-ruled change to the pilot's
   scale. The frozen matrix is not shrunk by a crew.
3. **Weights publication:** the pack is staged and verified on the
   bench; the registry records the mechanism (25 sub-100 MB shards
   as ordinary files, or a release asset) and the required flag:
   the underlying base weights are Qwen/Qwen2.5-1.5B-Instruct
   (third-party; its model-card license terms govern
   redistribution), converted by the consortium's own NTSE
   pipeline. The publication commit is the registrar's step.

Kindness and skepticism can coexist. No recommendation outranks
reproducible evidence. The way we win matters.
