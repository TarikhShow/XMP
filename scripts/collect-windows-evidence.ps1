# Artifact retrieval stays on Windows: sandbox cannot reach Azure redirect hosts.
param([Parameter(Mandatory=$true)][ValidatePattern('^[0-9]+$')][string]$RunId)
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$false
$raw=& gh run view $RunId --repo $env:GITHUB_REPOSITORY --json 'headSha,headBranch,status,conclusion,url'
if($LASTEXITCODE -ne 0){throw 'Cannot read source run'}
$run=$raw | ConvertFrom-Json
if($run.headBranch -ne 'arena/9b9dce2f-xmp' -or $run.status -ne 'completed' -or $run.conclusion -notin @('success','failure')){throw 'Refusing unfinished, cancelled or other-branch evidence source'}
$out=Join-Path (Get-Location) 'dist/collected-evidence'
& gh run download $RunId --repo $env:GITHUB_REPOSITORY --dir $out
if($LASTEXITCODE -ne 0){throw 'Artifact download failed'}
# GitHub limits both notice count and individual annotation message length.
# Emit a compact, chunked record rather than silently losing important later files.
$record=[ordered]@{sourceRun=$run;binaries=@();logs=@()}
if($run.conclusion -eq 'failure'){
    $failed=@(& gh run view $RunId --repo $env:GITHUB_REPOSITORY --log-failed)
    if($LASTEXITCODE -ne 0){throw 'Failed-job log retrieval failed on Windows'}
    $selected=@($failed | Select-String 'ValueError:|RuntimeError:|error C[0-9]+|error LNK[0-9]+|Exception:|Missing runtime|Source integrity|Hash mismatch|Unsafe manifest|Path outside|Reparse|Cannot bind|Invalid/duplicate|Invalid complete|Refusing|repair failed|Repair failed|Missing real|Uninstall damaged|Modified config|Install requires' | Select-Object -First 12 | ForEach-Object {$_.Line})
    $record.logs+=@{scope='failed-build';file='failed-job-errors.log';text=($selected -join "`n")}
}
foreach($file in Get-ChildItem $out -Recurse -File){
    $relative=[IO.Path]::GetRelativePath($out,$file.FullName)
    $scope=if($relative -match 'native-baseline-'){'baseline'}elseif($relative -match 'native-patched-'){'patched'}else{'independent-ipc'}
    if($file.Extension -in @('.exe','.dll')){
        $b=[IO.File]::ReadAllBytes($file.FullName);$pe=[BitConverter]::ToUInt32($b,60)
        $record.binaries+=@{scope=$scope;file=$file.Name;sha256=(Get-FileHash $file.FullName).Hash;machine=[BitConverter]::ToUInt16($b,$pe+4);optionalMagic=[BitConverter]::ToUInt16($b,$pe+24)}
    }
    $text=$null
    if($file.Name -eq 'core-exports.log'){
        $text=(Get-Content $file.FullName | Select-String 'XmpNativeObserve|InitializeCore|number of names|number of functions' | ForEach-Object {$_.Line}) -join "`n"
    }elseif($file.Name -in @('control-compile.log','pipe-compile.log')){
        $text=(Get-Content $file.FullName | Select-String 'cl.exe:|link.exe:|WindowsSDKVersion=|VCToolsVersion=' | ForEach-Object {$_.Line}) -join "`n"
    }elseif($file.Name -eq 'core-headers.log'){
        $text=(Get-Content $file.FullName | Select-String 'machine \(x86\)|magic #|linker version' | ForEach-Object {$_.Line}) -join "`n"
    }elseif($file.Name -eq 'core-imports.log'){
        $text=(Get-Content $file.FullName | Select-String '^    .*\.dll$' | ForEach-Object {$_.Line}) -join "`n"
    }elseif($file.Name -eq 'native-core.vcxproj'){
        $all=Get-Content $file.FullName
        $text=(@($all | Select-String 'Runtime.cpp|Menu.cpp' | ForEach-Object {$_.Line}) + @($all | Select-String 'PrecompiledHeader>|WindowsTargetPlatformVersion|PlatformToolset' | Select-Object -First 5 | ForEach-Object {$_.Line})) -join "`n"
    }elseif($file.Name -eq 'engine-build.log'){
        $text=(Get-Content $file.FullName -Tail 5) -join "`n"
    }
    if($null -ne $text){$record.logs+=@{scope=$scope;file=$file.Name;text=$text}}
}
$json=$record | ConvertTo-Json -Depth 8 -Compress
if($json.Length -gt 31500){throw 'Evidence exceeds bounded annotation budget; do not silently truncate'}
$count=[int][Math]::Ceiling($json.Length/3500.0)
for($i=0;$i -lt $count;$i++){
    $part=$json.Substring($i*3500,[Math]::Min(3500,$json.Length-$i*3500))
    $safe=$part.Replace('%','%25').Replace("`r",'%0D').Replace("`n",'%0A')
    Write-Host "::notice title=artifact-evidence-$($i+1)-of-${count}::$safe"
}
# Phase 6: exercise the actual downloaded native owner window without starting GTA.
$owners=@(Get-ChildItem $out -Filter 'XMP.exe' -Recurse -File)
if($owners.Count -eq 1){
    $ui=Join-Path (Get-Location) 'dist/native-owner-ui'
    New-Item -ItemType Directory -Force $ui | Out-Null
    & "$PSScriptRoot/test-native-owner-ui.ps1" -Executable $owners[0].FullName -Output $ui
}
