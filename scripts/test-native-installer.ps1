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
$extra=Join-Path $version 'owner-unrelated.txt';Set-Content $extra 'retain'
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
[ordered]@{classification='PASS actual Windows NSIS install, binary repair, verify and safe uninstall';sourceCommit=$result.sourceCommit;preservedUnrelated=$true;preservedSettings=$true;gameplay='BLOCKED'} | ConvertTo-Json | Set-Content (Join-Path $Directory 'installer-test.json')
# Deliberately retain repair backup/user files in this ephemeral test directory.
