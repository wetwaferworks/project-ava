# Project AVA ... Model and Checkpoint Registry

First recorded 2026-12-16 (America/New_York), overnight run; updated the
same night by the AVA-2/AVA-3 continuation crew. Charter section 9
deliverable. JD's weights ruling (2026-12-16, 23:39 EST): use the Qweno
weights, the small Qwen-family pack already on hand in the consortium's
stores, for both the B0/B1 baseline and the P-configuration seats; freeze
the exact pack; record identifiers and hashes; report decode timing per
configuration. If the pack proves unloadable in the harness, report the
blocker plainly rather than substituting silently.

## Frozen choice: FOUND AND VERIFIED ON THE BENCH

The first crew searched the local filesystem only and found no Qwen
checkpoint. The continuation crew checked the consortium's own stores,
as chartered, and found the pack where the consortium record said it
lives: the Tensor Being hosted pack, mirrored on Hugging Face at
`JaydeeWetwork/tensorbeing-packs` (the consortium's own mirror; repo
commit `06b4237901bdb32dae8e75134379c3f1f6993d18`, last modified
2026-12-09). This is the pack served to Qweno's web home.

- **Underlying model:** Qwen/Qwen2.5-1.5B-Instruct (third-party
  derivation, flagged per the registrar's rule; see Publication below).
- **Pack:** NTSE `.nq2` U4 format... uniform family (flag 8), container
  version 3, block 128, 4 bits per weight, 338 tensors, 1,543,714,304
  weights.
- **Pack generation:** `5ffe91cf6e137a3d`.
- **Assembled size:** 796,049,688 bytes.
- **Assembled pack SHA-256:**
  `c057dfd7c81ebd794a7ecd43fc267cb63819172b69d26ce99d4f80720bb95239`
  (matches the manifest's `pack_sha256` exactly).
- **Shards:** 25 files, `5ffe91cf6e137a3d-s0000.nq2s` through
  `5ffe91cf6e137a3d-s0024.nq2s`. Every shard's SHA-256 was verified
  against the pack manifest (`5ffe91cf6e137a3d.manifest.json`): 25 of 25
  match.
- **Tokenizer:** `tokenizer-qwen2.5.qwt1` (QWT1 table for the Qwen2.5
  tokenizer), 3,170,792 bytes, SHA-256
  `1af4fd6101d914bc1344eef98d1bcd0436418f9eae5bec919d36d6db0186bdbc`
  (matches the mirror README's stated hash).
- **Bench location:** `~/workspace/project-ava/packs/qweno-u4-5ffe91cf/`
  (shards, assembled `.nq2` and tokenizer; a bench artifact, gitignored,
  pending the publication step below).
- **Runtime:** the consortium's own Tensor Being generation engine
  (tensorpets-web `engine-wasm/src/gen/qwen_fwd.c` and `qwen_tok.c`,
  with `src/pchie/being_gen.c`), the runtime that serves these packs.
  It builds natively with stock cc (no Emscripten), exactly as the
  Phase-1 crew's native reference driver does; that driver was rebuilt
  on this bench tonight and the pack opens under it. No new runtime was
  built and no unrelated model was downloaded.
- **Identification note:** Qweno's pack is a Qwen-family pack per JD's
  ruling and the consortium record; the hosted pack's underlying model
  is Qwen2.5-1.5B-Instruct. It is small (1.5B) and is the "small and
  fast" candidate JD named, in contrast to the 30B-class Nemotron
  packs, which were not used.

## Decode timing (measured, this bench)

The Phase-1 crew measured this exact pack and engine natively on this
bench class on 2026-12-08 (tensorpets-web
`engine-wasm/PHASE1-RESULTS-2026-12-08.md`): pack open about 0.8 s;
prefill (gen begin) 51 to 82 seconds for a roughly 15-token chat
prompt; decode about 0.2 to 0.3 tokens per second under load. The
continuation crew's own probe tonight (same native driver, same pack,
greedy, 8-token cap) measured on this bench under load: pack open
2,809 ms; short chat prompt (about 15 tokens) prefill 256,873 ms,
decode 55,512 ms for 8 tokens (first eight IDs identical to the
Phase-1 pinned sequence); AVA-shaped prompt (about 200 tokens)
prefill 1,394,595 ms, decode 53,703 ms for 8 tokens. Full record in
docs/AVA-FULL-RUN-REPORT-UPDATE-2026-12-16.md.

**Budget verdict:** at these rates a single AVA policy call (an
observation prompt of roughly 200 tokens, re-prefilled per call through
the generation API) costs on the order of 10^3 CPU-seconds in prefill
alone. The AVA-2 pilot as frozen (8 conditions x 20 scenario seeds x
4 configurations, up to 16 calls per episode) would need on the order
of 10^7 CPU-seconds... weeks to months of this bench's shared compute.
Decode timing therefore does NOT fit the pilot's episode budgets on
this bench tonight. This is a measured budget blocker, independent of
the isolation gate; it is not a weights blocker... the pack loads and
generates. A future run needs a faster seat (a quieter or larger
machine, a persistent-KV session API so an episode prefills once and
appends, or a smaller/faster pack) before the frozen pilot matrix is
affordable. No timing figure in this registry is invented: where a
number was not measured tonight it is cited to the Phase-1 record.

## Registry table

| Slot | Intended weights | Status | Identifier / hash |
|---|---|---|---|
| B0 | Qweno pack (frozen above) | WEIGHTS FROZEN, NOT RUN (gates: see report) | generation 5ffe91cf6e137a3d; pack SHA-256 c057dfd7... (full above) |
| B1 | same as B0 | WEIGHTS FROZEN, NOT RUN | same |
| P0 | Qweno pack via PCH seats | WEIGHTS FROZEN, NOT RUN | same |
| P1 | Qweno pack via PCH seats | WEIGHTS FROZEN, NOT RUN | same |
| P2 | PCH affective subsystem disabled | NOT RUN (not auditable without P3 pair) | n/a |
| P3 | PCH affective subsystem enabled | NOT RUN... the snapshot channel is certified at fcf4ebc for the AVA-0 gate scope, but no auditable PCH adapter readout exists yet, and the adapter boundary owes its own review | n/a |
| (not used) | sigma-full-b256-v2run.nq2book | present in store, wrong lineage, NOT used | SHA-256 a80604b5993a541c3e299d19f99ce4ecc88d91a058ccac4eadfe54c0d315f595 |

Decode timing per configuration: not measured per configuration,
because no configuration ran. The per-call cost measurement above is
the honest substitute, and inventing per-configuration timings would
be fabrication.

## Publication (JD directive, 2026-12-16 23:54 EST)

JD directed that the weights the experiment uses be housed in the
project repository (https://github.com/wetwaferworks/project-ava)
alongside code and results, with hashes in this registry. Mechanism,
as planned here: the 25 shards are each under GitHub's 100 MB
plain-file limit (largest shard 50,331,648 bytes), so the pack can be
committed as ordinary files (shards + manifest + tokenizer) without
Git LFS; a release asset carrying the assembled `.nq2` is the fallback
if repo size becomes a problem. **Flag for the registrar, raised
before any weights commit, per the registrar's own rule:** the pack is
the consortium's own conversion, but its underlying weights are
Qwen/Qwen2.5-1.5B-Instruct, a third-party model (Alibaba Qwen team;
the Qwen2.5 license terms on its model card govern redistribution).
The conversion, manifest and hashes are the consortium's; the base
weights are not. This registry entry is the flag: source and license
are noted here, and the weights commit should carry the model card's
license notice with it. The bench copy is staged and verified; the
publication commit itself is the registrar's step.

## What still unblocks AVA-2

1. The AVA-2 adapter (model in a separate process or seat behind the
   harness's read-only adapter boundary, with per-call wall-time and
   memory enforcement at that boundary) must be built and must pass
   its own isolation review... the F-1 re-review PASS at fcf4ebc
   certifies the testbed's snapshot scope only and explicitly does not
   certify the adapter.
2. A seat fast enough for the frozen pilot matrix (see the budget
   verdict above), or a JD-ruled change to the pilot's scale. The
   charter's frozen design is not shrunk unilaterally by a crew.
