$ErrorActionPreference = 'Stop'
# Only run on a disposable hosted runner, not a developer's Windows installation.
if ($env:GITHUB_ACTIONS -ne 'true' -or $env:RUNNER_ENVIRONMENT -ne 'github-hosted' -or -not $env:RUNNER_TEMP) { throw 'DISPOSABLE_GITHUB_RUNNER_REQUIRED' }
try {
$setup = @(Get-ChildItem dist/launcher/*-Setup.exe)
if ($setup.Count -ne 1) { throw 'Exactly one newly-built installer required' }
$target = Join-Path $env:RUNNER_TEMP ('XMP Beta آزمون-' + [guid]::NewGuid().ToString('N'))
$proc = Start-Process $setup[0].FullName -ArgumentList @('/S','/currentuser',"/D=$target") -Wait -PassThru
if ($proc.ExitCode -ne 0) { throw "Installer exited $($proc.ExitCode)" }
foreach ($file in @('XMP.exe','resources/app.asar','resources/engine-manifest.json','resources/engine/mta/core.dll')) {
  if (-not (Test-Path (Join-Path $target $file))) { throw "Installed file missing: $file" }
}
& node scripts/windows-shell-smoke.cjs $target
if ($LASTEXITCODE -ne 0) { throw 'Installed Shell launch/architecture validation failed' }
# An arbitrary file not owned by the payload must survive removal.
$sentinel = Join-Path $target 'QA-user-owned-file.txt'
Set-Content $sentinel 'XMP uninstall must preserve this unknown file'
$uninstaller = Join-Path $target 'Uninstall XMP.exe'
if (-not (Test-Path $uninstaller)) { throw 'Uninstaller missing' }
$proc = Start-Process $uninstaller -ArgumentList @('/S',"_?=$target") -Wait -PassThru
if ($proc.ExitCode -ne 0) { throw "Uninstaller exited $($proc.ExitCode)" }
if (Test-Path (Join-Path $target 'XMP.exe')) { throw 'Managed executable was not removed' }
if (-not (Test-Path $sentinel)) { throw 'Uninstall removed user-owned data' }
@{status='PASS';scope='Silent install/uninstall on disposable runner; unknown file preserved. NOT UI, game, upgrade, AppData or recovery acceptance'} | ConvertTo-Json | Out-File dist/windows-installer-smoke.json -Encoding utf8
# No recursive cleanup of target here: leave the test-owned sentinel for runner disposal.

} catch {
  @{status='FAIL';scope='Disposable runner installer smoke only';error=$_.Exception.Message} | ConvertTo-Json | Out-File dist/windows-installer-smoke.json -Encoding utf8
  throw
}
