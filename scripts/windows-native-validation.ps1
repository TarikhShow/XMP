# Actual Windows/MSVC validation. No publication, installer, or GTA success claims.
[CmdletBinding()]
param(
    [ValidateSet('baseline','patched')][string]$Mode = 'patched',
    [string]$Upstream = 'upstream',
    [string]$Output = 'dist/native-validation',
    [switch]$Prepare
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$root = Split-Path $PSScriptRoot -Parent
$source = [IO.Path]::GetFullPath((Join-Path $root $Upstream))
$out = [IO.Path]::GetFullPath((Join-Path $root $Output))
New-Item -ItemType Directory -Force $out | Out-Null
$summary = [ordered]@{ schema=1; mode=$Mode; sourceCommit=$null; upstreamCommit=$null; build='BLOCKED'; nativeTests='BLOCKED'; windowsIPC='BLOCKED'; gameplay='BLOCKED'; publicServer='BLOCKED'; controlBuild='BLOCKED'; actualEngineIPC='BLOCKED'; windowsIPCScope='Real Windows pipe APIs with SIMULATED engine handler; not GTA IPC'; runnerImage=$env:ImageVersion; binaries=@(); failure=$null }
function Run([string]$Label, [string]$Tool, [string[]]$Arguments) {
    & $Tool @Arguments 2>&1 | Tee-Object -FilePath (Join-Path $out "$Label.log")
    if ($LASTEXITCODE -ne 0) { throw "$Label exited $LASTEXITCODE; see $Label.log" }
}
function Msvc([string]$Label, [string]$Command) {
    $batch = Join-Path $out "$Label.cmd"
    @('@echo off', "call `"$env:XMP_VCVARS`" x86 -vcvars_ver=14.5", 'if errorlevel 1 exit /b 1', $Command, 'exit /b %errorlevel%') | Set-Content $batch -Encoding ascii
    Run $Label 'cmd.exe' @('/d','/c', $batch)
}
function CheckBinary([string]$Path, [string]$Label) {
    $b = [IO.File]::ReadAllBytes($Path)
    if ($b.Length -lt 128 -or $b[0] -ne 77 -or $b[1] -ne 90) { throw "Missing DOS header: $Label" }
    $offset = [BitConverter]::ToUInt32($b,60)
    if ($offset -gt $b.Length-26 -or [BitConverter]::ToUInt32($b,$offset) -ne 0x4550 -or [BitConverter]::ToUInt16($b,$offset+4) -ne 0x14c -or [BitConverter]::ToUInt16($b,$offset+24) -ne 0x10b) { throw "Not x86 PE32: $Label" }
    Msvc "$Label-headers" "dumpbin /headers `"$Path`""
    Msvc "$Label-imports" "dumpbin /dependents `"$Path`""
    $summary.binaries += [ordered]@{ file=$Label; bytes=$b.Length; machine='0x014c'; sha256=(Get-FileHash $Path -Algorithm SHA256).Hash.ToLowerInvariant() }
}
try {
    if ([Environment]::OSVersion.Platform -ne [PlatformID]::Win32NT) { throw 'BLOCKED: actual Windows/MSVC is required; no cross-compiler or fake engine headers accepted' }
    Push-Location $root
    try {
        $summary.sourceCommit = (& git rev-parse HEAD).Trim()
        if ($LASTEXITCODE -ne 0) { throw 'Cannot identify XMP source' }
        $summary.upstreamCommit = (& git -C $source rev-parse HEAD).Trim()
        if ($LASTEXITCODE -ne 0 -or $summary.upstreamCommit -ne '1872235d9331ad74ba7f57de49e8346a55580be6') { throw 'Wrong upstream pin' }
        & "$PSScriptRoot/windows-preflight.ps1" -UpstreamRoot $source 2>&1 | Tee-Object (Join-Path $out 'toolchain.log')
        $inputs = @(Get-ChildItem (Join-Path $root 'engine/host') -File; Get-ChildItem (Join-Path $root 'engine/native') -File; Get-ChildItem (Join-Path $root 'scripts') -File | Where-Object { $_.Name -like 'apply-*' -or $_.Name -like 'windows-*' })
        @($inputs | ForEach-Object { [ordered]@{file=[IO.Path]::GetRelativePath($root,$_.FullName);sha256=(Get-FileHash $_.FullName).Hash.ToLowerInvariant()} }) | ConvertTo-Json -Depth 4 | Set-Content (Join-Path $out 'source-inputs.json') -Encoding utf8
        if ($Prepare) {
            & git -C $source diff HEAD --quiet
            if ($LASTEXITCODE -ne 0) { throw 'Prepare requires fresh pristine upstream; refusing to reset or overwrite existing source edits' }
            if (Test-Path (Join-Path $source 'Client/core/XmpNative')) { throw 'Prepare refuses an existing native adapter directory; use a separate fresh checkout' }
            if ($Mode -eq 'patched') {
                Run 'patch-contracts' 'python' @('scripts/test-native-runtime.py',$source)
                foreach ($script in @('apply-branding.py','desktop-engine.py','apply-native-client.py','apply-bridge.py','apply-native-runtime.py')) {
                    Run $script 'python' @("scripts/$script",$source)
                }
            }
        }
        if ($Mode -eq 'baseline') {
            & git -C $source diff HEAD --quiet
            if ($LASTEXITCODE -ne 0 -or (Test-Path (Join-Path $source 'Client/core/XmpNative'))) { throw 'Baseline must contain unmodified source and no XMP adapters' }
        } else {
            foreach ($p in Get-ChildItem "$root/engine/native" -File | Where-Object { $_.Name -ne 'control-client.cpp' }) {
                $copied = Join-Path $source "Client/core/XmpNative/$($p.Name)"
                if (!(Test-Path $copied) -or (Get-FileHash $p.FullName).Hash -ne (Get-FileHash $copied).Hash) { throw "Native source copy mismatch: $($p.Name)" }
            }
            foreach ($name in @('GameEvents.h','Protocol.h','Coordinator.h','GameSnapshot.h')) {
                $gameHeader = Join-Path $source "Client/mods/deathmatch/logic/XmpNative/$name"
                if (!(Test-Path $gameHeader) -or (Get-FileHash (Join-Path $root "engine/native/$name")).Hash -ne (Get-FileHash $gameHeader).Hash) { throw "Game/core ABI header mismatch: $name" }
            }
        }
        $env:CI = 'true'
        $env:DXSDK_DIR = Join-Path $source 'utils/DXFiles/'
        if (!(Test-Path "$env:DXSDK_DIR/Include/d3dx9.h") -or !(Test-Path "$env:DXSDK_DIR/Lib/x86/d3dx9.lib")) { throw 'BLOCKED: provision the actual legacy DirectX SDK in upstream/utils/DXFiles' }
        Push-Location $source
        try {
            foreach ($task in @('install_cef','install_data','install_unifont','install_discord','vs2026')) { Run "premake-$task" 'utils/premake5.exe' @($task) }
            if ($Mode -eq 'patched') {
                $projects = @(Get-ChildItem Build -Filter '*.vcxproj' -Recurse)
                $project = @($projects | Where-Object { (Get-Content $_.FullName -Raw) -match 'XmpNative[\\/]Runtime.cpp' })
                if ($project.Count -ne 1) { throw 'Native Runtime.cpp must be compiled by exactly one real core project' }
                $xml = Get-Content $project[0].FullName -Raw
                if ($xml -notmatch 'XmpNative[\\/]Menu.cpp' -or $xml -match 'test[\\/]fixtures') { throw 'Menu.cpp missing or fake include path present in actual engine project' }
                Copy-Item $project[0].FullName (Join-Path $out 'native-core.vcxproj')
            }
            $summary.build = 'FAIL'
            Run 'engine-build' $env:XMP_MSBUILD @('Build/MTASA.sln','/t:Rebuild','/p:Configuration=Release','/p:Platform=Win32','/m','/nologo','/fl',"/flp:logfile=$out/engine-msbuild.log;verbosity=normal")
            Run 'compose' 'utils/premake5.exe' @('compose_files')
        } finally { Pop-Location }
        foreach ($entry in @(@('mta/core.dll','core'),@('mods/deathmatch/client.dll','client'),@('mta/cgui.dll','cgui'),@('mta/game_sa.dll','game_sa'),@('mta/multiplayer_sa.dll','multiplayer_sa'),@('Multi Theft Auto.exe','engine-bootstrap'))) {
            CheckBinary (Join-Path $source "InstallFiles/$($entry[0])") $entry[1]
        }
        $core = Join-Path $source 'InstallFiles/mta/core.dll'
        Msvc 'core-exports' "dumpbin /exports `"$core`""
        $exports = Get-Content (Join-Path $out 'core-exports.log') -Raw
        $exportEntries = @($exports -split '\r?\n' | Where-Object { $_ -match '^\s+\d+\s+[0-9A-Fa-f]+\s+[0-9A-Fa-f]+\s+XmpNativeObserve(?:\s|$)' })
        $expectedExports = if ($Mode -eq 'patched') { 1 } else { 0 }
        if ($exportEntries.Count -ne $expectedExports) { throw "Expected $expectedExports undecorated XmpNativeObserve export entries; found $($exportEntries.Count)" }
        $summary.build = 'PASS'
        if ($Mode -eq 'patched') {
            $summary.nativeTests = 'FAIL'
            foreach ($test in @('native-coordinator','native-menu-fixture','native-desktop-model','native-pipe-windows','native-runtime-fixture')) {
                $extra = if ($test -eq 'native-menu-fixture') { '/Iengine\test\fixtures' } elseif ($test -eq 'native-runtime-fixture') { '/Iengine\test\runtime-fixtures' } else { '' }
                Msvc "$test-compile" "cl /nologo /Bv /EHsc /std:c++20 /UNDEBUG $extra engine\test\$test.cpp /Fe:`"$out/$test.exe`" /Fo:`"$out/$test.obj`" /link advapi32.lib bcrypt.lib"
                if ($test -eq 'native-pipe-windows') { $summary.windowsIPC = 'FAIL' }
                Run "$test-run" (Join-Path $out "$test.exe") @()
                CheckBinary (Join-Path $out "$test.exe") $test
            }
            & "$PSScriptRoot/test-native-real-gui.ps1" -Runtime "$Upstream/InstallFiles" -Upstream $Upstream -Output "$Output/real-gui"
            $summary.realGUI = (Get-Content (Join-Path $out 'real-gui/real-gui-result.json') -Raw | ConvertFrom-Json).classification
            # GUI/engine fixtures stay SIMULATED; pipe test uses real Windows APIs with a simulated engine.
            $summary.nativeTests = 'SIMULATED'
            $summary.windowsIPC = 'PASS'
            $summary.controlBuild = 'FAIL'
            Msvc 'control-compile' "cl /nologo /Bv /EHsc /std:c++20 engine\native\control-client.cpp /Fe:`"$out/xmp-control.exe`" /Fo:`"$out/xmp-control.obj`" /link advapi32.lib"
            CheckBinary (Join-Path $out 'xmp-control.exe') 'xmp-control'
            $summary.controlBuild = 'PASS'
            Msvc 'native-owner-compile' "cl /nologo /Bv /EHsc /std:c++20 engine\host\main.cpp /Fe:`"$out/XMP.exe`" /Fo:`"$out/native-owner.obj`" /link /subsystem:windows advapi32.lib bcrypt.lib user32.lib gdi32.lib"
            CheckBinary (Join-Path $out 'XMP.exe') 'native-owner'
            $ownerTest=Start-Process -FilePath (Join-Path $out 'XMP.exe') -ArgumentList '--self-test' -Wait -PassThru
            if($ownerTest.ExitCode -ne 0){throw "Native owner Windows helper self-test failed: $($ownerTest.ExitCode)"}
            'PASS: native owner RNG/environment helper on Windows; NOT game launch' | Set-Content (Join-Path $out 'native-owner-self-test.log')
            & ./scripts/test-native-desktop.ps1 -Executable (Join-Path $out 'XMP.exe') -Output $out

        }
        # Hash the composed runtime inventory; dependency presence/architecture is NOT a GTA load test.
        $inventory = @(Get-ChildItem (Join-Path $source 'InstallFiles') -Recurse -File | Where-Object { $_.Extension -in @('.exe','.dll') } | ForEach-Object {
            [ordered]@{ file=[IO.Path]::GetRelativePath((Join-Path $source 'InstallFiles'),$_.FullName); bytes=$_.Length; sha256=(Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant() }
        })
        $inventory | ConvertTo-Json -Depth 4 | Set-Content (Join-Path $out 'runtime-binaries.json') -Encoding utf8
    } finally { Pop-Location }
} catch {
    $summary.failure = $_.Exception.Message
    $_ | Out-String | Set-Content (Join-Path $out 'failure.log')
    throw
} finally {
    $summary | ConvertTo-Json -Depth 8 | Set-Content (Join-Path $out 'validation.json') -Encoding utf8
}
