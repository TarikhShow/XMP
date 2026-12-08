# Per-user, side-by-side native candidate lifecycle. Never edits GTA/MTA registration.
param([ValidateSet('Install','Uninstall')][string]$Action,[Parameter(Mandatory=$true)][string]$Root,[Parameter(Mandatory=$true)][ValidatePattern('^[a-f0-9]{12}$')][string]$Build,[string]$Payload,[string]$LogPath)
$ErrorActionPreference='Stop'
trap { if($LogPath){($_ | Out-String) | Set-Content -LiteralPath $LogPath}; throw }
# PowerShell 7 callers can export an incompatible PSModulePath to Windows PowerShell.
Import-Module (Join-Path $PSHOME 'Modules\Microsoft.PowerShell.Utility') -Force
$rootPath=[IO.Path]::GetFullPath($Root).TrimEnd('\')
if($rootPath -eq [IO.Path]::GetPathRoot($rootPath).TrimEnd('\')){throw 'Refusing drive root'}
function NoLink([string]$Path){$p=[IO.Path]::GetFullPath($Path);while($p){if((Test-Path -LiteralPath $p) -and ((Get-Item -LiteralPath $p -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Reparse installation/config path refused'};$p=[IO.Path]::GetDirectoryName($p)}}
NoLink $rootPath
$receipt=Join-Path $rootPath '.xmp-candidate-root'
if((Test-Path $rootPath) -and @(Get-ChildItem -LiteralPath $rootPath -Force).Count -and (!(Test-Path $receipt) -or (Get-Content $receipt -Raw).Trim() -ne 'XMP native candidate')){throw 'Choose an empty directory or an existing owned XMP native candidate root'}
$dest=Join-Path $rootPath "versions\$Build"
$pointer=Join-Path $rootPath 'current-version.txt'
if($Action -eq 'Install'){
 if(!$Payload){throw 'Missing verified payload'}
 $previous='';if(Test-Path $pointer){$previous=(Get-Content $pointer -Raw).Trim();if($previous -notmatch '^[a-f0-9]{12}$'){throw 'Invalid installed-version pointer'}}
 New-Item -ItemType Directory -Path $rootPath -Force | Out-Null
 Set-Content -LiteralPath $receipt -Value 'XMP native candidate' -Encoding ASCII
 $manage=Join-Path $Payload 'Manage-XmpRuntime.ps1'
 if(Test-Path (Join-Path $dest '.xmp-install.json')){& $manage -Action Repair -SourceRuntime $Payload -Destination $dest}else{& $manage -Action Install -SourceRuntime $Payload -Destination $dest}
 & $manage -Action Verify -Destination $dest
 # Generated user settings are not package payload. Copy only known settings to
 # a fresh version; never replace existing settings and never log their contents.
 if($previous -and $previous -ne $Build){
  foreach($relative in @('mta/config/coreconfig.xml','mta/config/servercache.xml')){
   $old=Join-Path (Join-Path $rootPath "versions\$previous") $relative;$new=Join-Path $dest $relative
   NoLink $old;NoLink $new
   if((Test-Path -LiteralPath $old -PathType Leaf) -and !(Test-Path -LiteralPath $new)){New-Item -ItemType Directory -Path ([IO.Path]::GetDirectoryName($new)) -Force | Out-Null;Copy-Item -LiteralPath $old -Destination $new}
  }
 }
 Set-Content -LiteralPath $receipt -Value 'XMP native candidate' -Encoding ASCII
 Set-Content -LiteralPath $pointer -Value $Build -Encoding ASCII
}else{
 if(!(Test-Path $receipt)){throw 'No owned candidate root'}
 $manage=Join-Path $PSScriptRoot 'Manage-XmpRuntime.ps1'
 & $manage -Action Uninstall -Destination $dest
 if((Test-Path $pointer) -and (Get-Content $pointer -Raw).Trim() -eq $Build){Remove-Item -LiteralPath $pointer}
 # Empty directories only. Modified files/configs/backups remain, never /r.
 if(Test-Path $dest){Get-ChildItem -LiteralPath $dest -Directory -Recurse | Sort-Object {$_.FullName.Length} -Descending | ForEach-Object {if(!@(Get-ChildItem -LiteralPath $_.FullName -Force).Count){Remove-Item -LiteralPath $_.FullName}};if(!@(Get-ChildItem -LiteralPath $dest -Force).Count){Remove-Item -LiteralPath $dest}}
}
