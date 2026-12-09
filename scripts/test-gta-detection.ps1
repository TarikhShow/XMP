param([string]$Output)
$ErrorActionPreference='Stop'
foreach($name in @('Find-XmpGta.ps1','Verify-XmpInstallation.ps1','Deploy-XmpCandidate.ps1','Invoke-XmpGameDiagnostic.ps1')){
 $t=$null;$e=$null;$null=[Management.Automation.Language.Parser]::ParseFile((Join-Path $PSScriptRoot $name),[ref]$t,[ref]$e);if($e.Count){throw ($e|Out-String)}
}
. "$PSScriptRoot/Find-XmpGta.ps1"
$root=Join-Path $env:TEMP ('xmp-gta-fixture-'+[Guid]::NewGuid().ToString('N'))
# EMPTY synthetic filenames only. These are NOT GTA binaries or gameplay evidence.
try{
 foreach($name in @('copy A','copy B')){$dir=Join-Path $root $name;New-Item -ItemType Directory -Force (Join-Path $dir models)|Out-Null;Set-Content (Join-Path $dir 'gta_sa.exe') 'FIXTURE NOT PE';Set-Content (Join-Path $dir 'models/gta3.img') 'FIXTURE'}
 $a=Join-Path $root 'copy A';$b=Join-Path $root 'copy B'
 $found=@(Get-XmpGtaCandidates -Entries @($a,$a.ToUpperInvariant(),(Join-Path $b 'gta_sa.exe'),(Join-Path $root absent)))
 if($found.Count -ne 2){throw 'Candidates not deduplicated/filtered'}
 $explicit=Select-XmpGta -ExplicitRoot $b -NonInteractive
 if($explicit.path -ne $b -or $explicit.method -ne 'explicit'){throw 'Explicit installation changed'}
 # No registry mutation: shadow discovery only inside this process.
 function Get-XmpGtaCandidates { @($a,$b) }
 $check=Select-XmpGta -NonInteractive
 if($check.path -or $check.candidateCount -ne 2 -or $check.method -ne 'selection-required'){throw 'Multiple copies silently selected'}
 [ordered]@{status='PASS';scope='Windows PowerShell parser and SYNTHETIC directory/selection fixtures; no real GTA';deduplication='PASS';multipleRequireSelection='PASS';explicitPath='PASS';gameplay='BLOCKED'}|ConvertTo-Json|Set-Content $Output
}finally{if(Test-Path $root){Remove-Item -LiteralPath $root -Recurse -Force}}
