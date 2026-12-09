# Real public XMP release metadata and bytes, isolated CI-owned download directory.
param([string]$Output)
$ErrorActionPreference='Stop'
$tokens=$null;$errors=$null;$null=[Management.Automation.Language.Parser]::ParseFile((Join-Path $PSScriptRoot 'Update-XmpClient.ps1'),[ref]$tokens,[ref]$errors);if($errors.Count){throw ($errors|Out-String)}
$folder=Join-Path $env:TEMP ('xmp-update-'+[Guid]::NewGuid().ToString('N'));New-Item -ItemType Directory -Force $folder|Out-Null
$report=Join-Path $folder 'download.ini'
$ps=Join-Path $env:WINDIR 'System32/WindowsPowerShell/v1.0/powershell.exe'
& $ps -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot/Update-XmpClient.ps1" -Action Download -CurrentVersion 0.14.0.1 -Output $report -DownloadRoot $folder
$exit=$LASTEXITCODE
$text=if(Test-Path $report){Get-Content $report -Raw}else{''}
if($exit -ne 0 -or $text -notmatch '(?m)^state=Ready\r?$'){throw ('Actual XMP update download/verification failed: '+$text)}
$file=Get-ChildItem $folder -Filter '*Setup*.exe'|Select-Object -First 1
if(!$file){throw 'No verified native update file'}
$result=[ordered]@{status='PASS';scope='Actual GitHub XMP release metadata, HTTPS Setup download, published SHA256 and size verification; no installer execution, no game';file=$file.Name;sha256=(Get-FileHash $file.FullName).Hash;bytes=$file.Length;gameplay='BLOCKED'}
$result|ConvertTo-Json|Set-Content (Join-Path $Output 'native-update-test.json')
Write-Output ('::notice title=native-update::'+($result|ConvertTo-Json -Compress))
# Runner-owned test download only; production never removes user downloads automatically.
