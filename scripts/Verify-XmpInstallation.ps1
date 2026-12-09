# Native installed maintenance action. Read-only; repair always uses retained trusted Setup.
param([string]$RuntimeRoot=$PSScriptRoot,[switch]$NoUI,[string]$Output)
$ErrorActionPreference='Stop'
$result=[ordered]@{integrity='FAIL';prerequisites='BLOCKED';gameplay='BLOCKED';failure=$null;recovery='Run the retained XMP Setup from the Start menu to Repair. Modified configuration is preserved, not overwritten.'}
try{
 & (Join-Path $RuntimeRoot 'Manage-XmpRuntime.ps1') -Action Verify -Destination $RuntimeRoot | Out-Null
 $result.integrity='PASS'
 $prereq=& (Join-Path $RuntimeRoot 'Test-XmpPrerequisites.ps1') -RuntimeRoot $RuntimeRoot
 $result.prerequisites=$prereq.status;$result.missing=$prereq.missing;$result.invalidArchitecture=$prereq.invalidArchitecture
 if($prereq.status -ne 'PASS'){$result.recovery=$prereq.instructions+"`n"+$prereq.microsoftOffline}
}catch{$result.failure=$_.Exception.Message}
if($Output){$result|ConvertTo-Json -Depth 5|Set-Content -LiteralPath $Output -Encoding UTF8}
if(!$NoUI){
 Add-Type -AssemblyName System.Windows.Forms
 $profile=Join-Path $env:LOCALAPPDATA 'XMP/NativeProfile/desktop.ini';$fa=(Test-Path $profile) -and (Get-Content $profile -Raw) -match '(?m)^language=fa\s*$'
 $message=if($fa){"یکپارچگی فایل‌ها: $($result.integrity)`nپیش‌نیازها: $($result.prerequisites)`nگیم‌پلی: BLOCKED (آزمایش نشده)`n`nبرای ترمیم از Setup ذخیره‌شده در منوی Start استفاده کنید. فایل تنظیمات تغییرکرده بازنویسی نمی‌شود.`n"}else{"File integrity: $($result.integrity)`nPrerequisites: $($result.prerequisites)`nGameplay: BLOCKED (not exercised)`n`n"}
 $message+=$result.failure+"`n"+$result.recovery
 $null=[Windows.Forms.MessageBox]::Show($message,'XMP Native Beta — Verify','OK','Information')
}
[pscustomobject]$result
