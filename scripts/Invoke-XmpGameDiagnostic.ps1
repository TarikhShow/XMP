# Installed one-click owner diagnostic. Windows PowerShell 5.1+, no credentials/transcripts.
[CmdletBinding()]
param([string]$RuntimeRoot=$PSScriptRoot,[string]$GtaRoot,[switch]$CheckOnly,[string]$OutputRoot,[switch]$OpenReport,[ValidateSet('en','fa')][string]$Language)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'Read-XmpAcceptanceEvidence.ps1')
. (Join-Path $PSScriptRoot 'Show-XmpAcceptanceReport.ps1')
if(!$Language){$profile=Join-Path $env:LOCALAPPDATA 'XMP/NativeProfile/desktop.ini';$Language=if((Test-Path $profile) -and (Get-Content $profile -Raw) -match '(?m)^language=fa\s*$'){'fa'}else{'en'}}
$events=@()
$component='runtime-integrity'
$recovery='Repair the complete candidate runtime using its trusted package; never replace individual DLLs.'
if(!$OutputRoot){$OutputRoot=Join-Path $env:LOCALAPPDATA ('XMP\Diagnostics\'+[Guid]::NewGuid().ToString('N'))}
if(Test-Path -LiteralPath $OutputRoot){throw 'Diagnostic output must be a new directory'}
New-Item -ItemType Directory -Path $OutputRoot -Force | Out-Null
$checks=[ordered]@{package='BLOCKED';architecture='BLOCKED';gtaFiles='BLOCKED';gameVersion='BLOCKED';directX='BLOCKED';gameProcess='BLOCKED';engineIPC='BLOCKED';engineReady='BLOCKED';connection='BLOCKED';resources='BLOCKED';gameplayState='BLOCKED';menuVisibilityEvents='BLOCKED';inputOwnershipEvents='BLOCKED';physicalInput='BLOCKED';rendering='BLOCKED';chatSendReceive='BLOCKED';serverScoreboard='BLOCKED';disconnect='BLOCKED';shutdown='BLOCKED';eventCoverage='BLOCKED'}
$report=[ordered]@{schema=2;classification='GAMEPLAY-UNVERIFIED';issues=@();sourceCommit=$null;checks=$checks;scope='Actual observations only. Menu visibility is not rendered pixels; gameplay state is not completed gameplay acceptance.';failure=$null;ownerExitCode=$null}
function Xmp-GameVersion([string]$Path){
 # Read the pinned engine's version signature through PE sections, not an assumed raw offset.
 $b=[IO.File]::ReadAllBytes($Path);$pe=[BitConverter]::ToInt32($b,60);$optional=$pe+24
 $imageBase=[BitConverter]::ToUInt32($b,$optional+28);$rva=0x748ADD-$imageBase
 $sections=[BitConverter]::ToUInt16($b,$pe+6);$table=$optional+[BitConverter]::ToUInt16($b,$pe+20)
 for($i=0;$i -lt $sections;$i++){$s=$table+40*$i;$va=[BitConverter]::ToUInt32($b,$s+12);$size=[BitConverter]::ToUInt32($b,$s+16);$raw=[BitConverter]::ToUInt32($b,$s+20)
  if($rva -ge $va -and $rva+1 -lt $va+$size){$offset=$raw+$rva-$va;if($offset+1 -ge $b.Length){return 'Unknown'}
   if($b[$offset] -eq 255 -and $b[$offset+1] -eq 83){return 'US-1.0'}
   if($b[$offset] -eq 15 -and $b[$offset+1] -eq 132){return 'EU-1.0'}
   if($b[$offset] -eq 254 -and $b[$offset+1] -eq 16){return '1.1'}
  }
 };return 'Unknown'
}
function Xmp-PeMachine([string]$Path){$b=[IO.File]::ReadAllBytes($Path);if($b.Length -lt 128 -or $b[0] -ne 77 -or $b[1] -ne 90){throw 'Invalid executable header'};$p=[BitConverter]::ToInt32($b,60);if($p -lt 0 -or $p+26 -gt $b.Length -or [BitConverter]::ToUInt32($b,$p) -ne 17744){throw 'Invalid PE signature'};return [BitConverter]::ToUInt16($b,$p+4)}
try {
 $runtime=[IO.Path]::GetFullPath($RuntimeRoot)
 & (Join-Path $runtime 'Manage-XmpRuntime.ps1') -Action Verify -Destination $runtime | Out-Null
 $manifest=Get-Content -LiteralPath (Join-Path $runtime 'runtime-manifest.json') -Raw | ConvertFrom-Json
 $report.sourceCommit=$manifest.sourceCommit;$checks.package='PASS'
 $component='runtime-architecture';$recovery='Use the complete x86 native runtime, not mixed binaries.'
 $checks.architecture='FAIL'
 foreach($name in @('XMP.exe','Multi Theft Auto.exe','mta/core.dll','mods/deathmatch/client.dll')){if((Xmp-PeMachine (Join-Path $runtime $name)) -ne 332){throw 'Expected x86 owner/bootstrap/engine'} }
 $checks.architecture='PASS'
 $component='prerequisites';$recovery='Install the official Microsoft DirectX June 2010 prerequisites listed below and rerun this same acceptance action.'
 $prereq=& (Join-Path $runtime 'Test-XmpPrerequisites.ps1') -RuntimeRoot $runtime -Output (Join-Path $OutputRoot 'prerequisites.json')
 $checks.directX=$prereq.status
 $report.prerequisites=$prereq
 $component='gta-detection';$recovery='Select your legitimate classic GTA San Andreas US/EU 1.0 folder in the normal folder picker. No download or license bypass is supplied.'
 if(!$GtaRoot){
  # Only locally registered game locations; never enumerate credentials or send paths.
  foreach($key in @('HKCU:\Software\Multi Theft Auto: San Andreas All\Common','HKLM:\SOFTWARE\WOW6432Node\Multi Theft Auto: San Andreas All\Common','HKLM:\SOFTWARE\Multi Theft Auto: San Andreas All\Common','HKCU:\Software\Multi Theft Auto: San Andreas All\1.7','HKCU:\Software\Multi Theft Auto: San Andreas All\1.6','HKLM:\SOFTWARE\WOW6432Node\Rockstar Games\GTA San Andreas\Installation','HKLM:\SOFTWARE\Rockstar Games\GTA San Andreas\Installation')){
   $entry=Get-ItemProperty -LiteralPath $key -ErrorAction SilentlyContinue
   foreach($property in @('GTA:SA Path','ExePath','InstalledPath')){if($entry -and $entry.$property){$candidate=[string]$entry.$property;if(Test-Path -LiteralPath $candidate -PathType Leaf){$candidate=Split-Path $candidate};if(Test-Path (Join-Path $candidate 'models/gta3.img')){$GtaRoot=$candidate;break}}};if($GtaRoot){break}
  }
 }
 if(!$GtaRoot -and !$CheckOnly){
  Add-Type -AssemblyName System.Windows.Forms
  $picker=New-Object Windows.Forms.FolderBrowserDialog;$picker.Description=if($Language -eq 'fa'){'پوشهٔ نصب قانونی و پشتیبانی‌شدهٔ GTA را انتخاب کنید (نه پوشهٔ XMP).'}else{'Select your legitimate supported GTA: San Andreas installation (not the XMP folder).'};if($picker.ShowDialog() -eq 'OK'){$GtaRoot=$picker.SelectedPath};$picker.Dispose()
 }
 if(!$GtaRoot){$report.failure='No authorized GTA folder selected; no game was launched.';return}
 $component='gta-files'
 $gta=[IO.Path]::GetFullPath($GtaRoot).TrimEnd([char[]]'\/')
 if($gta.TrimEnd('\') -eq $runtime.TrimEnd('\')){throw 'GTA and XMP must be separate installations'}
 $game=@('gta_sa.exe','gta-sa.exe') | Where-Object {Test-Path -LiteralPath (Join-Path $gta $_)} | Select-Object -First 1
 if(!$game -or !(Test-Path -LiteralPath (Join-Path $gta 'models/gta3.img')) -or !(Test-Path -LiteralPath (Join-Path $gta 'audio'))){$checks.gtaFiles='FAIL';throw 'Selected folder lacks the supported GTA executable/models/audio. Provide your own legitimate GTA installation. Nothing will be downloaded or bypassed.'}
 if((Xmp-PeMachine (Join-Path $gta $game)) -ne 332){$checks.gtaFiles='FAIL';throw 'GTA executable is not x86'}
 $checks.gtaFiles='PASS'
 $component='gta-version'
 $report.gameVersion=Xmp-GameVersion (Join-Path $gta $game)
 if($report.gameVersion -in @('US-1.0','EU-1.0')){$checks.gameVersion='PASS'}else{$checks.gameVersion='BLOCKED';$report.failure='Game version is not recognized as classic US/EU 1.0 by the pinned engine signature. Use the normal engine compatibility checks; no executable conversion or bypass is provided.';return}
 if($checks.directX -ne 'PASS'){$report.failure='Prerequisites missing or invalid. See prerequisites.json for exact DLLs and official Microsoft installation links. Re-run diagnostics after installation.';return}
 if($CheckOnly){return}
 $component='native-bootstrap-and-session';$recovery='Check the normal GTA selection/compatibility prompt and the XMP status area; confirm the selected GTA folder matches this report. Disconnect and Stop game normally; never kill it to manufacture a clean exit.'
 Write-Host 'XMP will start automatically. Select this GTA installation in the normal engine prompt if asked. Use Servers, play, use the XMP menu/chat/scoreboard, disconnect and Stop game. Close the XMP owner last to finish the report. The diagnostic never force-kills GTA.'
 Add-Type -AssemblyName System.Windows.Forms
 $instruction=if($Language -eq 'fa'){'بازی از مسیر اصلی XMP اجرا می‌شود. به سرور واقعی متصل شوید؛ منابع، منوی XMP، Escape، گفتگو و جدول امتیاز سرور را آزمایش کنید. سپس قطع اتصال، خروج از بازی و در پایان بستن پنجرهٔ XMP را انجام دهید. گزارش خودکار باز می‌شود.'}else{'XMP will launch the actual game. Connect to a real server, exercise resources, XMP menu/Escape, chat and server scoreboard. Disconnect, Stop game, then close XMP last. The evidence report opens automatically.'}
 $title=if($Language -eq 'fa'){'XMP — آزمون واقعی بازی'}else{'XMP — Real Game Acceptance'}
 $options=if($Language -eq 'fa'){[Windows.Forms.MessageBoxOptions]::RightAlign -bor [Windows.Forms.MessageBoxOptions]::RtlReading}else{[Windows.Forms.MessageBoxOptions]0}
 if([Windows.Forms.MessageBox]::Show($instruction,$title,'OKCancel','Information','Button1',$options) -ne 'OK'){$report.failure='Owner cancelled before game launch.';return}
 $old=$env:XMP_DIAGNOSTIC_DIR;$oldGame=$env:XMP_DIAGNOSTIC_GTA
 try {$env:XMP_DIAGNOSTIC_GTA=$gta;$env:XMP_DIAGNOSTIC_DIR=[IO.Path]::GetFullPath($OutputRoot);$owner=Start-Process -FilePath (Join-Path $runtime 'XMP.exe') -ArgumentList '--diagnose' -WorkingDirectory $runtime -PassThru -Wait;$report.ownerExitCode=$owner.ExitCode}finally{$env:XMP_DIAGNOSTIC_DIR=$old;$env:XMP_DIAGNOSTIC_GTA=$oldGame}
 $log=Join-Path $OutputRoot 'events.jsonl'
 if(Test-Path $log){
  $events=@(Get-Content -LiteralPath $log | ForEach-Object {$_ | ConvertFrom-Json})
  if(@($events | Where-Object {$_.event -eq 'engine' -and $_.b -eq 1 -and $_.c -eq 1}).Count){$checks.gameProcess='PASS'}
  if($checks.gameProcess -eq 'PASS' -and @($events | Where-Object {$_.event -eq 'ipc' -and $_.b -eq 0}).Count){$checks.engineIPC='PASS'}
  $report.nativeObservations=Read-XmpAcceptanceEvidence $events
  foreach($key in $report.nativeObservations.checks.Keys){$checks[$key]=$report.nativeObservations.checks[$key]}
  $life=@($events | Where-Object {$_.event -eq 'lifecycle'})
  foreach($pair in @(@('engineReady',2),@('connection',4),@('resources',7),@('gameplayState',8),@('disconnect',10))){if(@($life | Where-Object {$_.b -eq $pair[1]}).Count){$checks[$pair[0]]='PASS'}}
  if(@($events | Where-Object {$_.event -eq 'menu' -and $_.a -gt 0 -and $_.b -gt 0}).Count){$checks.menuVisibilityEvents='PASS'}
  if(@($events | Where-Object {$_.event -eq 'input' -and $_.a -gt 0 -and $_.b -gt 0}).Count){$checks.inputOwnershipEvents='PASS'}
  if(@($events | Where-Object {$_.event -eq 'gameExit' -and $_.a -eq 0 -and $_.b -eq 1 -and $_.c -eq 0}).Count){$checks.shutdown='PASS'}
  if(@($events | Where-Object {$_.event -eq 'gap'}).Count){$checks.eventCoverage='FAIL'}elseif($life.Count){$checks.eventCoverage='PASS'}
  $report.observedStates=@($events|Where-Object {$_.event -eq 'ipc'}|Select-Object -ExpandProperty c -Unique)
  $report.observedCrashEvents=@($life | Where-Object {$_.b -eq 16}).Count
  $report.observedFailureEvents=@($life | Where-Object {$_.b -in @(5,13,14,15,16)}).Count
  $reasons=@{5='Connection rejected by the native connection path. Check the real server version/password/full-server dialog and retry in Live browser.';13='Native connection/resource timeout. Check network reachability and the engine timeout dialog; retry normally.';14='Native engine/resource error. Check the normal engine error dialog and repair the complete runtime if files are damaged.';15='Unexpected game process exit. Inspect this run exit code and retry only after the old bootstrap exits.';16='Engine crash observed. Keep this report; restart normally after process exit, and use a supported GTA/runtime without untrusted injectors.'}
  foreach($e in $life|Where-Object {$_.b -in @(5,13,14,15,16)}){$report.issues+=@{component='native-lifecycle';status='FAIL';reason=$reasons[[int]$e.b];recovery='Use the normal engine error dialog for detailed server-specific codes. No silent retry, forced shutdown or compatibility bypass is performed.';eventCode=$e.b;revision=$e.a}}
  if($checks.gameProcess -eq 'PASS'){$report.ownerObservations=Get-XmpOwnerFeedback $Language}
  if($report.observedCrashEvents){$report.failure='Engine crash event observed; inspect numeric lifecycle/OS-exit evidence.'}
 }
} catch {
 # Only our fixed actionable messages may be persisted; no system exceptions,
 # module paths, server addresses, player names, tokens or raw game logs.
 $safe=@('Legacy DirectX','Selected folder','GTA executable','GTA and XMP','Expected x86','Invalid executable','Invalid PE')
 $message=$_.Exception.Message
 if(@($safe | Where-Object {$message.StartsWith($_)}).Count){$report.failure=$message}else{$report.failure='Integrity/startup diagnostic stopped. Repair with the same installer, then retry. No game acceptance inferred.'}
 if($checks.package -eq 'BLOCKED'){$checks.package='FAIL'}
 $report.issues+=@{component=$component;status='FAIL';reason=$report.failure;recovery=$recovery}
} finally {
 if($report.failure -and !$report.issues.Count){$report.issues+=@{component=$component;status='BLOCKED';reason=$report.failure;recovery=$recovery}}
 foreach($key in $checks.Keys){if($checks[$key] -eq 'BLOCKED'){$report.issues+=@{component=$key;status='BLOCKED';reason='Not observed in this run; not inferred from startup or fixtures.';recovery='Use the named action during a legitimate real server session. Rendering/chat delivery/scoreboard require owner observation; an unavailable or cached transfer is not a failure.'}}}
 $report | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $OutputRoot 'report.json') -Encoding UTF8
 $lines=@('# XMP real-game diagnostic',"Source: $($report.sourceCommit)",'','PASS is limited to the named observation; BLOCKED means not observed.','')
 if($report.prerequisites){$lines+=('Missing DirectX x86: '+($report.prerequisites.missing -join ', '));$lines+=('Wrong architecture/invalid: '+($report.prerequisites.invalidArchitecture -join ', '));$lines+=$report.prerequisites.instructions;$lines+=$report.prerequisites.microsoftOffline;$lines+='Re-run diagnostics after Microsoft setup to recheck.';$lines+=''}
 foreach($issue in $report.issues){$lines+=('['+$issue.status+'] '+$issue.component+': '+$issue.reason);$lines+=('Recovery: '+$issue.recovery)}
 foreach($key in $checks.Keys){$lines+="$key : $($checks[$key])"};$lines+='';$lines+=$report.failure;$lines+='No environment, account credentials, license identifiers, player names or server addresses were collected. Rendering, physical input, chat delivery and server scoreboard need actual owner observation.'
 $lines | Set-Content -LiteralPath (Join-Path $OutputRoot 'REPORT.txt') -Encoding UTF8
 if(!$CheckOnly -or $OpenReport){Show-XmpAcceptanceReport $report $OutputRoot $Language $events}
}
