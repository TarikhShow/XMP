# Selected non-secret results mirrored into GitHub check annotations because some
# auditing environments cannot reach the Azure artifact/log redirect host.
param([Parameter(Mandatory=$true)][string]$Directory)
$ErrorActionPreference = 'Stop'
function Notice([string]$Title,[string]$Text) {
    $safe=$Text.Replace('%','%25').Replace("`r",'%0D').Replace("`n",'%0A')
    Write-Host "::notice title=$Title::$safe"
}
if(Test-Path $Directory){
    foreach($f in Get-ChildItem $Directory -Recurse -File | Where-Object {$_.Name -in @('native-update-test.json','discovery-live.json','native-desktop.json','validation.json','toolchain.log','runtime-binaries.json','real-gui-result.json','CEGUI.log','real-gui-dependency.json') -or $_.Name -like '*-run.log'}){
        $text=Get-Content $f.FullName -Raw
        # Full inventories/logs remain artifacts; annotations are bounded copies.
        if($text.Length -gt 48000){$text=$text.Substring(0,48000)+"`n[annotation truncated; complete file in artifact]"}
        Notice $f.Name $text
    }
    foreach($f in Get-ChildItem $Directory -Recurse -File | Where-Object {$_.Name -like '*compile.log' -or $_.Name -eq 'engine-build.log' -or $_.Name -eq 'failure.log'}){
        $lines=@(Get-Content $f.FullName | Select-String '\berror (?:C|LNK|MSB)[0-9]+\b|fatal error|^Compiler Version|^Compiler Passes|^WindowsSDKVersion=|^VCToolsVersion=|^FAIL|^Exception|^Error:' | Select-Object -First 25 | ForEach-Object {$_.Line})
        if($lines.Count){Notice $f.Name ($lines -join "`n")}
    }
}
