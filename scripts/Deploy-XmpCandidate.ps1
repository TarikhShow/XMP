# Per-user, side-by-side native candidate lifecycle. Never edits GTA/MTA registration.
param([ValidateSet('Install','Uninstall')][string]$Action,[Parameter(Mandatory=$true)][string]$Root,[Parameter(Mandatory=$true)][ValidatePattern('^[a-f0-9]{12}$')][string]$Build,[string]$Payload,[string]$LogPath,[string]$SetupPath)
$ErrorActionPreference='Stop'
trap { if($LogPath){($_ | Out-String) | Set-Content -LiteralPath $LogPath}; throw }
# PowerShell 7 callers can export an incompatible PSModulePath to Windows PowerShell.
Import-Module (Join-Path $PSHOME 'Modules\Microsoft.PowerShell.Utility') -Force
$rootPath=[IO.Path]::GetFullPath($Root).TrimEnd('\')
if($rootPath -eq [IO.Path]::GetPathRoot($rootPath).TrimEnd('\')){throw 'Refusing drive root'}
function NoLink([string]$Path){$p=[IO.Path]::GetFullPath($Path);while($p){if((Test-Path -LiteralPath $p) -and ((Get-Item -LiteralPath $p -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Reparse installation/config path refused'};$p=[IO.Path]::GetDirectoryName($p)}}
NoLink $rootPath
$receipt=Join-Path $rootPath '.xmp-candidate-root'
$dest=Join-Path $rootPath "versions\$Build"
$pointer=Join-Path $rootPath 'current-version.txt'
# Generated metadata is writable user data too: refuse junction/symlink redirection
# before any receipt, pointer, cache checksum or prerequisite write.
foreach($path in @($receipt,$dest,$pointer,($pointer+'.new'),(Join-Path $rootPath 'prerequisites.json'),(Join-Path $rootPath "Setup-$Build.sha256"))){NoLink $path}
if((Test-Path $rootPath) -and @(Get-ChildItem -LiteralPath $rootPath -Force).Count -and (!(Test-Path $receipt) -or (Get-Content $receipt -Raw).Trim() -ne 'XMP native candidate')){throw 'Choose an empty directory or an existing owned XMP native candidate root'}
if($Action -eq 'Install'){
 if(!$Payload){throw 'Missing verified payload'}
 $preflight=Join-Path $Payload 'Test-XmpPrerequisites.ps1'
 $before=& $preflight -RuntimeRoot $Payload
 Write-Output ('Prerequisites BEFORE install: '+($before | ConvertTo-Json -Compress))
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
 # Retain the exact running Setup for offline Repair; preserve a modified cache
 # as a uniquely named backup before replacing it with this trusted installer.
 if($SetupPath){
  $cached=Join-Path $rootPath "Setup-$Build.exe";NoLink $cached
  if((Test-Path -LiteralPath $cached) -and (Get-FileHash -LiteralPath $cached).Hash -ne (Get-FileHash -LiteralPath $SetupPath).Hash){Move-Item -LiteralPath $cached -Destination ($cached+'.owner-backup-'+[Guid]::NewGuid().ToString('N'))}
  if(!(Test-Path -LiteralPath $cached)){Copy-Item -LiteralPath $SetupPath -Destination $cached}
  if((Get-FileHash -LiteralPath $cached).Hash -ne (Get-FileHash -LiteralPath $SetupPath).Hash){throw 'Retained Setup integrity mismatch'}
  (Get-FileHash -LiteralPath $cached).Hash|Set-Content -LiteralPath (Join-Path $rootPath "Setup-$Build.sha256") -Encoding ascii
 }
 $next=$pointer+'.new' 
 Set-Content -LiteralPath $next -Value $Build -Encoding ASCII
 if(Test-Path $pointer){[IO.File]::Replace($next,$pointer,($pointer+'.previous-'+[Guid]::NewGuid().ToString('N')))}else{[IO.File]::Move($next,$pointer)}
 $after=& (Join-Path $dest 'Test-XmpPrerequisites.ps1') -RuntimeRoot $dest -Output (Join-Path $rootPath 'prerequisites.json')
 Write-Output ('Prerequisites AFTER install: '+($after | ConvertTo-Json -Compress))
 if($after.status -ne 'PASS'){exit 20}
}else{
 if(!(Test-Path $receipt)){throw 'No owned candidate root'}
 $manage=Join-Path $PSScriptRoot 'Manage-XmpRuntime.ps1'
 & $manage -Action Uninstall -Destination $dest
 # Shared Start-menu entries may now belong to another root/version. Remove
 # only exact targets AND arguments created for this owned installation.
 $shell=New-Object -ComObject WScript.Shell
 $programs=Join-Path ([Environment]::GetFolderPath('Programs')) 'XMP Native'
 $links=@{
  'XMP.lnk'=@((Join-Path $dest 'XMP.exe'),'');
  'Repair XMP.lnk'=@((Join-Path $rootPath "Setup-$Build.exe"),("/D=$rootPath"));
  'Verify XMP.lnk'=@((Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe'),('-NoProfile -STA -ExecutionPolicy Bypass -File "'+$dest+'\Verify-XmpInstallation.ps1" -RuntimeRoot "'+$dest+'"'));
  'Real-game diagnostics.lnk'=@((Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe'),('-NoProfile -STA -ExecutionPolicy Bypass -File "'+$dest+'\Invoke-XmpGameDiagnostic.ps1" -RuntimeRoot "'+$dest+'"'))
 }
 foreach($name in $links.Keys){$path=Join-Path $programs $name;NoLink $path;if(Test-Path -LiteralPath $path){$link=$shell.CreateShortcut($path);if($link.TargetPath -eq $links[$name][0] -and $link.Arguments -eq $links[$name][1]){Remove-Item -LiteralPath $path}}}
 if((Test-Path $pointer) -and (Get-Content $pointer -Raw).Trim() -eq $Build){Remove-Item -LiteralPath $pointer}
 $cached=Join-Path $rootPath "Setup-$Build.exe";$cacheReceipt=Join-Path $rootPath "Setup-$Build.sha256"
 NoLink $cached;NoLink $cacheReceipt
 if((Test-Path -LiteralPath $cached) -and (Test-Path -LiteralPath $cacheReceipt) -and (Get-FileHash -LiteralPath $cached).Hash -eq (Get-Content -LiteralPath $cacheReceipt -Raw).Trim()){Remove-Item -LiteralPath $cached;Remove-Item -LiteralPath $cacheReceipt}
 # Retain directory skeleton rather than traverse unknown user-added junctions.
}
