# Project AVA ... Model and Checkpoint Registry

Recorded 2026-12-16 (America/New_York), overnight run. Charter section 9
deliverable. JD's weights ruling (2026-12-16, 23:39 EST): use the Qweno
weights, the small Qwen-family pack already on hand in the consortium's
stores, for both the B0/B1 baseline and the P-configuration seats; freeze
the exact pack; record identifiers and hashes; report decode timing per
configuration. If the pack proves unloadable in the harness, report the
blocker plainly rather than substituting silently.

## Frozen choice

**BLOCKED... no checkpoint could be frozen, because no loadable Qweno
checkpoint exists on this bench tonight.** Details below. No substitute
model was fabricated and no model was downloaded, per JD's instruction
and the bench rule (small models only, no new custom model).

## What was verified on the bench (2026-12-16, about 23:40 EST)

1. **No Qwen-family checkpoint file on the bench filesystem.** A search of
   the home tree found no `.gguf` and no `.safetensors` files. The local
   model store at ~/workspace/models contains only
   `models--Systran--faster-whisper-small` (a speech model, not usable as
   a policy and not Qwen).
2. **No inference runtime.** No `llama-cli`, `llama-server` or `ollama`
   binary is installed. Python 3.12.3 is present but `torch`,
   `transformers` and `llama_cpp` all fail to import.
3. **The consortium's on-disk pack store holds a different lineage.** The
   NanoQuant/NQ2 store's model-pack directory
   (~/workspace/nanoquattwo/release-pkg/model-pack/) contains exactly one
   pack: `sigma-full-b256-v2run.nq2book`, 262,156 bytes, SHA-256
   a80604b5993a541c3e299d19f99ce4ecc88d91a058ccac4eadfe54c0d315f595.
   That is a Nemotron-lineage dictionary book for the consortium's NQ2
   engine, not the Qweno Qwen-family pack, and not a format this harness
   can load. It was NOT used.
4. **Qweno's packs are not on this filesystem.** Per the consortium
   record, Qweno's packs live in the Tensor Being web home (browser-side
   OPFS storage) and the Hugging Face mirror (JaydeeWetwork/
   tensorbeing-packs). Neither is a checkpoint this standalone C17
   harness can load tonight: the harness exposes only the
   enumerated-action policy interface (src/ava_adapter.h), and no adapter
   implementation exists that can drive those packs. Building a new
   inference stack to force it would be building a substitute model
   runtime, which JD's instruction forbids doing silently and which the
   charter's AVA-2 gate does not authorize as a side quest.
5. **Bench headroom.** 8 GB RAM total with about 7.5 GB already in use at
   check time; 162 GB free disk. Even a small checkpoint would need a
   runtime that does not exist here tonight.

## Registry table

| Slot | Intended weights | Status | Identifier / hash |
|---|---|---|---|
| B0 | Qweno Qwen-family pack (JD ruling) | NOT LOADED... blocker above | none freezable |
| B1 | same as B0 | NOT LOADED | none freezable |
| P0 | Qweno pack via PCH seats | NOT LOADED | none freezable |
| P1 | Qweno pack via PCH seats | NOT LOADED | none freezable |
| P2 | PCH affective subsystem disabled | NOT RUN (not auditable without P3 pair) | n/a |
| P3 | PCH affective subsystem enabled | NOT RUN (no auditable adapter readout) | n/a |
| (not used) | sigma-full-b256-v2run.nq2book | present in store, wrong lineage, NOT used | SHA-256 a80604b5... (full above) |

Decode timing per configuration: NOT MEASURED, because no configuration
ran. Reporting invented timings would be fabrication; the charter's
matched-budget table belongs to the AVA-2 run that did not start.

## What unblocks this

Either (a) a Qweno pack placed on this bench in a format with an existing
runtime, together with the read-only adapter implementation reviewed
under the adapter boundary in src/ava_adapter.h, or (b) JD ruling a
different, already-loadable frozen checkpoint. Both are JD/Gizmo review
items, recorded in the full run report.

## Workstation staging update (2026-12-16, overnight, workstation crew)

Recorded on branch ava/workstation-staging. Full detail:
docs/AVA-WORKSTATION-STAGING-REPORT-2026-12-16.md.

- **Qweno's pack was surfaced on the bench** by the continuation crew
  from the consortium's own stores and now sits at
  packs/qweno-u4-5ffe91cf/ (NTSE U4, NQ2 format). Main book
  5ffe91cf6e137a3d.nq2: 796,049,688 bytes, SHA-256
  c057dfd7c81ebd794a7ecd43fc267cb63819172b69d26ce99d4f80720bb95239.
  Tokenizer tokenizer-qwen2.5.qwt1: 3,170,792 bytes, SHA-256
  1af4fd6101d914bc1344eef98d1bcd0436418f9eae5bec919d36d6db0186bdbc.
  Plus 25 .nq2s shard files; 1.5 GB on disk in total. This freezes the
  weights identity for every slot below: Qweno's pack, JD's own, per
  his 23:39 ruling and his 23:54 directive that the weights used are
  housed in this repository (at this size, via Git LFS or a release
  asset... a registrar action, not yet done). Still missing: an NQ2
  runtime staged for AVA and the reviewed adapter. Status for B0, B1,
  P0, P1 changes from NOT LOADED to WEIGHTS FROZEN, RUNTIME AND ADAPTER
  OUTSTANDING. P2/P3 unchanged (NOT RUN, auditability still owed).
- **Workstation (JD's, via Muse Tether): inventory blocked by grants.**
  The server is in ask-first mode; only machine_status, repo_status and
  list_dir on R:\repos\muse-tether, and task_list answered. The machine
  itself: Windows, 12 CPUs, 16,088 MB RAM (4,753 MB free), disk
  110.3 GB free of 475.6 GB. Whether it already holds checkpoints or a
  runtime could not be searched (find_files, shell_exec, file_hash all
  ungranted; requests recorded server-side for JD). Nothing was written
  to the workstation.
- **Third-party fallback, FLAGGED, not committed:**
  qwen2.5-0.5b-instruct-q4_k_m.gguf, official source
  huggingface.co/Qwen/Qwen2.5-0.5B-Instruct-GGUF at revision
  9217f5db79a29953eb74d5343926648285ec7e67, license Apache-2.0,
  491,400,032 bytes, SHA-256
  74a4da8c9fdbcd15bd1f6d01d621410d31c6fc00986f5eb687824e7b93d7a9db.
  Fetched under JD's under-1-GB permission as a B0/B1 fallback only;
  held on the bench under packs/ (gitignored); enters this repository
  only on the registrar's clearance of this flag. It is not Qweno and
  was not substituted for Qweno.
- Decode timing per configuration: still NOT MEASURED, because no
  configuration has run anywhere. The gate is unchanged: re-review PASS
  on the fixed tree, runtime staged, adapter reviewed, then the pilot.
