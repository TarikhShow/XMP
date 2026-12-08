# Shared install/launch preflight. No downloads; only documented Microsoft sources.
[CmdletBinding()]
param([string]$RuntimeRoot=$PSScriptRoot,[string]$Output,[switch]$RequireReady)
$ErrorActionPreference='Stop'
if($RequireReady){& (Join-Path $RuntimeRoot 'Manage-XmpRuntime.ps1') -Action Verify -Destination $RuntimeRoot | Out-Null}
$missing=@();$invalid=@()
$system=if([Environment]::Is64BitOperatingSystem){Join-Path $env:WINDIR 'SysWOW64'}else{Join-Path $env:WINDIR 'System32'}
foreach($name in @('d3dx9_43.dll','d3dcompiler_43.dll','xinput1_3.dll')){
 # Engine DLL search includes mta and the application directory; system x86 last.
 $found=@((Join-Path $RuntimeRoot "mta/$name"),(Join-Path $RuntimeRoot $name),(Join-Path $system $name)) | Where-Object {Test-Path -LiteralPath $_ -PathType Leaf} | Select-Object -First 1
 if(!$found){$missing+=$name;continue}
 try{$b=[IO.File]::ReadAllBytes($found);$offset=[BitConverter]::ToInt32($b,60);if($b.Length -lt 128 -or $offset -lt 64 -or $offset+26 -gt $b.Length -or [BitConverter]::ToUInt32($b,$offset) -ne 17744 -or [BitConverter]::ToUInt16($b,$offset+4) -ne 332){$invalid+=$name}}catch{$invalid+=$name}
}
$result=[ordered]@{schema=1;category='prerequisite';status='PASS';missing=$missing;invalidArchitecture=$invalid;windowsX64=[Environment]::Is64BitOperatingSystem;instructions='Install Microsoft DirectX End-User Runtimes (June 2010), then re-run this check. DirectX 12 does not include these optional x86 libraries. No loose DLL downloads. No prerequisites are downloaded or executed automatically.';microsoftOffline='https://www.microsoft.com/en-us/download/details.aspx?id=8109';microsoftWeb='https://www.microsoft.com/en-us/download/details.aspx?id=35'}
if($missing.Count -or $invalid.Count -or !$result.windowsX64){$result.status='FAIL'}
if($Output){$result | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $Output -Encoding UTF8}
if($RequireReady -and $result.status -ne 'PASS'){Write-Host ($result | ConvertTo-Json -Depth 5);exit 20}
[pscustomobject]$result
