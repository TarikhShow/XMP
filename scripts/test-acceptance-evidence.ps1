param([string]$Output)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/Read-XmpAcceptanceEvidence.ps1"
# SIMULATED event fixtures exercise classification only; never a real game session.
$r=Read-XmpAcceptanceEvidence @()
if(@($r.checks.Values|Where-Object {$_ -eq 'PASS'}).Count){throw 'Empty observations fabricated success'}
$r=Read-XmpAcceptanceEvidence @([pscustomobject]@{event='engine';a=99;b=1;c=0},[pscustomobject]@{event='ipc';a=1;b=0;c=7})
if($r.checks.authenticatedIPC -ne 'BLOCKED'){throw 'Unverified process promoted to authenticated game'}
$r=Read-XmpAcceptanceEvidence @([pscustomobject]@{event='chat';a=1;b=1})
if($r.checks.chatCommandSubmission -ne 'PASS' -or $r.checks.serverChatEcho -ne 'PASS' -or $r.chatDelivery -ne 'BLOCKED'){throw 'Chat observations misrepresented as delivery'}
# Actual Windows PowerShell diagnostic failure path, no game/runtime and no UI.
$empty=Join-Path $env:TEMP ('Xmp-acceptance-missing-'+[guid]::NewGuid().ToString('N'));New-Item -ItemType Directory $empty|Out-Null
$out=Join-Path $empty 'report'
& "$PSScriptRoot/Invoke-XmpGameDiagnostic.ps1" -RuntimeRoot $empty -OutputRoot $out -CheckOnly -Language en
$report=Get-Content (Join-Path $out 'report.json') -Raw|ConvertFrom-Json
if($report.checks.package -ne 'FAIL' -or $report.checks.gameProcess -ne 'BLOCKED' -or $report.classification -ne 'GAMEPLAY-UNVERIFIED' -or !$report.issues[0].recovery){throw 'Missing-runtime actual diagnostic did not fail safely/actionably'}
'PASS Windows PowerShell missing-runtime diagnostic; SIMULATED numeric evidence classification. No GTA/server.'|Set-Content (Join-Path $Output 'acceptance-run.log')
