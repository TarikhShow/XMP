# XMP per-user versioned runtime installer/repair/uninstaller. GPL-3.0-only.
# Never edits GTA, registry, existing MTA or unrelated files. No elevation needed.
[CmdletBinding()]
param(
 [Parameter(Mandatory=$true)][ValidateSet('Install','Verify','Repair','Uninstall')][string]$Action,
 [Parameter(Mandatory=$true)][string]$Destination,
 [string]$SourceRuntime
)
$ErrorActionPreference='Stop'
$dest=[IO.Path]::GetFullPath($Destination).TrimEnd([char[]]'\/')
if($dest -eq [IO.Path]::GetPathRoot($dest).TrimEnd([char[]]'\/')){throw 'Cannot manage a drive root'}
function SafePath([string]$Root,[string]$Relative){
 if([IO.Path]::IsPathRooted($Relative) -or $Relative -match '(^|[\\/])\.\.([\\/]|$)|:' -or !$Relative){throw 'Unsafe manifest path'}
 $p=[IO.Path]::GetFullPath((Join-Path $Root $Relative))
 if(!$p.StartsWith($Root+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Path outside installation'}
 $walk=$p
 while($walk -and $walk.Length -ge $Root.Length){
  if((Test-Path -LiteralPath $walk) -and ((Get-Item -LiteralPath $walk -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Reparse points are not managed'}
  $walk=[IO.Path]::GetDirectoryName($walk)
 }
 return $p
}
# Check ancestors too, so a junction above Destination cannot redirect file operations.
$ancestor=$dest
while($ancestor){if((Test-Path -LiteralPath $ancestor) -and ((Get-Item -LiteralPath $ancestor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Installation ancestor is a reparse point'};$ancestor=[IO.Path]::GetDirectoryName($ancestor)}
$marker=Join-Path $dest '.xmp-install.json'
# Verification is read-only for both tracked installs and complete portable ZIPs.
# Install/repair/uninstall still require ownership and never infer it from a ZIP.
if($Action -eq 'Verify' -and !(Test-Path -LiteralPath $marker)){$marker=Join-Path $dest 'runtime-manifest.json'}
function ReadManifest([string]$Path){
 $m=Get-Content -LiteralPath $Path -Raw | ConvertFrom-Json
 if($m.schema -ne 1 -or $m.product -ne 'XMP native runtime' -or $m.gameIncluded -ne $false -or !$m.fullComposeOutput -or $m.sourceCommit -notmatch '^[a-f0-9]{40}$' -or @($m.files).Count -lt 20){throw 'Invalid complete-runtime manifest'}
 $seen=@{}
 foreach($f in $m.files){
  $null=SafePath $dest $f.path
  if($f.path -in @('runtime-manifest.json','.xmp-install.json') -or $f.sha256 -notmatch '^[a-fA-F0-9]{64}$' -or $seen.ContainsKey($f.path)){throw 'Invalid/duplicate ownership entry'}
  $seen[$f.path]=$true
 }
 return $m
}
function HashMatches([string]$Path,[string]$Expected){
 if(!(Test-Path -LiteralPath $Path -PathType Leaf)){return $false}
 # No reliance on inherited PSModulePath or PS7-only utility exports.
 $stream=[IO.File]::OpenRead($Path);$sha=[Security.Cryptography.SHA256]::Create()
 try{$actual=[BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','');return $actual -eq $Expected}finally{$sha.Dispose();$stream.Dispose()}
}
if($Action -eq 'Install' -or $Action -eq 'Repair'){
 if(!$SourceRuntime){throw 'SourceRuntime required'}
 $source=[IO.Path]::GetFullPath($SourceRuntime).TrimEnd([char[]]'\/')
 if($source -eq $dest -or $source.StartsWith($dest+'\',[StringComparison]::OrdinalIgnoreCase) -or $dest.StartsWith($source+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Source and installed trees must be separate'}
 $m=ReadManifest (Join-Path $source 'runtime-manifest.json')
 foreach($f in $m.files){$p=SafePath $source $f.path;if(!(HashMatches $p $f.sha256)){throw "Source integrity failure: $($f.path)"}}
 if($Action -eq 'Install'){
  if((Test-Path -LiteralPath $dest) -and @(Get-ChildItem -LiteralPath $dest -Force).Count){throw 'Install requires an empty new version directory; upgrades are side-by-side, never overwrite user files'}
  New-Item -ItemType Directory -Force $dest | Out-Null
  # Write ownership before copies. An interrupted installation remains safely uninstallable.
  $m | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $marker -Encoding utf8
  foreach($f in $m.files){$p=SafePath $dest $f.path;New-Item -ItemType Directory -Force ([IO.Path]::GetDirectoryName($p)) | Out-Null;Copy-Item -LiteralPath (SafePath $source $f.path) -Destination $p}
  Copy-Item -LiteralPath (Join-Path $source 'runtime-manifest.json') -Destination (Join-Path $dest 'runtime-manifest.json')
 }else{
  $owned=ReadManifest $marker
  if($owned.sourceCommit -ne $m.sourceCommit -or (ConvertTo-Json $owned.files -Depth 6 -Compress) -ne (ConvertTo-Json $m.files -Depth 6 -Compress)){throw 'Repair requires the identical version/package manifest'}
  foreach($f in $m.files){
   $p=SafePath $dest $f.path
   if(HashMatches $p $f.sha256){continue}
   # Never overwrite modified configuration/user-visible text; preserve it for manual review.
   if((Test-Path -LiteralPath $p) -and [IO.Path]::GetExtension($p).ToLowerInvariant() -notin @('.exe','.dll','.pak','.bin','.dat')){throw "Modified user/config file retained: $($f.path)"}
   New-Item -ItemType Directory -Force ([IO.Path]::GetDirectoryName($p)) | Out-Null
   $temporary=$p+'.xmp-repair-'+[Guid]::NewGuid().ToString('N');Copy-Item -LiteralPath (SafePath $source $f.path) -Destination $temporary
   if(Test-Path -LiteralPath $p){$backup=$p+'.xmp-backup-'+[Guid]::NewGuid().ToString('N');[IO.File]::Replace($temporary,$p,$backup)}else{[IO.File]::Move($temporary,$p)}
  }
  # A terminated install may have ownership but no public manifest yet.
  $public=Join-Path $dest 'runtime-manifest.json'
  $publicMatches=$false
  if(Test-Path -LiteralPath $public){try{$pm=ReadManifest $public;$publicMatches=(ConvertTo-Json $pm -Depth 8 -Compress) -eq (ConvertTo-Json $m -Depth 8 -Compress)}catch{}}
  if(!$publicMatches){
   if(Test-Path -LiteralPath $public){Move-Item -LiteralPath $public -Destination ($public+'.xmp-backup-'+[Guid]::NewGuid().ToString('N'))}
   Copy-Item -LiteralPath (Join-Path $source 'runtime-manifest.json') -Destination $public
  }
 }
 Write-Output "$Action completed; no game launch or gameplay validation asserted."
}elseif($Action -eq 'Verify'){
 $m=ReadManifest $marker
 $public=ReadManifest (Join-Path $dest 'runtime-manifest.json')
 if((ConvertTo-Json $public -Depth 8 -Compress) -ne (ConvertTo-Json $m -Depth 8 -Compress)){throw 'Public and ownership manifests differ; repair with identical installer'}
 $bad=@($m.files | Where-Object {!(HashMatches (SafePath $dest $_.path) $_.sha256)})
 if($bad.Count){throw "Installed integrity failures: $($bad.Count); no files changed"}
 Write-Output 'PASS: installed package file integrity (not GTA/load/gameplay)'
}else{
 $m=ReadManifest $marker;$retained=0
 foreach($f in $m.files){$p=SafePath $dest $f.path;if(HashMatches $p $f.sha256){Remove-Item -LiteralPath $p}else{if(Test-Path -LiteralPath $p){$retained++}}}
 $manifest=Join-Path $dest 'runtime-manifest.json'
 # Metadata is removed only if it still corresponds to our owned version.
 if(Test-Path -LiteralPath $manifest){try{$installed=ReadManifest $manifest;if($installed.sourceCommit -eq $m.sourceCommit){Remove-Item -LiteralPath $manifest}}catch{Write-Warning 'Modified manifest retained'}}
 Remove-Item -LiteralPath $marker
 # No recursive directory removal: user files, logs, configs and repair backups survive.
 Write-Output "Uninstalled unchanged owned files only; $retained modified owned files retained. Unrelated files/directories untouched."
}
