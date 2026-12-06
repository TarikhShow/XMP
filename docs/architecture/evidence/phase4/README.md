# Phase 4 evidence provenance

Primary result: `validation.json`. Final real MSVC run: 47667788619. Final real Windows artifact inspection: 47669541511.

- `final/{baseline,patched,ipc}/validation.json`: Windows-generated summaries, received through real GitHub check annotations. Baseline intentionally does not run XMP-only tests; its default BLOCKED native fields do not negate patched/independent test success.
- `final/*/*-run.log`: exact Windows executable output (real OS IPC, simulated engine handler; GUI/coordinator fixtures remain simulated).
- `final-collected-evidence.json`: complete reassembled numbered annotation record from Windows-side download of the actual final artifacts. Includes independently recomputed hashes/PE fields and selected actual log lines.
- `final-collected-annotations.json`: raw GitHub API annotation objects used for that reconstruction.
- `final/*/selected-*`: selected lines/excerpts, not complete original compiler/PE/project logs. Project fragment is labeled `.excerpt.txt`; it is not a buildable replacement project.
- Root `baseline/` and `patched/` directories describe earlier run 47665876485, including original duplicate export evidence. They are NOT the corrected final binaries.
- Earlier grouped/individual annotations may have been truncated by GitHub's 4096-character message limit. Inventories affected by this are named `annotation-excerpt.txt`, not JSON. Original complete logs/inventories remain in original run artifacts.
- `run-*.json`, `*artifacts.json`: actual GitHub run/job/artifact metadata; no signed download URLs/credentials are retained.
- `node-original-workflow-policy-failures.log`: original local 39/41 result before explicit policy-test updates. `final-node-summary.log` records 42/42 afterwards.
- Local coordinator/menu/source contracts are explicitly SIMULATED; they do not replace the real Windows outputs above.

The full original MSBuild console/file logs, compiler /Bv logs, dumpbin logs, generated project, binary inventories and executables are uploaded in the linked GitHub artifacts (seven-day retention). Those large generated files are intentionally not committed. This Linux sandbox cannot directly follow the Azure download redirect; Windows artifact collection was actually executed instead.

No GTA/gameplay evidence or screenshot exists here. See the Phase 4 report for authorized-machine requirements and remaining blockers.

Extracted text files use LF line endings with trailing whitespace normalized for Git. Raw annotation JSON preserves the original message content as escaped strings; no result text or hashes were invented or altered.
