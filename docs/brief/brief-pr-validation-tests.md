# Brief: unit tests that validate the changes that the following PRs were implementing: PRs 140, 139, 138, 137, 136, 135, 134, 133, 132

Add unit tests validating the fixes landed (or proposed) by PRs 132–140, in the existing `tests/` GoogleTest harness (`cmake -S tests -B tests/build && cmake --build tests/build && ctest --test-dir tests/build`, run by `.github/workflows/unit-tests.yml`). Tests for merged PRs (132, 134, 135, 136) go on main; tests for open PRs (137, 138, 139, 140) go on their branches. Kernel-coupled fixes are covered by extracting pure helpers the real code calls, not by shimming the kernel. PR 133 is excluded (see premise corrections).

Premises corrected against today's code (base `2078cf8`):
- PRs 132, 134, 135, 136 are merged on main. PRs 137, 138, 139, 140 are still open — their fixes are not on main, so a test on main cannot validate them yet. PR 139 is stacked on 138.
- PR 133 is closed and `rwnx_cfgfile.c` was deleted on main (`be53220`, #69; all callers `#if 0`). There is no parser left to test; 133 is out of scope.
- Most of these fixes are kernel-coupled (skb, spinlocks, kthreads, cfg80211, netlink, USB), which the #69 harness explicitly keeps out of scope (`tests/CMakeLists.txt` comment). `rwnx_platform.c` includes the whole driver header graph, so the #136 parsers cannot be compiled unmodified in the harness either. The work therefore extracts the pure decision/parsing logic into helpers the real code calls and tests those; fixes with no pure-logic core (lock ordering, kthread teardown, timer sync) get structural checks only, recorded as such in `## Progress`.

## Guardrails
- No behaviour change to driver code to make a test pass; tests validate the fix as landed — `user, 2026-12-28`
- Kernel-coupled code stays out of the GoogleTest harness unless the user approves a shim layer or an extraction — `tests/CMakeLists.txt` (#69 precedent)
- Do not resurrect `rwnx_cfgfile.c` or its test harness — `be53220` (#69)
- Don't add in-code comments unless they add real value for the reader — `CLAUDE.md` 2026-08-27
- Commit code and brief together by pathspec; don't push — `implement` §4

## Goal
- [x] `ctest` runs a test target covering the #136 userconfig parser bounds (over-long command/value truncated, NUL preserved) — check: `ctest --test-dir tests/build -R <target> --output-on-failure`; expected to fail: no such target exists
- [x] `ctest` runs a test covering the #135 keep-alive duplicate-attribute and channel-index fixes — check: `ctest --test-dir tests/build -R <target>`; expected to fail: no such target exists
- [x] `ctest` runs a test covering the #134 private-command validation fixes — check: `ctest --test-dir tests/build -R <target>`; expected to fail: no such target exists
- [x] `ctest` runs a test covering the #132 RX-pool fix — check: `ctest --test-dir tests/build -R <target>`; expected to fail: no such target exists
- [x] `ctest` runs tests covering the #137, #138, #139 and #140 fixes on the branches that carry them — check: `ctest --test-dir tests/build` on each open PR branch; expected to fail: no such targets exist, and the fixes are absent from main
- [x] Existing suite stays green — check: `ctest --test-dir tests/build` (regression guard, green today)
- [x] Driver still builds with no warnings — check: `make -C drivers/aic8800` (regression guard, green today)

## Progress
- Approved by user, 2026-12-28. Base: `2078cf8` (main; open-PR branches at their heads).
- #136 done (`489df47` fdrv, `a6fc30f` aic_load_fw) — `ctest` 3/3 on main; unguarded parser stack-overflows under ASan in a scratch copy.
- #135 done (`c040b49`) — `ctest` 4/4 on main.
- #134 done (`4ab0fa4`) — `ctest` 5/5 on main (efuse usrdata parser + `command_strtoul` only; other #134 fixes are `argc` guards and the `kzalloc` one-liner, not extracted).
- #132 done (`a7bb33d`) — `ctest` 6/6 on main; pool take/return tested, the `mdelay` removal itself is a deletion with no logic to test.
- #137 done (`0968561`, local branch only) — `ctest` 2/2; bcmc/txpower extracted, staloss lock ordering structural.
- #138 done (`93d09ee`, local branch only) — `ctest` 1/1; three bound predicates extracted.
- #139 done (`9ad871d`, local branch only, rebased on 138) — `ctest` 2/2; monitor predicate extracted, flush/deinit/purge structural.
- Review, round 1: 0 dispatches (main-loop direct review of `2078cf8..HEAD` + branch diffs) — 1 confirmed finding fixed (138 `remaining < 14` underflow guard, `93d09ee`; 139 rebased and re-verified). No other actionable findings.
- #140 done (`f249748`, local branch only) — `ctest` 2/2; DOWN-branch sleep structural (no pure logic).
- Divergences: structural `rg`-style checks (via shell scripts in ctest) stand in for behavioural tests where the fix is lock/kthread ordering (139 flush/deinit, 137 staloss, 140 DOWN sleep). Branch work is committed locally, not pushed (`implement` §4). Branch test skeletons duplicate main's `tests/` infra and will need reconciliation at merge.
- Decisions (user, 2026-12-28): scope = merged PRs on main plus tests on each open PR branch; approach = extract pure helpers (no kernel-API shim layer); #136 = extract parser + `rwnx_atoi`; `build-check.sh` test dropped from scope.
