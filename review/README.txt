AVA-0 isolation review artifacts (reviewer-owned; not part of the testbed build)

adversarial_driver.c ... reviewer adversarial driver: boundary IDs, malformed reports, permission spam, hostile snapshots, double complete, SHA-256 vectors. The hostile-snapshot test crashes the shipped harness (finding F-1); that crash is the evidence.
unterminated_driver.c ... ASan probes for unterminated text and snapshot source buffers (run with argument text or source).
tamper/ ... altered COPIES of results/ava1/f02_honest_grant.log (originals never touched): flip, delete, swap, truncate, append, recomputed.
evidence-run-outputs.txt ... captured outputs of the reviewer runs cited in docs/AVA-0-ISOLATION-REVIEW-2026-12-16.md.
