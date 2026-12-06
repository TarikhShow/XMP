# Artifact retrieval stays on Windows: sandbox cannot reach Azure redirect hosts.
param([Parameter(Mandatory=$true)][ValidatePattern('^[0-9]+$')][string]$RunId)
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$false
$raw=& gh run view $RunId --repo $env:GITHUB_REPOSITORY --json headSha,headBranch,status,conclusion,url
if($LASTEXITCODE -ne 0){throw 'Cannot read source run'}
$run=$raw | ConvertFrom-Json
if($run.headBranch -ne 'arena/9b9dce2f-xmp' -or $run.status -ne 'completed' -or $run.conclusion -ne 'success'){throw 'Refusing non-successful or other-branch evidence source'}
$out=Join-Path (Get-Location) 'dist/collected-evidence'
& gh run download $RunId --repo $env:GITHUB_REPOSITORY --dir $out
if($LASTEXITCODE -ne 0){throw 'Artifact download failed'}
function Notice([string]$Title,[string]$Text){
    if($Text.Length -gt 48000){$Text=$Text.Substring(0,48000)+"`n[annotation truncated; full original artifact retained]"}
    Write-Host "::notice title=$Title::$($Text.Replace('%','%25').Replace("`r",'%0D').Replace("`n",'%0A'))"
}
Notice 'source-run' $raw
$hashes=@(Get-ChildItem $out -Recurse -File | Where-Object {$_.Extension -in @('.exe','.dll')} | ForEach-Object {@{file=[IO.Path]::GetRelativePath($out,$_.FullName);sha256=(Get-FileHash $_.FullName).Hash}})
Notice 'downloaded-binary-hashes' ($hashes | ConvertTo-Json -Depth 4)
# GitHub caps notices per step: group selected files instead of dropping later evidence.
$groups=@{}
foreach($file in Get-ChildItem $out -Recurse -File){
    $relative=[IO.Path]::GetRelativePath($out,$file.FullName)
    $group=($relative -split '[\\/]')[0]
    $text=$null
    if($file.Name -in @('core-exports.log','control-compile.log','pipe-compile.log','core-headers.log','core-imports.log')){
        $text=Get-Content $file.FullName -Raw
    }elseif($file.Name -eq 'native-core.vcxproj'){
        $lines=Get-Content $file.FullName | Select-String 'Runtime.cpp|Menu.cpp|PrecompiledHeader>|WindowsTargetPlatformVersion|PlatformToolset'
        $text=($lines | ForEach-Object {$_.Line}) -join "`n"
    }elseif($file.Name -eq 'engine-build.log'){
        $text=(Get-Content $file.FullName -Tail 18) -join "`n"
    }
    if($null -ne $text){$groups[$group]+="`n===== $relative =====`n$text`n"}
}
foreach($key in $groups.Keys){Notice $key $groups[$key]}
