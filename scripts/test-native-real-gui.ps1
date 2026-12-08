# Production Menu.cpp and real pinned cgui.dll/SDK. Engine services ONLY are stubs.
param([Parameter(Mandatory=$true)][string]$Runtime,[string]$Upstream='upstream',[string]$Output='dist/real-gui')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$runtimeInput=[IO.Path]::GetFullPath((Join-Path $root $Runtime))
$source=[IO.Path]::GetFullPath((Join-Path $root $Upstream))
$out=[IO.Path]::GetFullPath((Join-Path $root $Output))
New-Item -ItemType Directory -Force $out | Out-Null
# Never mutate the composed candidate or package test output/logs into it.
$runtimePath=Join-Path $root ('dist/gui-work/'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force $runtimePath | Out-Null
Copy-Item (Join-Path $runtimeInput '*') $runtimePath -Recurse -Force
& "$PSScriptRoot/windows-preflight.ps1" -UpstreamRoot $source | Out-File (Join-Path $out 'real-gui-toolchain.log')
# Test-only official Microsoft legacy D3DX dependency; not installed or packaged.
$deps=Join-Path $out 'dependencies'
New-Item -ItemType Directory -Force $deps | Out-Null
$package=Join-Path $deps 'Microsoft.DXSDK.D3DX.9.29.952.8.zip'
Invoke-WebRequest 'https://api.nuget.org/v3-flatcontainer/microsoft.dxsdk.d3dx/9.29.952.8/microsoft.dxsdk.d3dx.9.29.952.8.nupkg' -TimeoutSec 90 -OutFile $package
Expand-Archive $package (Join-Path $deps 'package') -Force
$dx=@(Get-ChildItem (Join-Path $deps 'package') -Recurse -Filter 'd3dx9_43.dll' | Where-Object {$_.FullName -match '[\\/]x86[\\/]'})
if($dx.Count -ne 1){throw 'Official Microsoft D3DX x86 dependency not found uniquely'}
$signature=Get-AuthenticodeSignature $dx[0].FullName
if($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch 'O=Microsoft Corporation'){throw 'D3DX dependency lacks valid Microsoft signature'}
@{origin='Official Microsoft.DXSDK.D3DX 9.29.952.8 NuGet; test-only process PATH, not runtime payload';packageSha256=(Get-FileHash $package).Hash;dllSha256=(Get-FileHash $dx[0].FullName).Hash;signer=$signature.SignerCertificate.Subject} | ConvertTo-Json | Set-Content (Join-Path $out 'real-gui-dependency.json')
$env:PATH=$dx[0].DirectoryName+';'+$env:PATH
$exe=Join-Path $runtimePath 'XMP-real-gui-test.exe'
$batch=Join-Path $out 'compile.cmd'
@('@echo off',"call `"$env:XMP_VCVARS`" x86 -vcvars_ver=14.5",'if errorlevel 1 exit /b 1',
 "dumpbin /dependents `"$runtimePath/mta/cgui.dll`"",
 "cl /nologo /EHsc /MT /Zi /std:c++latest /UNDEBUG /Iengine\test\real-gui /I`"$source/Client/sdk`" /I`"$source/Shared/sdk`" engine\test\native-real-gui.cpp /Fe:`"$exe`" /Fo:`"$out/real-gui.obj`" /link /DEBUG /PDB:`"$out/real-gui.pdb`" d3d9.lib user32.lib advapi32.lib dbghelp.lib",'exit /b %errorlevel%') | Set-Content $batch -Encoding ascii
& cmd.exe /d /c $batch 2>&1 | Tee-Object (Join-Path $out 'real-gui-compile.log')
if($LASTEXITCODE -ne 0){throw 'Real GUI harness compilation failed against pinned SDK'}
# Use the composed runtime as application directory; never point at a GTA install.
$env:PATH=(Join-Path $runtimePath 'mta')+';'+$env:PATH
# The real core creates writable log directories before initializing cgui.
New-Item -ItemType Directory -Force (Join-Path $runtimePath 'MTA/logs') | Out-Null
$stdout=Join-Path $out 'real-gui-run.log';$stderr=Join-Path $out 'real-gui-stderr.log'
$test=Start-Process -FilePath $exe -WorkingDirectory $runtimePath -RedirectStandardOutput $stdout -RedirectStandardError $stderr -PassThru
try{
 if(!$test.WaitForExit(60000)){$test.Kill();$test.WaitForExit();$code=124;Add-Content $stdout 'FAIL: standalone GUI test timed out after 60s (only test process stopped, never GTA)'}else{$code=$test.ExitCode}
}finally{
 Remove-Item $exe -Force
 if(Test-Path (Join-Path $runtimePath 'MTA/logs/CEGUI.log')){Copy-Item (Join-Path $runtimePath 'MTA/logs/CEGUI.log') (Join-Path $out 'CEGUI.log')}
}
if(Test-Path $stderr){Get-Content $stderr|Add-Content $stdout}
Get-Content $stdout
$screenshot=Join-Path $runtimePath 'real-gui-STANDALONE-NOT-GTA.bmp'
if(Test-Path $screenshot){Move-Item $screenshot (Join-Path $out 'real-gui-STANDALONE-NOT-GTA.bmp') -Force}
$result=[ordered]@{standalonePixels=$(if(Test-Path (Join-Path $out 'real-gui-STANDALONE-NOT-GTA.bmp')){'PASS standalone only, NOT GTA/readability'}else{'BLOCKED'});classification='FAIL';exitCode=$code;scope='Production Menu.cpp, actual pinned cgui.dll/CEGUI/D3D9 and SDK. STUB CCore/browser/settings/network/player services. NOT GTA; no pixels/physical input/server acceptance.';guiSha256=(Get-FileHash (Join-Path $runtimePath 'mta/cgui.dll')).Hash;gameplay='BLOCKED'}
if($code -eq 0){$result.classification='PASS'}elseif($code -in @(2,3)){$result.classification='BLOCKED';$result.reason='Graphics device or native GUI dependency unavailable; exact HRESULT/Win32 error in real-gui-run.log'}
$result | ConvertTo-Json | Set-Content (Join-Path $out 'real-gui-result.json')
Remove-Item -LiteralPath $runtimePath -Recurse -Force
if($result.classification -eq 'FAIL'){throw "Actual CEGUI harness failed with code $code"}

$global:LASTEXITCODE=0 # A recorded environmental BLOCKED is not an assertion PASS or script failure.
