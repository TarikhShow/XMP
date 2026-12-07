param([string]$Runtime='dist/native-runtime/runtime',[string]$Output='dist/native-runtime')
$ErrorActionPreference='Stop'
$runtimePath=(Resolve-Path $Runtime).Path
$m=Get-Content (Join-Path $runtimePath 'runtime-manifest.json') -Raw | ConvertFrom-Json
$build=$m.sourceCommit.Substring(0,12)
$makensis="${env:ProgramFiles(x86)}\NSIS\makensis.exe"
if(!(Test-Path $makensis)){throw 'NSIS compiler is required'}
$outPath=[IO.Path]::GetFullPath((Join-Path $Output "XMP-Native-$build-Setup-GAMEPLAY-UNVERIFIED.exe"))
& $makensis /V3 "/DRUNTIME=$runtimePath" "/DBUILD=$build" "/DOUTFILE=$outPath" installer/native-candidate.nsi
if($LASTEXITCODE -ne 0){throw 'NSIS compilation failed'}
$hash=(Get-FileHash $outPath -Algorithm SHA256).Hash.ToLowerInvariant()
[ordered]@{installerSourceCommit=(& git rev-parse HEAD);sourceCommit=$m.sourceCommit;file=[IO.Path]::GetFileName($outPath);sha256=$hash;bytes=(Get-Item $outPath).Length;gameplay='BLOCKED';signed=$false} | ConvertTo-Json | Set-Content (Join-Path $Output 'installer-result.json')
