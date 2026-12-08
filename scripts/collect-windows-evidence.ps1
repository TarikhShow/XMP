# Artifact retrieval stays on Windows: sandbox cannot reach Azure redirect hosts.
param([Parameter(Mandatory=$true)][ValidatePattern('^[0-9]+$')][string]$RunId)
$ErrorActionPreference='Stop'
trap { Write-Output "::error::$($_.Exception.Message.Replace("`n",'%0A'))"; throw }
$PSNativeCommandUseErrorActionPreference=$false
$raw=& gh run view $RunId --repo $env:GITHUB_REPOSITORY --json 'headSha,headBranch,status,conclusion,url'
if($LASTEXITCODE -ne 0){throw 'Cannot read source run'}
$run=$raw | ConvertFrom-Json
if($run.headBranch -ne 'arena/9b9dce2f-xmp' -or $run.status -ne 'completed' -or $run.conclusion -notin @('success','failure','cancelled')){throw 'Refusing unfinished or other-branch evidence source'}
$out=Join-Path (Get-Location) 'dist/collected-evidence'
& gh run download $RunId --repo $env:GITHUB_REPOSITORY --dir $out
if($LASTEXITCODE -ne 0){throw 'Artifact download failed'}
# GitHub limits both notice count and individual annotation message length.
# Emit a compact, chunked record rather than silently losing important later files.
$record=[ordered]@{sourceRun=$run;binaries=@();logs=@()}
if($run.conclusion -in @('failure','cancelled')){
    $failed=@(& gh run view $RunId --repo $env:GITHUB_REPOSITORY --log)
    if($LASTEXITCODE -ne 0){throw 'Failed-job log retrieval failed on Windows'}
    $selected=@($failed | Where-Object {$_ -match 'MSVC x86 patched|native-installer /'} | Select-String 'NSIS|makensis|Deploy-Xmp|Native-.*Setup|Exception:|Error:|At .*ps1|ExecToLog|Install|Uninstall|ValueError:|RuntimeError:|error C[0-9]+|error LNK[0-9]+|Exception:|Missing runtime|Source integrity|Hash mismatch|Unsafe manifest|Path outside|Reparse|Cannot bind|Invalid/duplicate|Invalid complete|Refusing|repair failed|Repair failed|Missing real|Uninstall damaged|Modified config|Install requires' | Select-Object -Last 45 | ForEach-Object {$_.Line})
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
    if($file.Name -in @('installer-result.json','installer-test.json','installer-diagnostic-test.json')){
        $text=Get-Content $file.FullName -Raw
    }elseif($file.Name -eq 'core-exports.log'){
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
# Validate every byte of a complete runtime ZIP without extracting or running games.
Add-Type -AssemblyName System.IO.Compression.FileSystem
foreach($resultFile in Get-ChildItem $out -Filter 'package-result.json' -Recurse -File){
    $package=Get-Content $resultFile.FullName -Raw | ConvertFrom-Json
    $archive=Join-Path $resultFile.DirectoryName $package.archive
    if((Get-FileHash $archive -Algorithm SHA256).Hash -ne $package.sha256){throw 'Complete ZIP digest mismatch'}
    $zip=[IO.Compression.ZipFile]::OpenRead($archive)
    try {
        $manifestEntry=$zip.GetEntry('runtime-manifest.json')
        if(!$manifestEntry){throw 'ZIP manifest absent'}
        $reader=New-Object IO.StreamReader ($manifestEntry.Open())
        try{$manifest=$reader.ReadToEnd() | ConvertFrom-Json}finally{$reader.Dispose()}
        if($manifest.sourceCommit -ne $run.headSha -or $manifest.gameIncluded -ne $false -or !$manifest.fullComposeOutput){throw 'ZIP source/game boundary mismatch'}
        $listed=@{};foreach($f in $manifest.files){if($listed.ContainsKey($f.path)){throw 'Duplicate ZIP manifest path'};$listed[$f.path]=$f}
        $verified=0
        foreach($entry in $zip.Entries){
            if($entry.FullName -eq 'runtime-manifest.json'){continue}
            if($entry.FullName -match '(^|/)\.\.(/|$)|:|\\' -or $entry.Name -ieq 'gta_sa.exe' -or $entry.FullName -match '^(audio|models|anim|text)/'){throw 'Prohibited ZIP path/game content'}
            $f=$listed[$entry.FullName]
            if(!$f -or $entry.Length -ne $f.bytes){throw 'ZIP file/size not in manifest'}
            $stream=$entry.Open();$sha=[Security.Cryptography.SHA256]::Create()
            try{$hash=[BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','').ToLowerInvariant()}finally{$sha.Dispose();$stream.Dispose()}
            if($hash -ne $f.sha256){throw 'ZIP payload hash mismatch'}
            $verified++
        }
        if($verified -ne $listed.Count){throw 'ZIP missing manifested files'}
        $prior=@('multi theft auto.exe','mta/core.dll','mta/cgui.dll','mta/game_sa.dll','mta/multiplayer_sa.dll','mods/deathmatch/client.dll')
        $gap=@($manifest.files | Where-Object {$_.path.ToLowerInvariant() -notin $prior})
        $report=@{classification='PASS (actual complete ZIP payload integrity)';sourceCommit=$manifest.sourceCommit;archive=$package.archive;sha256=$package.sha256;archiveBytes=$package.bytes;verifiedFiles=$verified;filesAbsentFromOldSixBinaryUpload=$gap.Count;fullComposeOutput=$manifest.fullComposeOutput;gameIncluded=$manifest.gameIncluded;gameplay='BLOCKED';architectures=@($manifest.files | Group-Object architecture | ForEach-Object {@{architecture=$_.Name;count=$_.Count}})}
        $record.logs+=@{scope='complete-runtime';file='archive-integrity.json';text=($report | ConvertTo-Json -Depth 6 -Compress)}
    }finally{$zip.Dispose()}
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
