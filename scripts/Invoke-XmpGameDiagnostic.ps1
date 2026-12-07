# Installed one-click owner diagnostic. Windows PowerShell 5.1+, no credentials/transcripts.
[CmdletBinding()]
param([string]$RuntimeRoot=$PSScriptRoot,[string]$GtaRoot,[switch]$CheckOnly,[string]$OutputRoot)
$ErrorActionPreference='Stop'
if(!$OutputRoot){$OutputRoot=Join-Path $env:LOCALAPPDATA ('XMP\Diagnostics\'+[Guid]::NewGuid().ToString('N'))}
if(Test-Path -LiteralPath $OutputRoot){throw 'Diagnostic output must be a new directory'}
New-Item -ItemType Directory -Path $OutputRoot -Force | Out-Null
$checks=[ordered]@{package='BLOCKED';architecture='BLOCKED';gtaFiles='BLOCKED';directX='BLOCKED';gameProcess='BLOCKED';engineIPC='BLOCKED';engineReady='BLOCKED';connection='BLOCKED';resources='BLOCKED';gameplayState='BLOCKED';menuVisibilityEvents='BLOCKED';inputOwnershipEvents='BLOCKED';physicalInput='BLOCKED';rendering='BLOCKED';chatSendReceive='BLOCKED';serverScoreboard='BLOCKED';disconnect='BLOCKED';shutdown='BLOCKED';eventCoverage='BLOCKED'}
$report=[ordered]@{schema=1;sourceCommit=$null;checks=$checks;scope='Actual observations only. Menu visibility is not rendered pixels; gameplay state is not completed gameplay acceptance.';failure=$null;ownerExitCode=$null}
function Xmp-PeMachine([string]$Path){$b=[IO.File]::ReadAllBytes($Path);if($b.Length -lt 128 -or $b[0] -ne 77 -or $b[1] -ne 90){throw 'Invalid executable header'};$p=[BitConverter]::ToInt32($b,60);if($p -lt 0 -or $p+26 -gt $b.Length -or [BitConverter]::ToUInt32($b,$p) -ne 17744){throw 'Invalid PE signature'};return [BitConverter]::ToUInt16($b,$p+4)}
try {
 $runtime=[IO.Path]::GetFullPath($RuntimeRoot)
 & (Join-Path $runtime 'Manage-XmpRuntime.ps1') -Action Verify -Destination $runtime | Out-Null
 $manifest=Get-Content -LiteralPath (Join-Path $runtime '.xmp-install.json') -Raw | ConvertFrom-Json
 $report.sourceCommit=$manifest.sourceCommit;$checks.package='PASS'
 foreach($name in @('XMP.exe','Multi Theft Auto.exe','mta/core.dll','mods/deathmatch/client.dll')){if((Xmp-PeMachine (Join-Path $runtime $name)) -ne 332){throw 'Expected x86 owner/bootstrap/engine'} }
 $checks.architecture='PASS'
 $missing=@('d3dx9_43.dll','d3dcompiler_43.dll','xinput1_3.dll') | Where-Object {!(Test-Path (Join-Path "$env:WINDIR\SysWOW64" $_)) -and !(Test-Path (Join-Path $runtime "mta/$_"))}
 if(@($missing).Count){$checks.directX='FAIL';throw 'Legacy DirectX runtime is missing. Run the bundled redist/dxwebsetup.exe (Microsoft installer), then retry. Windows DirectX 12 alone is not sufficient.'}
 $checks.directX='PASS'
 if(!$GtaRoot -and !$CheckOnly){
  Add-Type -AssemblyName System.Windows.Forms
  $picker=New-Object Windows.Forms.FolderBrowserDialog;$picker.Description='Select your legitimate supported GTA: San Andreas installation (not the XMP folder).';if($picker.ShowDialog() -eq 'OK'){$GtaRoot=$picker.SelectedPath};$picker.Dispose()
 }
 if(!$GtaRoot){$report.failure='No authorized GTA folder selected; no game was launched.';return}
 $gta=[IO.Path]::GetFullPath($GtaRoot).TrimEnd([char[]]'\/')
 if($gta.TrimEnd('\') -eq $runtime.TrimEnd('\')){throw 'GTA and XMP must be separate installations'}
 $game=@('gta_sa.exe','gta-sa.exe') | Where-Object {Test-Path -LiteralPath (Join-Path $gta $_)} | Select-Object -First 1
 if(!$game -or !(Test-Path -LiteralPath (Join-Path $gta 'models/gta3.img')) -or !(Test-Path -LiteralPath (Join-Path $gta 'audio'))){$checks.gtaFiles='FAIL';throw 'Selected folder lacks the supported GTA executable/models/audio. Provide your own legitimate GTA installation. Nothing will be downloaded or bypassed.'}
 if((Xmp-PeMachine (Join-Path $gta $game)) -ne 332){$checks.gtaFiles='FAIL';throw 'GTA executable is not x86'}
 $checks.gtaFiles='PASS' # File presence/architecture only, not license/version acceptance.
 if($CheckOnly){return}
 Write-Host 'XMP will start automatically. Select this GTA installation in the normal engine prompt if asked. Use Servers, play, use the XMP menu/chat/scoreboard, disconnect and Stop game. Close the XMP owner last to finish the report. The diagnostic never force-kills GTA.'
 $old=$env:XMP_DIAGNOSTIC_DIR;$oldGame=$env:XMP_DIAGNOSTIC_GTA
 try {$env:XMP_DIAGNOSTIC_GTA=$gta;$env:XMP_DIAGNOSTIC_DIR=[IO.Path]::GetFullPath($OutputRoot);$owner=Start-Process -FilePath (Join-Path $runtime 'XMP.exe') -ArgumentList '--diagnose' -WorkingDirectory $runtime -PassThru -Wait;$report.ownerExitCode=$owner.ExitCode}finally{$env:XMP_DIAGNOSTIC_DIR=$old;$env:XMP_DIAGNOSTIC_GTA=$oldGame}
 $log=Join-Path $OutputRoot 'events.jsonl'
 if(Test-Path $log){
  $events=@(Get-Content -LiteralPath $log | ForEach-Object {$_ | ConvertFrom-Json})
  if(@($events | Where-Object {$_.event -eq 'engine' -and $_.b -eq 1 -and $_.c -eq 1}).Count){$checks.gameProcess='PASS'}
  if($checks.gameProcess -eq 'PASS' -and @($events | Where-Object {$_.event -eq 'ipc' -and $_.b -eq 0}).Count){$checks.engineIPC='PASS'}
  $life=@($events | Where-Object {$_.event -eq 'lifecycle'})
  foreach($pair in @(@('engineReady',2),@('connection',4),@('resources',7),@('gameplayState',8),@('disconnect',10))){if(@($life | Where-Object {$_.b -eq $pair[1]}).Count){$checks[$pair[0]]='PASS'}}
  if(@($events | Where-Object {$_.event -eq 'menu' -and $_.a -gt 0 -and $_.b -gt 0}).Count){$checks.menuVisibilityEvents='PASS'}
  if(@($events | Where-Object {$_.event -eq 'input' -and $_.a -gt 0 -and $_.b -gt 0}).Count){$checks.inputOwnershipEvents='PASS'}
  if(@($events | Where-Object {$_.event -eq 'gameExit' -and $_.a -eq 0 -and $_.b -eq 1 -and $_.c -eq 0}).Count){$checks.shutdown='PASS'}
  if(@($events | Where-Object {$_.event -eq 'gap'}).Count){$checks.eventCoverage='FAIL'}elseif($life.Count){$checks.eventCoverage='PASS'}
  $report.observedCrashEvents=@($life | Where-Object {$_.b -eq 16}).Count
  $report.observedFailureEvents=@($life | Where-Object {$_.b -in @(5,13,14,15,16)}).Count
  if($report.observedCrashEvents){$report.failure='Engine crash event observed; inspect numeric lifecycle/OS-exit evidence.'}
 }
} catch {
 # Only our fixed actionable messages may be persisted; no system exceptions,
 # module paths, server addresses, player names, tokens or raw game logs.
 $safe=@('Legacy DirectX','Selected folder','GTA executable','GTA and XMP','Expected x86','Invalid executable','Invalid PE')
 $message=$_.Exception.Message
 if(@($safe | Where-Object {$message.StartsWith($_)}).Count){$report.failure=$message}else{$report.failure='Integrity/startup diagnostic stopped. Repair with the same installer, then retry. No game acceptance inferred.'}
 if($checks.package -eq 'BLOCKED'){$checks.package='FAIL'}
} finally {
 $report | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $OutputRoot 'report.json') -Encoding UTF8
 $lines=@('# XMP real-game diagnostic',"Source: $($report.sourceCommit)",'','PASS is limited to the named observation; BLOCKED means not observed.','')
 foreach($key in $checks.Keys){$lines+="$key : $($checks[$key])"};$lines+='';$lines+=$report.failure;$lines+='No environment, account credentials, license identifiers, player names or server addresses were collected. Rendering, physical input, chat delivery and server scoreboard need actual owner observation.'
 $lines | Set-Content -LiteralPath (Join-Path $OutputRoot 'REPORT.txt') -Encoding UTF8
 if(!$CheckOnly){Start-Process notepad.exe -ArgumentList ('"'+(Join-Path $OutputRoot 'REPORT.txt')+'"')}
}
