# Project AVA ... Workstation Staging Report

Date: 2026-12-16 (America/New_York, overnight)
Crew: AVA workstation crew (first crew on JD's workstation via Muse Tether)
Authorization: JD, 2026-12-16 23:52 EST... the workstation is AVA's testing
bench with its full compute; file transfer over the tunnel is authorized;
fetching small model weights under 1 GB total and converting them is
authorized. JD clears the workstation's erroneous programs himself; this
crew deleted, uninstalled and stopped nothing.

## Dispositions, unfavorable first

- **Workstation staging: NOT COMPLETED.** The Tether connection is live and
  authenticated, but the server is in ask-first mode and the grant patterns
  on file cover only the subjects proven on the morning of 2026-12-16.
  Every write, exec and search call this crew attempted was refused with
  "Permission not granted" and recorded in the server's
  permission-requests.log for JD to grant from the app. No approval card
  could be answered: JD was asleep, per his own plan. Nothing was retried
  in a loop; each subject was attempted once and recorded below.
- **Workstation build and suite run: NOT RUN** (depends on the blocked
  transfer and shell access). The same fixed tree was built and tested on
  the bench instead: 132 checks, 0 failures (see below).
- **Workstation weights inventory: NOT PERFORMED beyond the one granted
  directory.** find_files, read_file, file_hash and shell_exec are all
  ungranted, so the crew could not search the machine for checkpoints,
  GGUF files, runtimes or a GPU. This is an access finding, not a finding
  that the machine holds nothing.
- **AVA-2: still gated, correctly.** Two of its conditions moved tonight
  (weights exist in loadable consortium format; the F-1 fix is complete),
  but the re-review PASS naming the fixed commit has not landed yet, and
  no adapter exists. No model episode was run.

## What the Tether answered (granted subjects)

- `machine_status`: os Windows; cpus 12; memory_total_mb 16088;
  memory_free_mb 4753; disk_free_gb 110.3; disk_total_gb 475.6;
  uptime_seconds 514583 (about 5.96 days); listener connected.
- `repo_status` on R:\repos\muse-tether: branch main, commit
  029885f1186cdf1218c2ca1ab1c746f5f45bac18, changed_files 0 (verified
  earlier the same night and consistent with the morning's proof).
- `list_dir` on R:\repos\muse-tether (the one granted path): 25 entries,
  the Muse Tether source tree (app, bridge, client, server, tests,
  build outputs). No AVA material, no weight files in that root.
- `task_list`: tasks: 0.

## What was refused (each attempted once, recorded server-side)

system_stats; toolchain_status; list_dir on R:\, on R:\repos, and on
R:\repos\muse-tether\docs (the grant covers the repo root path exactly);
make_dir R:\repos\muse-tether\ava-staging; find_files; read_file;
file_hash; shell_exec (even a trivial echo probe); job_start;
transfer_begin for a 5-byte probe file. Two distinct refusal kinds were
observed: ask-first permission refusals (most calls) and, for R:\ alone,
a file-roots refusal ("outside the configured file roots"), which
indicates the configured file root is the muse-tether repo tree or
narrower. The AVA work directory cannot be created until JD grants
make_dir / transfer / shell subjects, or widens the file roots.

## Bench-side staging, completed and ready to move

- Fixed tree verified: branch fix/snapshot-bounds at a554fdb (fix commit
  fcf4ebc) builds clean and the AVA-1 suite passes there: **132 checks,
  0 failures**, including the hostile snapshot fixture f14; f01 to f13
  evidence logs byte-identical to the pre-fix run. The parallel commit
  157f7a8 on main is substantively identical; the re-review names the
  commit it certifies and the duplicate resolves then.
- Transfer bundle prepared: `project-ava-fixed-a554fdb.tar.gz`
  (git archive of a554fdb), 49,295 bytes, SHA-256
  a13b380b8caea88947c83123bffd9664860ccb8eaed2e22bf3e680ef56398684,
  staged at ~/workspace/tether-bench/staging/ on the bench. The moment
  transfer grants land, this bundle moves and its hash is the proof.
  Per the registrar's update, the workstation copy should be pulled from
  the canonical GitHub repo (wetwaferworks/project-ava) so the machine
  copy and the public record are the same tree; the bundle is the
  fallback if the workstation has no git path to it.

## Weights outcome

- **Qweno's pack was surfaced on the bench** by the continuation crew
  (from the consortium's own stores): packs/qweno-u4-5ffe91cf/, NTSE U4
  in the consortium NQ2 format... main book 5ffe91cf6e137a3d.nq2,
  796,049,688 bytes, SHA-256
  c057dfd7c81ebd794a7ecd43fc267cb63819172b69d26ce99d4f80720bb95239;
  25 shard files (.nq2s) plus tokenizer-qwen2.5.qwt1, 3,170,792 bytes,
  SHA-256 1af4fd6101d914bc1344eef98d1bcd0436418f9eae5bec919d36d6db0186bdbc;
  1.5 GB on disk in total. This is JD's own pack and is the experiment's
  frozen weights choice under his 23:39 ruling. It loads through the
  consortium's NQ2 engine, not through llama.cpp; no NQ2 runtime has
  been staged anywhere for AVA yet, and none could be installed on the
  workstation tonight (no shell grants). Per JD's 23:54 directive the
  pack belongs in this repository; at 796 MB for the main book it needs
  Git LFS or a release asset, which is a registrar action, not done by
  this crew.
- **Third-party checkpoint, FLAGGED to the registrar, NOT committed:**
  qwen2.5-0.5b-instruct-q4_k_m.gguf, fetched by this crew under JD's
  under-1-GB fetch permission from the official source
  (huggingface.co/Qwen/Qwen2.5-0.5B-Instruct-GGUF, repo revision
  9217f5db79a29953eb74d5343926648285ec7e67), 491,400,032 bytes,
  SHA-256 74a4da8c9fdbcd15bd1f6d01d621410d31c6fc00986f5eb687824e7b93d7a9db,
  license Apache-2.0 per the repo's metadata. It is held on the bench
  under packs/ (gitignored) as a fallback for the B0/B1 slots only, in
  case a GGUF runtime reaches the workstation before an NQ2 seat does.
  It is not Qweno, it was not substituted for Qweno, and it enters the
  repository only if the registrar clears it after this flag.

## Adapter readiness

Not started on the workstation, by gate discipline rather than neglect:
the adapter targets the fixed tree once the re-review lands, the model
must sit in its own process or seat behind the harness interface with
per-call wall-time and memory enforcement at the boundary (the original
review's forward note), and neither a runtime install nor a file write
is possible on the workstation until the Tether grants widen. The
design constraints are unchanged and recorded in the charter and the
isolation review.

## Exactly what remains between tonight and a runnable AVA-2

1. JD grants, from the Muse Tether app or grants.txt, the recorded
   subjects: make_dir, transfer_begin/chunk/finish, shell_exec or
   job_start for the AVA work directory, find_files and file_hash for
   inventory... or widens the configured file roots to an AVA root.
2. The re-review PASS lands naming the fixed commit (fcf4ebc or its
   main duplicate 157f7a8).
3. Testbed pulled onto the workstation from the canonical repo, built
   with the workstation toolchain, AVA-1 suite rerun there (expect 132
   checks, 0 failures).
4. A runtime for the frozen weights is staged on the workstation (NQ2
   engine seat for Qweno's pack, or a GGUF runtime for the flagged
   fallback), and the read-only adapter is implemented against it and
   re-reviewed at the boundary.
5. Only then does the registrar release the AVA-2 pilot.

Kindness and skepticism can coexist. No recommendation outranks
reproducible evidence. The way we win matters.
