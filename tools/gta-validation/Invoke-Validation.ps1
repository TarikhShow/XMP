# Owner-operated validation only. No game downloads, installation, registry edits or bypasses.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$RuntimeRoot,
    [Parameter(Mandatory=$true)][string]$GtaRoot,
    [Parameter(Mandatory=$true)][string]$ControlPath,
    [Parameter(Mandatory=$true)][string]$InventoryPath,
    [Parameter(Mandatory=$true)][string]$OutputRoot,
    [switch]$Launch
)
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$false
if ($PSVersionTable.PSVersion.Major -lt 7 -or !$IsWindows -or ![Environment]::Is64BitOperatingSystem) { throw 'Use PowerShell 7 on Windows x64 in an interactive owner session' }
$runtime=[IO.Path]::GetFullPath($RuntimeRoot).TrimEnd([char[]]'\/')
$gta=[IO.Path]::GetFullPath($GtaRoot).TrimEnd([char[]]'\/')
if($runtime -eq $gta -or $runtime.StartsWith($gta+'\',[StringComparison]::OrdinalIgnoreCase) -or $gta.StartsWith($runtime+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'GTA and isolated runtime directories must not overlap'}
if(Test-Path $OutputRoot){throw 'Use a NEW evidence output directory; do not overwrite original failures'}
$out=[IO.Path]::GetFullPath($OutputRoot)
if($out.StartsWith($runtime+'\',[StringComparison]::OrdinalIgnoreCase) -or $out -eq $runtime -or $out.StartsWith($gta+'\',[StringComparison]::OrdinalIgnoreCase) -or $out -eq $gta){throw 'Evidence directory must be outside both installations'}
New-Item -ItemType Directory $out | Out-Null
$expected=Get-Content "$PSScriptRoot/expected-artifact.json" -Raw | ConvertFrom-Json
$result=[ordered]@{sourceCommit=$expected.sourceCommit;runId=$expected.runId;preflight='BLOCKED';launch='BLOCKED';actualEngineIPC='BLOCKED';menu='BLOCKED';focus='BLOCKED';lifecycle='BLOCKED';publicServer='BLOCKED';disconnect='BLOCKED';shutdown='BLOCKED';os=[Environment]::OSVersion.VersionString;startedUtc=[DateTime]::UtcNow.ToString('o');commands=@();failure=$null}
$oldSession=$env:XMP_CONTROL_SESSION;$oldToken=$env:XMP_CONTROL_TOKEN
function VerifyHash([string]$Path,[string]$Hash){
    if(!(Test-Path -LiteralPath $Path -PathType Leaf)){throw "Required file missing: $([IO.Path]::GetFileName($Path))"}
    if((Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $Hash){throw "Hash mismatch: $([IO.Path]::GetFileName($Path))"}
}
try {
    if(!(Test-Path -LiteralPath (Join-Path $gta 'gta_sa.exe') -PathType Leaf)){throw 'Owner-provided gta_sa.exe not found; compatibility/licensing are NOT established by presence'}
    foreach($item in $expected.files){
        $path=if($item.label -eq 'xmp-control'){[IO.Path]::GetFullPath($ControlPath)}else{Join-Path $runtime $item.path}
        VerifyHash $path $item.sha256
    }
    # The seven-binary overlay alone cannot satisfy this full original runtime inventory.
    $inventory=@(Get-Content -LiteralPath $InventoryPath -Raw | ConvertFrom-Json)
    if($inventory.Count -lt 10){throw 'Incomplete runtime inventory; use FULL original CI runtime-binaries.json, not annotation excerpts'}
    foreach($entry in $inventory){
        if(!$entry.file -or $entry.sha256 -notmatch '^[0-9a-fA-F]{64}$' -or [IO.Path]::IsPathRooted($entry.file)){throw 'Invalid inventory entry'}
        $path=[IO.Path]::GetFullPath((Join-Path $runtime $entry.file))
        if(!$path.StartsWith($runtime+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Inventory path escapes isolated runtime'}
        VerifyHash $path $entry.sha256
    }
    foreach($name in @('MTA/cgui','MTA/locale','skins','mods/deathmatch','MTA/CEF')){
        if(!(Test-Path (Join-Path $runtime $name) -PathType Container)){throw "Missing runtime data directory: $name"}
    }
    Copy-Item "$PSScriptRoot/expected-artifact.json" "$out/expected-artifact.json"
    Copy-Item -LiteralPath $InventoryPath -Destination "$out/runtime-binaries.json"
    $result.preflight='PASS'
    if(!$Launch){Write-Host 'Preflight PASS only. No launch performed. Review guide, then opt in with -Launch and a NEW OutputRoot.';return}
    if(Get-Process -Name 'gta_sa' -ErrorAction SilentlyContinue){throw 'Close the existing GTA session normally before isolated testing'}
    if(![Environment]::UserInteractive){throw 'Interactive owner desktop required; do not use a headless hosted runner as gameplay proof'}
    if((Read-Host 'Confirm authorized legitimate supported GTA and isolated runtime: type AUTHORISED') -cne 'AUTHORISED'){throw 'Owner authorization not confirmed'}
    $env:XMP_CONTROL_SESSION=[Convert]::ToHexString([Security.Cryptography.RandomNumberGenerator]::GetBytes(16)).ToLowerInvariant()
    $env:XMP_CONTROL_TOKEN=[Convert]::ToHexString([Security.Cryptography.RandomNumberGenerator]::GetBytes(32)).ToLowerInvariant()
    # Child inherits ephemeral capability. Never print environment, token or command transcript.
    $bootstrap=Start-Process -FilePath (Join-Path $runtime 'Multi Theft Auto.exe') -WorkingDirectory $runtime -PassThru
    $result.bootstrapStarted=$true # NOT proof of actual GTA/native initialization.
    Write-Host 'Select your legitimate GTA install in the normal MTA prompt if requested. Do not bypass any compatibility/integrity rejection.'
    $targetText=Read-Host 'Enter actual game PID hosting THIS core.dll (not bootstrap PID); inspect Task Manager'
    [int]$targetId=0
    if(![int]::TryParse($targetText,[ref]$targetId) -or $targetId -le 0){throw 'Invalid PID'}
    $game=Get-Process -Id $targetId
    $core=@($game.Modules | Where-Object {$_.ModuleName -ieq 'core.dll'})
    if($core.Count -ne 1 -or ![String]::Equals([IO.Path]::GetFullPath($core[0].FileName),(Join-Path $runtime 'mta/core.dll'),[StringComparison]::OrdinalIgnoreCase)){throw 'PID not verified as hosting isolated tested core.dll; no control commands sent'}
    $result.modulePathVerified=$true;$result.gamePid=$targetId
    # Module observation proves a mapped DLL, not native initialization or menu behavior.
    $id=0
    while($true){
        $op=Read-Host 'Operation: status, settings, menu, disconnect, shutdown, finish (capture screenshots manually)'
        if($op -eq 'finish'){break}
        if($op -notin @('status','settings','menu','disconnect','shutdown')){Write-Host 'Not an allowed operation';continue}
        $id++
        $lines=@(& $ControlPath "$targetId" "$id" $op 2>&1 | ForEach-Object {"$_"});$exit=$LASTEXITCODE
        $record=[ordered]@{utc=[DateTime]::UtcNow.ToString('o');requestId=$id;operation=$op;exitCode=$exit;output=$lines}
        $result.commands+=$record
        $record | ConvertTo-Json -Depth 5 -Compress | Add-Content "$out/ipc.jsonl" -Encoding utf8
        $lines | ForEach-Object {Write-Host $_}
        if($op -eq 'status' -and $exit -eq 0 -and ($lines -match '^result=0 state=')){$result.actualEngineIPC='PASS'}
        if($op -eq 'shutdown'){break}
    }
    Write-Host 'No GUI/gameplay result was auto-marked PASS. Complete checklist using actual observations; review logs before sharing.'
} catch {
    # Do not persist exceptions containing local paths, environment or arbitrary module metadata.
    $result.failure='Validation stopped; inspect console locally. No automatic game/GUI success inferred.'
    Write-Warning 'Validation stopped. Original directory retained. If the game remains running, close it normally; the harness never force-kills it.'
    throw
} finally {
    $env:XMP_CONTROL_SESSION=$oldSession;$env:XMP_CONTROL_TOKEN=$oldToken
    $result.finishedUtc=[DateTime]::UtcNow.ToString('o')
    $result | ConvertTo-Json -Depth 8 | Set-Content "$out/session.json" -Encoding utf8
}
