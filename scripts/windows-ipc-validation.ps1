# Independent real Windows APIs; simulated engine handler, never GTA evidence.
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$out = Join-Path (Get-Location) 'dist/windows-ipc'
New-Item -ItemType Directory -Force $out | Out-Null
$summary = [ordered]@{ control='BLOCKED'; windowsIPC='BLOCKED'; gta='BLOCKED'; image=$env:ImageVersion; os=[Environment]::OSVersion.VersionString; scope='Real Windows pipe APIs; simulated engine handler'; binaries=@() }
try {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    $vs = & $vswhere -latest -prerelease -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (!$vs) { throw 'MSVC installation missing' }
    $vcvars = Join-Path $vs 'VC/Auxiliary/Build/vcvarsall.bat'
    foreach ($entry in @(@('control','engine\native\control-client.cpp'),@('pipe','engine\test\native-pipe-windows.cpp'),@('runtime','engine\test\native-runtime-fixture.cpp'))) {
        $name=$entry[0]; $src=$entry[1]
        $summary[$(if($name -eq 'control'){'control'}elseif($name -eq 'runtime'){'runtimeFixture'}else{'windowsIPC'})]='FAIL'
        $batch=Join-Path $out "$name.cmd"
        @('@echo off',"call `"$vcvars`" x86 -vcvars_ver=14.5",'if errorlevel 1 exit /b 1','echo WindowsSDKVersion=%WindowsSDKVersion%', 'echo VCToolsVersion=%VCToolsVersion%',"cl /nologo /Bv /EHsc /std:c++20 /UNDEBUG /Iengine\test\runtime-fixtures $src /Fe:`"$out/$name.exe`" /Fo:`"$out/$name.obj`" /link advapi32.lib bcrypt.lib",'exit /b %errorlevel%') | Set-Content $batch -Encoding ascii
        & cmd.exe /d /c $batch 2>&1 | Tee-Object "$out/$name-compile.log"
        if($LASTEXITCODE -ne 0){throw "$name compilation failed: $LASTEXITCODE"}
        & cmd.exe /d /c "call `"$vcvars`" x86 -vcvars_ver=14.5 && dumpbin /headers `"$out/$name.exe`" && dumpbin /dependents `"$out/$name.exe`"" 2>&1 | Tee-Object "$out/$name-pe.log"
        if($LASTEXITCODE -ne 0){throw 'dumpbin failed'}
        $b=[IO.File]::ReadAllBytes("$out/$name.exe");$pe=[BitConverter]::ToUInt32($b,60)
        if([BitConverter]::ToUInt16($b,$pe+4) -ne 0x14c -or [BitConverter]::ToUInt16($b,$pe+24) -ne 0x10b){throw 'Not x86 PE32'}
        $summary.binaries += @{name=$name; sha256=(Get-FileHash "$out/$name.exe").Hash; architecture='x86 PE32'}
        if($name -eq 'runtime'){
            & "$out/runtime.exe" 2>&1 | Tee-Object "$out/runtime-run.log"
            if($LASTEXITCODE -ne 0){throw 'Production Runtime.cpp fixture failed'}
            $summary.runtimeFixture='PASS SIMULATED MTA facade; production Runtime.cpp, not GTA'
        }elseif($name -eq 'pipe'){
            & "$out/pipe.exe" 2>&1 | Tee-Object "$out/pipe-run.log"
            if($LASTEXITCODE -ne 0){throw "Windows IPC failed: $LASTEXITCODE"}
            $summary.windowsIPC='PASS'
        }else{$summary.control='PASS'}
    }
    $batch=Join-Path $out 'menu.cmd'
    @('@echo off',"call `"$vcvars`" x86 -vcvars_ver=14.5",'if errorlevel 1 exit /b 1',"cl /nologo /EHsc /std:c++20 /UNDEBUG /Iengine\test\fixtures engine\test\native-menu-fixture.cpp /Fe:`"$out/menu.exe`" /Fo:`"$out/menu.obj`"",'exit /b %errorlevel%') | Set-Content $batch -Encoding ascii
    & cmd.exe /d /c $batch 2>&1 | Tee-Object "$out/menu-compile.log"
    if($LASTEXITCODE){throw 'Production menu fixture Windows compilation failed'}
    & "$out/menu.exe";if($LASTEXITCODE){throw 'Production menu fixture failed'}
    $summary.acceptanceFailurePath='FAIL'
    & "$env:WINDIR/System32/WindowsPowerShell/v1.0/powershell.exe" -NoProfile -ExecutionPolicy Bypass -File ./scripts/test-acceptance-evidence.ps1 -Output $out 2>&1 | Tee-Object "$out/acceptance-run.log"
    if($LASTEXITCODE -ne 0){throw "Windows PowerShell 5.1 acceptance tests failed"}
    $summary.acceptanceFailurePath='PASS Windows PowerShell; synthetic classification fixtures separately labeled'
    # Fail fast on real Win32 desktop compile/controls; independent of the full engine build.
    $summary.desktop='FAIL'
    $batch=Join-Path $out 'desktop.cmd'
    @('@echo off',"call `"$vcvars`" x86 -vcvars_ver=14.5",'if errorlevel 1 exit /b 1',"cl /nologo /EHsc /std:c++20 engine\host\main.cpp /Fe:`"$out/XMP.exe`" /Fo:`"$out/desktop.obj`" /link /subsystem:windows advapi32.lib bcrypt.lib user32.lib gdi32.lib",'exit /b %errorlevel%') | Set-Content $batch -Encoding ascii
    & cmd.exe /d /c $batch 2>&1 | Tee-Object "$out/desktop-compile.log"
    if($LASTEXITCODE -ne 0){$errors=(Get-Content "$out/desktop-compile.log"|Select-String 'error ' |Select-Object -First 12) -join ' ';Write-Output ('::error::'+$errors);throw 'Native desktop compilation failed'}
    & ./scripts/test-native-desktop.ps1 -Executable "$out/XMP.exe" -Output $out -LiveDiscovery
    $summary.desktop='PASS (actual native pages/controls, no game)'
    & ./scripts/test-native-updates.ps1 -Output $out
    $live=Start-Process -FilePath "$out/XMP.exe" -ArgumentList '--discovery-test' -PassThru -Wait
    if(Test-Path "$out/discovery-live.json"){$text=Get-Content "$out/discovery-live.json" -Raw;Write-Output ('::notice title=actual-discovery::'+$text.Replace("`n",'%0A'))}
    if($live.ExitCode -notin @(0,20)){throw 'Discovery probe crashed'}

} catch { $summary.failure=$_.Exception.Message; throw }
finally { $summary | ConvertTo-Json -Depth 6 | Set-Content "$out/validation.json" }
