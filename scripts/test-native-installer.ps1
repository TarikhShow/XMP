param([string]$Directory='dist/native-runtime',[string]$PreviousSetup)
$ErrorActionPreference='Stop'
$result=Get-Content (Join-Path $Directory 'installer-result.json') -Raw | ConvertFrom-Json
$setup=(Resolve-Path (Join-Path $Directory $result.file)).Path
$build=$result.sourceCommit.Substring(0,12)
# Runner TEMP may use RUNNER~1 while ShellLink/NSIS expands runneradmin.
Add-Type -TypeDefinition 'using System; using System.Text; using System.Runtime.InteropServices; public static class XmpLongPath { [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)] public static extern uint GetLongPathName(string p,StringBuilder b,uint n); }'
function LongPath([string]$Path){$b=New-Object Text.StringBuilder 32768;if(![XmpLongPath]::GetLongPathName($Path,$b,32768)){throw "Cannot canonicalize test path: $Path"};$b.ToString()}
$root=Join-Path (LongPath $env:TEMP) ('XMP-setup-'+[Guid]::NewGuid().ToString('N'))
function RunSetup { $p=Start-Process -FilePath $setup -ArgumentList @('/S',"/D=$root") -PassThru -Wait;if($p.ExitCode -ne 0){$log=Join-Path $env:TEMP "XMP-install-$build.log";if(Test-Path $log){Get-Content $log | Write-Host};throw 'Actual NSIS setup failed'} }
# Exercise this exact final Setup on an empty root as well as the upgrade root.
$upgradeRoot=$root;$root=$root+'-clean'
RunSetup
$cleanVersion=Join-Path $root "versions/$build"
& (Join-Path $cleanVersion 'Manage-XmpRuntime.ps1') -Action Verify -Destination $cleanVersion
$p=Start-Process -FilePath (Join-Path $root "Uninstall-$build.exe") -ArgumentList @('/S',"_?=$root") -PassThru -Wait
if($p.ExitCode -ne 0 -or (Test-Path (Join-Path $cleanVersion 'XMP.exe'))){throw 'Final Setup clean lifecycle failed'}
$root=$upgradeRoot
$upgrade='BLOCKED (previous candidate not supplied)'
if($PreviousSetup){
 $p=Start-Process -FilePath $PreviousSetup -ArgumentList @('/S',"/D=$root") -PassThru -Wait
 if($p.ExitCode -ne 0){throw 'Previous real candidate install failed'}
 $oldBuild=(Get-Content (Join-Path $root 'current-version.txt') -Raw).Trim()
 $oldVersion=Join-Path $root "versions/$oldBuild"
 $oldSettings=Join-Path $oldVersion 'mta/config/coreconfig.xml'
 Set-Content $oldSettings '<owner-settings language="fa" nick="OwnerFixture" />'
 $oldCache=Join-Path $oldVersion 'mta/config/servercache.xml';Set-Content $oldCache '<synthetic-cache-fixture/>'
 Set-Content (Join-Path $oldVersion 'owner-upgrade.txt') 'unrelated'
}
& (Join-Path $Directory 'runtime/Manage-XmpRuntime.ps1') -Action Verify -Destination (Join-Path $Directory 'runtime')
RunSetup
$version=Join-Path $root "versions\$build"
if((Get-FileHash (Join-Path $root "Setup-$build.exe")).Hash -ne (Get-FileHash $setup).Hash){throw 'Retained offline repair installer mismatch'}
$shell=New-Object -ComObject WScript.Shell
$programs=Join-Path ([Environment]::GetFolderPath('Programs')) 'XMP Native'
foreach($name in @('XMP','Verify XMP','Repair XMP','Real-game diagnostics')){if(!(Test-Path (Join-Path $programs "$name.lnk"))){throw "Missing installed shortcut: $name"}}
$shortcut=$shell.CreateShortcut((Join-Path $programs 'XMP.lnk'));if($shortcut.TargetPath -ne (Join-Path $version 'XMP.exe')){throw ('Shortcut is not native owner: '+$shortcut.TargetPath+' expected '+(Join-Path $version 'XMP.exe'))}
if($shortcut.WorkingDirectory -ne $version){throw ('Invalid native shortcut working directory: '+$shortcut.WorkingDirectory)}
$registration=Get-ItemProperty "HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\XMP-Native-$build"
if($registration.DisplayVersion -ne "0.16.0-beta+$build" -or $registration.InstallLocation -ne $version -or !$registration.ModifyPath){throw 'Version/repair/uninstall metadata mismatch'}
& (Join-Path $version 'Verify-XmpInstallation.ps1') -RuntimeRoot $version -NoUI -Output (Join-Path $Directory 'installed-verify.json') | Out-Null
if((Get-Content (Join-Path $Directory 'installed-verify.json') -Raw|ConvertFrom-Json).integrity -ne 'PASS'){throw 'Installed maintenance action failed'}
& (Join-Path $version 'Manage-XmpRuntime.ps1') -Action Verify -Destination $version
if($PreviousSetup){
 if((Get-Content (Join-Path $version 'mta/config/coreconfig.xml') -Raw) -ne (Get-Content $oldSettings -Raw)){throw 'Upgrade did not preserve settings'}
 if((Get-Content (Join-Path $version 'mta/config/servercache.xml') -Raw) -ne (Get-Content $oldCache -Raw)){throw 'Cached server settings not preserved'}
 if(!(Test-Path (Join-Path $oldVersion 'owner-upgrade.txt'))){throw 'Upgrade lost unrelated old file'}
 $upgrade='PASS actual previous native Beta installer to current version; settings migrated and old version retained'
}
# Actual installed owner startup/normal confirmed shutdown, never Start game.
& "$PSScriptRoot/test-native-owner-ui.ps1" -Executable (Join-Path $version 'XMP.exe') -Output (Join-Path $Directory 'installed-owner-ui')
RunSetup # clean reinstallation of identical candidate
# Reproduce interrupted payload copy with real installed files/ownership receipt.
Remove-Item -LiteralPath (Join-Path $version 'mta/core.dll')
Remove-Item -LiteralPath (Join-Path $version 'runtime-manifest.json')
RunSetup
if(!(Test-Path (Join-Path $version 'runtime-manifest.json'))){throw 'Interrupted-install public manifest not recovered'}
# A tampered public manifest is detected and restored from the trusted installer.
Set-Content (Join-Path $version 'runtime-manifest.json') '{}'
$rejected=$false
try{& (Join-Path $version 'Manage-XmpRuntime.ps1') -Action Verify -Destination $version}catch{$rejected=$true}
if(!$rejected){throw 'Tampered public manifest silently accepted'}
RunSetup
# Modified packaged configuration must cause an explicit safe repair refusal.
$config=Join-Path $version 'mta/config/chatboxpresets.xml'
$original=[IO.File]::ReadAllBytes($config);[IO.File]::AppendAllText($config,'<!-- owner change -->')
$p=Start-Process -FilePath $setup -ArgumentList @('/S',"/D=$root") -PassThru -Wait
if($p.ExitCode -eq 0 -or !(Get-Content $config -Raw).Contains('owner change')){throw 'Changed package configuration was overwritten or silently accepted'}
[IO.File]::WriteAllBytes($config,$original)
Remove-Item (Join-Path $env:TEMP "XMP-install-$build.log") -ErrorAction SilentlyContinue
$diagnostic=Join-Path $env:TEMP ('XMP-diagnostic-'+[Guid]::NewGuid().ToString('N'))
$oldModules=$env:PSModulePath
$env:PSModulePath="$env:WINDIR\System32\WindowsPowerShell\v1.0\Modules"
& "$env:WINDIR\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File (Join-Path $version 'Invoke-XmpGameDiagnostic.ps1') -RuntimeRoot $version -CheckOnly -OutputRoot $diagnostic
$diagnosticExit=$LASTEXITCODE;$env:PSModulePath=$oldModules
if($diagnosticExit -ne 0){throw 'Installed Windows PowerShell diagnostic did not execute'}
$diagnosis=Get-Content (Join-Path $diagnostic 'report.json') -Raw | ConvertFrom-Json
$diagnosis | ConvertTo-Json -Depth 8 | Set-Content (Join-Path $Directory 'installer-diagnostic-test.json')
if($diagnosis.checks.package -ne 'PASS' -or $diagnosis.checks.architecture -ne 'PASS' -or $diagnosis.checks.engineIPC -ne 'BLOCKED'){throw ('Installed diagnostic gating failed: '+($diagnosis | ConvertTo-Json -Depth 8 -Compress))}
if($diagnosis.checks.directX -eq 'FAIL'){
 & "$PSScriptRoot/test-native-owner-ui.ps1" -Executable (Join-Path $version 'XMP.exe') -Output (Join-Path $Directory 'blocked-start-ui') -TestMissingPrerequisites
}
$extra=Join-Path $version 'owner-unrelated.txt'  ;Set-Content $extra 'retain'
$settings=Join-Path $version 'mta/config/owner-test.xml';Set-Content $settings '<retain/>'
# Repair uses the actual executable and verifies all payload entries again.
[IO.File]::WriteAllBytes((Join-Path $version 'XMP.exe'),[byte[]]@(0,1,2))
RunSetup
& (Join-Path $version 'Manage-XmpRuntime.ps1') -Action Verify -Destination $version
& "$PSScriptRoot/test-native-owner-ui.ps1" -Executable (Join-Path $version 'XMP.exe') -Output (Join-Path $Directory 'repaired-owner-ui')
# Safe recovery uses the retained previous installer/version, not in-place downgrade.
$recovery='BLOCKED (previous candidate not supplied)'
if($PreviousSetup){
 $p=Start-Process -FilePath $PreviousSetup -ArgumentList @('/S',"/D=$root") -PassThru -Wait
 if($p.ExitCode -ne 0 -or (Get-Content (Join-Path $root 'current-version.txt') -Raw).Trim() -ne $oldBuild){throw 'Retained-version recovery failed'}
 & (Join-Path $version 'Manage-XmpRuntime.ps1') -Action Verify -Destination $version
 RunSetup
 $recovery='PASS actual reselection of retained native Beta build followed by current reinstall; no files downgraded in place'
}
$modifiedShortcut=$shell.CreateShortcut((Join-Path $programs 'Verify XMP.lnk'));$modifiedShortcut.TargetPath="$env:WINDIR\System32\notepad.exe";$modifiedShortcut.Arguments='';$modifiedShortcut.Save()
Add-Content -LiteralPath $config '<!-- owner change retained at uninstall -->'
$uninstaller=Join-Path $root "Uninstall-$build.exe"
# _?= disables NSIS uninstaller copy/relaunch, allowing a synchronous wait.
$p=Start-Process -FilePath $uninstaller -ArgumentList @('/S',"_?=$root") -PassThru -Wait
if($p.ExitCode -ne 0){throw 'Actual NSIS uninstall failed'}
if(!(Test-Path $extra) -or !(Test-Path $settings)){throw 'Uninstall lost user files'}
if(Test-Path (Join-Path $version 'mta/core.dll')){throw 'Owned core not removed'}
if(!(Test-Path (Join-Path $programs 'Verify XMP.lnk')) -or !(Get-Content -LiteralPath $config -Raw).Contains('owner change retained at uninstall')){throw 'Uninstall removed modified owner shortcut/config'}
if(Test-Path (Join-Path $programs 'XMP.lnk')){throw 'Owned native shortcut retained'}
if(Test-Path (Join-Path $root "Setup-$build.exe")){throw 'Unmodified owned Setup cache retained'}
[ordered]@{classification='PASS actual Windows NSIS install, binary repair, verify and safe uninstall';sourceCommit=$result.sourceCommit;cleanInstall='PASS exact final Setup on empty root, Verify and uninstall';shortcutOwnership='PASS modified link retained, owned native link removed';offlineRepairCache='PASS exact Setup SHA, removed only when unchanged';upgrade=$upgrade;retainedVersionRecovery=$recovery;reinstall='PASS';interruptedInstallRecovery='PASS';changedPackagedConfig='PASS explicit refusal, preserved';ownerStartupShutdown='PASS actual Win32 before/after repair; no GTA';preservedUnrelated=$true;preservedSettings=$true;installedDiagnostic='PASS Windows PowerShell integrity/architecture; no game launched';gameplay='BLOCKED'} | ConvertTo-Json | Set-Content (Join-Path $Directory 'installer-test.json')
# Deliberately retain repair backup/user files in this ephemeral test directory.
