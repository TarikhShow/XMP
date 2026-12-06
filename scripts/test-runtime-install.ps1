# Real Windows filesystem install/repair/uninstall test; no GTA/game simulation claims.
param([Parameter(Mandatory=$true)][string]$Runtime,[Parameter(Mandatory=$true)][string]$Output)
$ErrorActionPreference='Stop'
$manage=Join-Path $PSScriptRoot 'Manage-XmpRuntime.ps1'
$test=Join-Path $env:RUNNER_TEMP ('xmp-install-'+[Guid]::NewGuid().ToString('N'))
$dest=Join-Path $test 'version-1'
New-Item -ItemType Directory -Force $test | Out-Null
try {
 & $manage -Action Install -SourceRuntime $Runtime -Destination $dest
 & $manage -Action Verify -Destination $dest
 $sentinel=Join-Path $dest 'OWNER-UNRELATED.txt';Set-Content $sentinel 'keep me'
 $expected=(Get-FileHash (Join-Path $Runtime 'XMP.exe')).Hash
 [IO.File]::WriteAllText((Join-Path $dest 'XMP.exe'),'corruption for repair test')
 $rejected=$false;try{& $manage -Action Verify -Destination $dest}catch{$rejected=$true}
 if(!$rejected){throw 'Corruption not detected'}
 & $manage -Action Repair -SourceRuntime $Runtime -Destination $dest
 if((Get-FileHash (Join-Path $dest 'XMP.exe')).Hash -ne $expected){throw 'Repair failed'}
 & $manage -Action Verify -Destination $dest
 $config=Get-ChildItem (Join-Path $dest 'MTA/config') -File | Select-Object -First 1
 if(!$config){throw 'Missing real composed config test input'}
 Add-Content $config.FullName 'OWNER MODIFIED CONFIG'
 & $manage -Action Uninstall -Destination $dest
 if(!(Test-Path $sentinel) -or (Get-Content $sentinel -Raw).Trim() -ne 'keep me'){throw 'Uninstall damaged unrelated file'}
 if(!(Test-Path $config.FullName) -or (Get-Content $config.FullName -Raw) -notmatch 'OWNER MODIFIED CONFIG'){throw 'Modified config not retained'}
 if(Test-Path (Join-Path $dest 'XMP.exe')){throw 'Unchanged binary not removed'}
 $rejected=$false;try{& $manage -Action Install -SourceRuntime $Runtime -Destination $dest}catch{$rejected=$true}
 if(!$rejected){throw 'Nonempty user directory accepted'}
 $summary=@{classification='PASS';scope='Real Windows full runtime install/integrity/corruption/repair/uninstall with unrelated and modified-file preservation; no game launch';gameplay='BLOCKED'}
 $summary | ConvertTo-Json | Set-Content $Output
 Write-Host ('::notice title=runtime-installer-test::'+($summary|ConvertTo-Json -Compress))
} catch {
 $message=$_.Exception.Message.Replace('%','%25').Replace("`r",'%0D').Replace("`n",'%0A')
 Write-Host "::error title=runtime-installer-test::$message"
 throw
} finally {
 # Deliberately retain the private CI test tree on failure; runner later expires.
 Write-Host 'Isolated installer test completed; no registry or GTA installation was changed.'
}
