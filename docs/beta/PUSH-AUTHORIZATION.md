> **تحویل جدید Windows Beta:** Installer واقعی از commit `5e631b1` ساخته شد و [اجرای 47631010766](https://github.com/TarikhShow/XMP/actions/runs/47631010766) موفق است. کامپایل native، نصب، اجرای Shell/IPC و uninstall smoke PASS شدند؛ gameplay و upgrade/rollback هنوز تأیید نشده‌اند. **[دانلود و راهنمای نصب](WINDOWS-TEST-HANDOFF.md)**. گزارش قدیمی زیر برای سابقه حفظ شده و موارد BLOCKED آن را نباید وضعیت فعلی ساخت تلقی کرد.

# Windows artifact build — pre-push authorization review

Date: 2026-12-05. Product status **PARTIALLY READY**. Workflow policy review: **PASS (local/static scope)**. No push, dispatch, Release, tag publication or account-setting change performed.

## Decision

Prepared for an explicit, scoped authorization to push **only** `arena/9b9dce2f-xmp` and, if authorized, dispatch **only** `.github/workflows/build-desktop.yml` at that branch. This is not proof of a working Windows build or an authorization to publish a release. Repository visibility is **public**: pushing source makes the source changes publicly visible, even without a Release.

Do not execute the commands below until authorized. Re-fetch/recheck the remote immediately before any future push; if the branch moved or a normal fast-forward push is rejected, stop. Never force.

## Workflow review, beginning to end

| Requirement | Result / implementation |
|---|---|
| Allowed trigger only | `workflow_dispatch` only. All three checked-in workflows are now manual-only, including the old dummy installer compile test; pushing the proposed tree does not auto-trigger a build |
| No Release creation/edit | No release/API mutation command; `contents: read`, no write permission; builder uses `--publish never` |
| No tag creation/update | No tag command or tag trigger; proposed push explicitly disables followTags |
| No other branch/file pushed by CI | No git push in workflow or invoked local build scripts; checkouts do not retain credentials |
| No Stable/Beta publishing | Build prerelease-named files only; no upload to GitHub Releases/npm; artifact storage is separate |
| Secrets / signing | No `${{ secrets.* }}` references, custom PAT, certificate, account or environment secret requested. Code-signing auto-discovery disabled |
| Token handling | Implicit read-only checkout token is used transiently by the official checkout action; both checkouts have persist-credentials=false. Actions artifact/cache runtime credentials remain platform-managed. No environment/token dumps or command tracing are enabled |
| Action supply chain | Five official actions pinned to exact commit SHAs, resolved via read-only GitHub API during review; upstream engine SHA pinned |
| Toolchain | VS2026/v145 and Windows SDK preflight; explicit Premake/MSBuild exit checks. Shell/package x64; compatible GTA engine x86 |
| Failure preservation | No continue-on-error, failure-swallowing build fallback, or success-forcing exit. Always-run reporting/uploads do not reset prior failed job status |
| Artifact identity | `XMP-2.1.0-beta.1-Windows-x64-<run_id>-<attempt>-unvalidated`, separate versioned diagnostics, retention 7 days |
| Incomplete output | Report lists missing/empty outputs, actual engine/Shell/native/installer step outcomes, smoke statuses and checksums; a previously successful job with incomplete output fails the report step |
| No fake success | Completeness means file/stage bookkeeping only, not binary authenticity or gameplay. Every archive remains `UNVALIDATED_NOT_A_RELEASE`; game acceptance stays blocked. Failed jobs may upload partial files strictly as unvalidated diagnostic evidence |

### Sequence and actual resources

One GitHub-hosted `windows-2025-vs2026` job, timeout 180 minutes. Repository read, upstream checkout read, Actions cache read/write and artifact upload/storage are used. No self-hosted runner, service purchase, custom backend, production environment, OIDC permission or repository-write scope is required. Runtime and storage consume the account's applicable Actions quotas; no billing/free-capacity guarantee is made.

Stages: two pinned checkouts → toolchain preflight → Python 3.12/Pillow 12.0.0 → branding/update-policy/bridge patches → Node 22.22.3/npm ci/tests/audit → DirectX/CEF/data → explicit x86 MSBuild → compose/manifest → native emitter/named pipe smoke → x64 Electron/NSIS package → disposable-hosted-runner install/uninstall smoke → outcome/checksum report → diagnostic and unvalidated artifact uploads.

Native install/uninstall smoke rejects self-hosted runners and uses a unique runner-temp directory. It does not prove actual Electron boot, game, repair/upgrade/recovery, shortcuts or AppData retention. Existing test target contains neither Persian characters nor spaces; that path matrix remains NOT RUN, not implicitly passed.

Network access on the Windows runner is required for GitHub Actions, registry.npmjs.org, Python packages, upstream CEF/DirectX/net data/font/Discord dependencies and builder/Electron binaries. Current sandbox outbound restrictions do not describe the hosted runner.

### Limits of the security conclusion

This is an audited configuration, not a proof that all third-party binaries/actions/dependencies can never misbehave. The remaining **10 Moderate packaging findings**, mutable DirectX/net asset provenance and native-runtime gaps remain OPEN in DEPENDENCY-REVIEW.md and WINDOWS-VALIDATION.md. No suppressions or release waiver were added. The audit gate fails on High and reports Moderate; it does not declare the release tree vulnerability-free. No account secrets are deliberately provided to downloaded build code, but platform runtime tokens necessarily exist on an Actions runner.

## Git/provenance — entry and correction

- Entry branch: `arena/9b9dce2f-xmp`; HEAD/checkpoint `97129afe71a20cf80d965afa9f0d8ea6a0bbb2b9`, object present; working tree clean.
- Fresh read-only fetch found origin/current branch at `52a9f708ecd6ff8942cb175d4e2bd5936bb69010` and origin/main at `6eb46c4a0d54fcf4b0dc783ba560d52d7d51bd8c`.
- At entry: 5 local-only commits and 10 remote-only commits, merge base `6eb46c4`. A direct push then would have been non-fast-forward.
- Preservation snapshot `560a23c` had kept supplied Beta files but had not inherited the 10 remote development commits. That ancestry defect is now repaired by **ordinary local merge `d427637`**, with parents `645dfd0` (local) and `52a9f70` (remote).
- Fifteen add/add/content conflicts were resolved explicitly to the reviewed Beta versions; all nonconflicting remote assets remained unchanged. The merge's complete tree was verified byte-for-byte identical to `645dfd0` before committing. The remote history was added as ancestry, not overwritten or force-replaced. Full resolution file list is in evidence/authorization/merge-resolution.txt.
- `97129af` and `52a9f70` are now both ancestors. A normal push can fast-forward the last observed remote head. No main branch movement occurred.

### Missing historical checkpoints

`f6b038b` and approved-baseline object `344ed03a2601e3fc69ffd421efe0e5856d0ef8a4` remain absent after fetch. They are not present in reachable local/remote history. The available baseline documents describe them, but text references are not commit objects and cannot establish ancestry or exact tree identity.

What is provable: the earlier mission entered with Git rooted at initial commit plus supplied untracked source; its preservation commit was `560a23c`. The current object database contains the 10 fetched remote commits and the listed local commits. Why the earlier platform/workspace transfer lacked the historical objects cannot be determined from Git evidence; no deletion/reset cause is asserted. This merge preserves the actual available remote history; it does not recreate or authenticate missing historical commits.

### Available local development commits to transmit

- `560a23c`: supplied workspace snapshot.
- `b16a634`: dependency remediation.
- `0d1821e`: Windows gates/native/installer preparation.
- `186c731`: mutable-data preservation/failure evidence.
- `97129af`: blocker-closure report.
- `645dfd0`: current Workflow hardening, metadata and tests.
- `d427637`: ancestry-preserving merge of existing origin development history.
- Final authorization documentation/evidence checkpoint (exact hash in final handoff and conversation).

These are new to the last observed origin branch. The 10 remote-only commits already on GitHub are retained, not re-published as rewritten versions. No tags are included.

## Exact proposed file set and commands

`PUSH-FILES.txt` lists **104 changed paths (no deletions)** in the full name-status tree difference against observed origin `52a9f70`, including this report, tests and evidence. It is NOT just this turn's diff: publishing the branch also transmits previously local Beta work. `evidence/authorization/local-tracked-files.txt` lists all **127 paths** in the proposed final tracked tree. Build outputs, node_modules, .cache and artifacts are ignored and not included in Git.

After explicit permission, and only after checking the remote still matches the reviewed base:

```sh
git fetch origin
git merge-base --is-ancestor origin/arena/9b9dce2f-xmp HEAD
git -c push.followTags=false push origin arena/9b9dce2f-xmp:refs/heads/arena/9b9dce2f-xmp
```

No `--force`, `--all`, `--mirror` or tag refspec is allowed. Authorization does not extend to main or other branches.

If dispatch is explicitly authorized too, verify the newly pushed workflow content at that ref before:

```sh
gh workflow run build-desktop.yml --ref arena/9b9dce2f-xmp
```

The remote API currently lists Desktop workflow ID `442394985` as active. Default branch is main, whose observed tree contains only README.md. Dispatch acceptance for the updated branch has **not** been tested; registration is not proof that GitHub will accept that dispatch/default-branch combination. If refused, stop and report the error; do not change main/default-branch settings or invoke the legacy publishing workflow as a workaround.

## Validation and current delivery state

- **PASS:** 35 local Node tests, including structural YAML policy, pinned actions/credential controls, all-workflow trigger policy and failed/incomplete artifact-report scenarios.
- **PASS:** JS syntax / diff whitespace review; ancestry checks and merge-tree equivalence.
- **NOT RUN:** GitHub workflow/dispatch, hosted Actions expression execution, PowerShell/MSVC/NSIS execution in this mission.
- **BLOCKED pending authorization/runtime:** actual engine compile, x64 Shell package, Installer generation/install/uninstall, native named pipe, real Electron launch, repair/recovery and Persian/space-path Windows tests.
- **BLOCKED without lawful GTA:** actual gameplay and public server connections. Synthetic fixtures are never a replacement.
- Windows Installer file, size and SHA-256: **none produced; not applicable**.
- Local source ZIP and companion SHA-256/handoff metadata may be regenerated after the final clean commit; this is not a Windows binary artifact. Prepared CI artifact names above are future names, not download links.

No push or dispatch was performed. Await explicit authorization.
