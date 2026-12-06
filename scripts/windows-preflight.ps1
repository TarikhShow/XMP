param([string]$UpstreamRoot = "upstream")
$ErrorActionPreference = 'Stop'
# Deliberately report only tool locations/versions, never environment dumps.
if (-not [Environment]::Is64BitOperatingSystem) { throw 'Windows x64 required' }
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) { throw 'VS Installer / vswhere missing' }
$vs = & $vswhere -latest -prerelease -products '*' -requires Microsoft.Component.MSBuild Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Visual Studio with MSBuild and x86/x64 C++ tools missing' }
$msbuild = Join-Path $vs 'MSBuild\Current\Bin\MSBuild.exe'
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvarsall.bat'
$toolsets = @(Get-ChildItem (Join-Path $vs 'VC\Tools\MSVC') -Directory | Where-Object Name -Like '14.5*')
if (-not $toolsets.Count) { throw 'Pinned upstream requires VS2026 v145 tools (14.5x)' }
$sdk = @(Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\Include" -Directory | Where-Object { Test-Path (Join-Path $_.FullName 'um\Windows.h') })
if (-not $sdk.Count) { throw 'Windows SDK headers missing' }
foreach ($p in @($msbuild,$vcvars,(Join-Path $UpstreamRoot 'utils/premake5.exe'))) { if (-not (Test-Path $p)) { throw "Missing tool: $p" } }
Write-Host "Visual Studio: $vs"
& $msbuild -version -nologo
if ($LASTEXITCODE -ne 0) { throw 'MSBuild version probe failed' }
Write-Host "MSVC: $($toolsets.Name -join ', '); SDK: $($sdk.Name -join ', ')"
Write-Host "::notice::MSVC=$($toolsets.Name -join ',') WindowsSDK=$($sdk.Name -join ',')"
Write-Host 'Architecture: Electron/Installer x64; pinned GTA client x86 (core excludes non-x86)'
$env:XMP_MSBUILD = $msbuild
$env:XMP_VCVARS = $vcvars
if ($env:GITHUB_ENV) {
    "XMP_MSBUILD=$msbuild" | Out-File $env:GITHUB_ENV -Append -Encoding utf8
    "XMP_VCVARS=$vcvars" | Out-File $env:GITHUB_ENV -Append -Encoding utf8
}
