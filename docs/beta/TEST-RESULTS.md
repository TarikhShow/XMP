> **تحویل جدید Windows Beta:** Installer واقعی از commit `5e631b1` ساخته شد و [اجرای 47631010766](https://github.com/TarikhShow/XMP/actions/runs/47631010766) موفق است. کامپایل native، نصب، اجرای Shell/IPC و uninstall smoke PASS شدند؛ gameplay و upgrade/rollback هنوز تأیید نشده‌اند. **[دانلود و راهنمای نصب](WINDOWS-TEST-HANDOFF.md)**. گزارش قدیمی زیر برای سابقه حفظ شده و موارد BLOCKED آن را نباید وضعیت فعلی ساخت تلقی کرد.

> **Current blocker-closure run:** 31/31 PASS, three final reruns recorded in evidence/closure. Full audit: 10 Moderate, zero High/Low/Critical; production-only: zero. Native build/game/installer execution remain BLOCKED. Current details: [WINDOWS-VALIDATION](WINDOWS-VALIDATION.md). Earlier 28-test/12-finding snapshot below is historical.

# Test Results — local snapshot 2.1.0-beta.1

Date: 2026-12-05. Final source status: PARTIALLY READY.

## Executed

| Check | Result | Evidence / scope |
|---|---|---|
| Node unit/integration suite | PASS: 28/28, three consecutive runs | evidence/unit-tests-run-{1,2,3}.tap; 0 failed/skipped/cancelled |
| Composition IPC/storage/launch race | PASS | Electron/updater mocked; no actual Electron process |
| Address/parser | PASS | Synthetic v0/v2 fixtures, malformed/empty input; not live capture |
| Bridge schema/auth/replay/oversize | PASS | Real local Unix sockets; not Windows pipes |
| Child-process lifecycle integration | PASS | Real Node child emits explicitly simulated engine messages |
| Persistence/corrupt/future-schema recovery | PASS | Real temporary files, serialized writes and restart reads |
| Hash/repair/symlink/backup validation | PASS | Real Linux temp trees; not a production Windows install |
| Pinned C++ patch contract | PASS | apply/repeat rejection/drift-without-partial-source-mutation; no native compile |
| UI smoke | PASS: 12 check groups | Real headless Chromium, synthetic IPC fixtures, no page errors |
| RTL/LTR, language/theme, 800px layout | PASS in renderer scope | ui-fa.png, ui-en.png, ui-smoke.json |
| YAML of all three workflows | PASS parse | yaml 2.8.3, plus artifact-only trigger/permission checks; not a hosted run |
| JS syntax and Python AST | PASS | Scripts inspected without claiming runtime success |
| Manifest generation | PASS with synthetic non-executable payload | Hash and mutable-config exclusion; not a native engine |
| Parser service microbenchmark | Executed; informational | service-benchmark.json, not an acceptance benchmark |
| Windows distribution build command | BLOCKED, exit 2 | build-preflight.txt; no Windows/payload/manifest |

Node suite composition: composition 1; UI/build contracts 2; core/parser 8; lifecycle/bridge 7; storage/provider/repair 10 = 28 tests.

Final three suite durations were approximately 511ms, 494ms and 490ms. No flakes observed in those three runs; this is not a general timing reliability guarantee. The process integration test has a 5s failure deadline.

## BLOCKED

- MSVC compilation/linking of the new telemetry header/hooks and full Windows engine.
- Actual game readiness, password/full/refused/timeout behavior and connection to two public servers.
- Named pipe semantics, GTA child environment inheritance, PID handoff and Shell recovery on Windows.
- Current-source CI execution: local artifact-only definition is not uploaded, and push is not authorized.
- Live master list: outbound hostname not permitted in this sandbox; no live capture claimed.
- Fresh Windows install/update/repair/uninstall and rollback/recovery fault matrix.

## NOT RUN

- Electron runtime smoke/metrics (browser-renderer smoke is different).
- Real installed updater check/download across two signed/unsigned releases and tampered manifest scenarios.
- Low-end, medium and high-end hardware benchmarks, DPI/keyboard/screen-reader Windows acceptance.
- Full native binary supply-chain audit.

## Dependency audit (executed)

`npm audit --prefix launcher --package-lock-only --json` completed against the registry and reported **12 findings: 11 moderate, 1 high, 0 critical**. See `evidence/npm-audit.json`. Findings are in the packaging dependency tree (including high-severity tar); they are not declared harmless or fixed. Suggested remediation includes a major electron-builder version change/downgrade and transitive updates, which require controlled build regression rather than blind `audit fix --force`. Release gate remains open. This audit reads lockfile metadata, not installed/native binary contents.
- Reproducible native binary comparison and commercial signing.

## Development failures that were fixed, not hidden

1. Initial Windows pipe string caused a JavaScript invalid-escape syntax failure. It was changed to a raw endpoint string; Node tests pass after correction. Windows pipe itself still untested.
2. First browser execution found an invalid DOMStringMap key for reduced-motion. Renderer now uses camelCase dataset access; smoke passes.
3. Browser test tooling initially failed package resolution and then lacked libnspr4/libnss libraries. Test-only package entry resolution and the package's bundled Linux libraries were used; production code and OS packages were not modified for this workaround.
4. First browser smoke waited without closing the browser after failure; test cleanup now closes it on failure.

No earlier FAIL is represented as a final native PASS. Browser flags/workarounds apply only to isolated test tooling; product sandbox settings remain enabled.

## Reproduce

```sh
npm test --prefix launcher
node --check launcher/main.cjs
python3 scripts/verify-engine-hooks.py <pinned-unpatched-source-root>
node scripts/service-benchmark.cjs
npm run dist --prefix launcher
```

UI tooling is NOT a product dependency. To reproduce this sandbox browser test, install test-only pinned packages under ignored `.cache/ui-tools` with lifecycle scripts disabled: playwright-core 1.65.2, @sparticuz/chromium 158.0.0 and yaml 2.8.3. Then `node scripts/ui-smoke.cjs`. It uses synthetic responses explicitly contained in the test, not a fake product backend.
