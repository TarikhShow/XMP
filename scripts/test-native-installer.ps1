param([string]$Directory='dist/native-runtime')
$ErrorActionPreference='Stop'
$result=Get-Content (Join-Path $Directory 'installer-result.json') -Raw | ConvertFrom-Json
$setup=(Resolve-Path (Join-Path $Directory $result.file)).Path
$build=$result.sourceCommit.Substring(0,12)
$root=Join-Path $env:TEMP ('XMP-setup-'+[Guid]::NewGuid().ToString('N'))
function RunSetup { $p=Start-Process -FilePath $setup -ArgumentList @('/S',"/D=$root") -PassThru -Wait;if($p.ExitCode -ne 0){$log=Join-Path $env:TEMP "XMP-install-$build.log";if(Test-Path $log){Get-Content $log | Write-Host};throw 'Actual NSIS setup failed'} }
RunSetup
$version=Join-Path $root "versions\$build"
& (Join-Path $version 'Manage-XmpRuntime.ps1') -Action Verify -Destination $version
$diagnostic=Join-Path $env:TEMP ('XMP-diagnostic-'+[Guid]::NewGuid().ToString('N'))
$oldModules=$env:PSModulePath
$env:PSModulePath="$env:WINDIR\System32\WindowsPowerShell\v1.0\Modules"
& "$env:WINDIR\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File (Join-Path $version 'Invoke-XmpGameDiagnostic.ps1') -RuntimeRoot $version -CheckOnly -OutputRoot $diagnostic
$diagnosticExit=$LASTEXITCODE;$env:PSModulePath=$oldModules
if($diagnosticExit -ne 0){throw 'Installed Windows PowerShell diagnostic did not execute'}
$diagnosis=Get-Content (Join-Path $diagnostic 'report.json') -Raw | ConvertFrom-Json
$diagnosis | ConvertTo-Json -Depth 8 | Set-Content (Join-Path $Directory 'installer-diagnostic-test.json')
if($diagnosis.checks.package -ne 'PASS' -or $diagnosis.checks.architecture -ne 'PASS' -or $diagnosis.checks.engineIPC -ne 'BLOCKED'){throw ('Installed diagnostic gating failed: '+($diagnosis | ConvertTo-Json -Depth 8 -Compress))}
$extra=Join-Path $version 'owner-unrelated.txt' ;Set-Content $extra 'retain'
$settings=Join-Path $version 'mta/config/owner-test.xml';Set-Content $settings '<retain/>'
# Repair uses the actual executable and verifies all payload entries again.
[IO.File]::WriteAllBytes((Join-Path $version 'XMP.exe'),[byte[]]@(0,1,2))
RunSetup
& (Join-Path $version 'Manage-XmpRuntime.ps1') -Action Verify -Destination $version
$uninstaller=Join-Path $root "Uninstall-$build.exe"
# _?= disables NSIS uninstaller copy/relaunch, allowing a synchronous wait.
$p=Start-Process -FilePath $uninstaller -ArgumentList @('/S',"_?=$root") -PassThru -Wait
if($p.ExitCode -ne 0){throw 'Actual NSIS uninstall failed'}
if(!(Test-Path $extra) -or !(Test-Path $settings)){throw 'Uninstall lost user files'}
if(Test-Path (Join-Path $version 'mta/core.dll')){throw 'Owned core not removed'}
[ordered]@{classification='PASS actual Windows NSIS install, binary repair, verify and safe uninstall';sourceCommit=$result.sourceCommit;preservedUnrelated=$true;preservedSettings=$true;installedDiagnostic='PASS Windows PowerShell integrity/architecture; no game launched';gameplay='BLOCKED'} | ConvertTo-Json | Set-Content (Join-Path $Directory 'installer-test.json')
# Deliberately retain repair backup/user files in this ephemeral test directory.
