param([string]$Output)
$ErrorActionPreference='Stop'
New-Item -ItemType Directory -Force $Output | Out-Null
foreach($file in @('Invoke-XmpGameDiagnostic.ps1','Read-XmpAcceptanceEvidence.ps1','Show-XmpAcceptanceReport.ps1')){$tokens=$null;$parseErrors=$null;$null=[Management.Automation.Language.Parser]::ParseFile((Join-Path $PSScriptRoot $file),[ref]$tokens,[ref]$parseErrors);if($parseErrors.Count){throw ($parseErrors|Out-String)}}
. "$PSScriptRoot/Read-XmpAcceptanceEvidence.ps1"
. "$PSScriptRoot/Show-XmpAcceptanceReport.ps1"
# SIMULATED event fixtures exercise classification only; never a real game session.
$r=Read-XmpAcceptanceEvidence @()
if(@($r.checks.Values|Where-Object {$_ -eq 'PASS'}).Count){throw 'Empty observations fabricated success'}
$r=Read-XmpAcceptanceEvidence @([pscustomobject]@{event='engine';a=99;b=1;c=0},[pscustomobject]@{event='ipc';a=1;b=0;c=7})
if($r.checks.authenticatedIPC -ne 'BLOCKED'){throw 'Unverified process promoted to authenticated game'}
$r=Read-XmpAcceptanceEvidence @([pscustomobject]@{event='chat';a=1;b=1})
if($r.checks.chatCommandSubmission -ne 'BLOCKED' -or $r.checks.serverChatEcho -ne 'BLOCKED' -or $r.chatDelivery -ne 'BLOCKED'){throw 'Counters promoted to chat acceptance'}
function E($kind,$a,$b,$c,$launch,$ms){[pscustomobject]@{event=$kind;a=$a;b=$b;c=$c;launch=$launch;ms=$ms}}
$trace=@((E engine 123 1 1 1 1),(E ipc 1 0 3 1 2),(E lifecycle 1 3 4 1 3),(E lifecycle 2 4 5 1 4),(E ipc 1 0 5 1 5),(E chat 2 3 0 1 6))
$r=Read-XmpAcceptanceEvidence $trace
if($r.checks.connection -ne 'PASS' -or $r.checks.chatCommandSubmission -ne 'BLOCKED' -or $r.facts.chatCommands -ne 2){throw 'Correlated stage / counter separation broken'}
$trace+=@((E engine 456 1 1 2 7),(E ipc 1 0 3 2 8),(E lifecycle 1 4 5 2 9))
$r=Read-XmpAcceptanceEvidence $trace
if($r.checks.connection -ne 'BLOCKED' -or $r.facts.chatCommands -ne 0 -or $r.processId -ne 456){throw 'Old launch success contaminated new session'}
$trace+=,(E bootstrapFailure 5 0 0 3 10)
$r=Read-XmpAcceptanceEvidence $trace
if($r.checks.processIdentity -ne 'BLOCKED' -or $r.checks.connection -ne 'BLOCKED'){throw 'Failed latest launch reused old engine success'}
# A matching engine event without a subsequent successful IPC cannot certify a session.
$r=Read-XmpAcceptanceEvidence @((E engine 123 1 1 1 1),(E ipc 1 8 7 1 2),(E lifecycle 1 8 7 1 3))
if($r.checks.authenticatedIPC -ne 'BLOCKED' -or $r.checks.gameplayState -ne 'BLOCKED'){throw 'Timeout or InGame counter fabricated success'}
# Actual Windows PowerShell diagnostic failure path, no game/runtime and no UI.
$empty=Join-Path $env:TEMP ('Xmp-acceptance-missing-'+[guid]::NewGuid().ToString('N'));New-Item -ItemType Directory $empty|Out-Null
$out=Join-Path $empty 'report'
& "$PSScriptRoot/Invoke-XmpGameDiagnostic.ps1" -RuntimeRoot $empty -OutputRoot $out -CheckOnly -Language en
$report=Get-Content (Join-Path $out 'report.json') -Raw|ConvertFrom-Json
if($report.checks.package -ne 'FAIL' -or $report.checks.gameProcess -ne 'BLOCKED' -or $report.classification -ne 'GAMEPLAY-UNVERIFIED' -or !$report.issues[0].recovery){throw 'Missing-runtime actual diagnostic did not fail safely/actionably'}
# SIMULATED prerequisite row tests HTML presentation only, not dependency detection.
$report|Add-Member -NotePropertyName prerequisites -NotePropertyValue ([pscustomobject]@{missing=@('d3dx9_43.dll');invalidArchitecture=@('example-invalid.dll')}) -Force
Show-XmpAcceptanceReport $report $out en @() -NoOpen
$html=Get-Content (Join-Path $out 'REPORT.html') -Raw
if($html -notmatch 'lang="en" dir="ltr"' -or $html -notmatch 'GAMEPLAY-UNVERIFIED' -or $html -notmatch 'd3dx9_43.dll' -or $html -notmatch 'id=8109'){throw 'English local report incomplete'}
Show-XmpAcceptanceReport $report $out fa @() -NoOpen
$html=Get-Content (Join-Path $out 'REPORT.html') -Raw
if($html -notmatch 'lang="fa" dir="rtl"' -or $html -match '<script|https?://.*[.]js'){throw 'Persian local report unsafe/incomplete'}
'PASS Windows PowerShell missing-runtime diagnostic and bilingual local HTML; SIMULATED numeric evidence classification. No GTA/server.'|Set-Content (Join-Path $Output 'acceptance-run.log')
