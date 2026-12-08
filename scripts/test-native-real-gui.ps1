# Production Menu.cpp and real pinned cgui.dll/SDK. Engine services ONLY are stubs.
param([Parameter(Mandatory=$true)][string]$Runtime,[string]$Upstream='upstream',[string]$Output='dist/real-gui')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$runtimePath=[IO.Path]::GetFullPath((Join-Path $root $Runtime))
$source=[IO.Path]::GetFullPath((Join-Path $root $Upstream))
$out=[IO.Path]::GetFullPath((Join-Path $root $Output))
New-Item -ItemType Directory -Force $out | Out-Null
& "$PSScriptRoot/windows-preflight.ps1" -UpstreamRoot $source | Out-File (Join-Path $out 'real-gui-toolchain.log')
$exe=Join-Path $runtimePath 'XMP-real-gui-test.exe'
$batch=Join-Path $out 'compile.cmd'
@('@echo off',"call `"$env:XMP_VCVARS`" x86 -vcvars_ver=14.5",'if errorlevel 1 exit /b 1',
 "cl /nologo /EHsc /MD /std:c++20 /UNDEBUG /Iengine\test\real-gui /I`"$source/Client/sdk`" /I`"$source/Shared/sdk`" engine\test\native-real-gui.cpp /Fe:`"$exe`" /Fo:`"$out/real-gui.obj`" /link d3d9.lib user32.lib",'exit /b %errorlevel%') | Set-Content $batch -Encoding ascii
& cmd.exe /d /c $batch 2>&1 | Tee-Object (Join-Path $out 'real-gui-compile.log')
if($LASTEXITCODE -ne 0){throw 'Real GUI harness compilation failed against pinned SDK'}
# Use the composed runtime as application directory; never point at a GTA install.
$env:PATH=(Join-Path $runtimePath 'mta')+';'+$env:PATH
Push-Location $runtimePath
try{& $exe 2>&1 | Tee-Object (Join-Path $out 'real-gui-run.log');$code=$LASTEXITCODE}finally{Pop-Location;Remove-Item $exe -Force}
$result=[ordered]@{classification='FAIL';exitCode=$code;scope='Production Menu.cpp, actual pinned cgui.dll/CEGUI/D3D9 and SDK. STUB CCore/browser/settings/network/player services. NOT GTA; no pixels/physical input/server acceptance.';guiSha256=(Get-FileHash (Join-Path $runtimePath 'mta/cgui.dll')).Hash;gameplay='BLOCKED'}
if($code -eq 0){$result.classification='PASS'}elseif($code -in @(2,3)){$result.classification='BLOCKED';$result.reason='Graphics device or native GUI dependency unavailable; exact HRESULT/Win32 error in real-gui-run.log'}
$result | ConvertTo-Json | Set-Content (Join-Path $out 'real-gui-result.json')
if($result.classification -eq 'FAIL'){throw "Actual CEGUI harness failed with code $code"}
