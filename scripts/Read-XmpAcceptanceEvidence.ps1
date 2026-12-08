# Numeric evidence from the authenticated native owner. No external services, identity strings or chat text.
function Read-XmpAcceptanceEvidence([object[]]$Events) {
 $checks=[ordered]@{}
 $checks.processIdentity=if(@($Events|Where-Object {$_.event -eq 'engine' -and $_.b -eq 1 -and $_.c -eq 1}).Count){'PASS'}else{'BLOCKED'}
 $checks.authenticatedIPC=if($checks.processIdentity -eq 'PASS' -and @($Events|Where-Object {$_.event -eq 'ipc' -and $_.b -eq 0}).Count){'PASS'}else{'BLOCKED'}
 # Bits are exact runtime-owned paths: core, client, cgui, game_sa, multiplayer_sa.
 $checks.loadedXmpModules=if(@($Events|Where-Object {$_.event -eq 'modules' -and $_.c -eq 1 -and ($_.b -band 31) -eq 31}).Count){'PASS'}else{'BLOCKED'}
 $moduleNames=@('core.dll','client.dll','cgui.dll','game_sa.dll','multiplayer_sa.dll');$modules=[ordered]@{}
 for($i=0;$i -lt $moduleNames.Count;$i++){$bit=1 -shl $i;$modules[$moduleNames[$i]]=if(@($Events|Where-Object {$_.event -eq 'modules' -and $_.c -eq 1 -and ($_.b -band $bit) -ne 0}).Count){'OBSERVED-LOADED'}else{'NOT-OBSERVED'}}
 $checks.menuInitialization=if(@($Events|Where-Object {$_.event -eq 'menuInitialized' -and $_.a -gt 0}).Count){'PASS'}else{'BLOCKED'}
 $checks.chatInputRequests=if(@($Events|Where-Object {$_.event -eq 'actions' -and $_.a -gt 0}).Count){'PASS'}else{'BLOCKED'}
 $checks.chatCommandSubmission=if(@($Events|Where-Object {$_.event -eq 'chat' -and $_.a -gt 0}).Count){'PASS'}else{'BLOCKED'}
 $checks.serverChatEcho=if(@($Events|Where-Object {$_.event -eq 'chat' -and $_.b -gt 0}).Count){'PASS'}else{'BLOCKED'}
 $checks.rosterSnapshot=if(@($Events|Where-Object {$_.event -eq 'roster' -and $_.a -eq 1 -and $_.b -gt 0 -and $_.c -gt 0}).Count){'PASS'}else{'BLOCKED'}
 $checks.resourceDownloadProgress=if(@($Events|Where-Object {$_.event -eq 'download' -and $_.a -gt 0 -and $_.b -gt 0 -and $_.a -le $_.b}).Count){'PASS'}else{'BLOCKED'}
 # Absence of bytes may mean a cached/no-file server, not a failed download.
 $life=@($Events|Where-Object {$_.event -eq 'lifecycle'})
 $failures=@($life|Where-Object {$_.b -in @(5,13,14,15,16)})
 $maxDownloaded=0L;$maxTotal=0L;$rosterMax=0L
 foreach($e in $Events){if($e.event -eq 'download'){$maxDownloaded=[Math]::Max($maxDownloaded,[long]$e.a);$maxTotal=[Math]::Max($maxTotal,[long]$e.b)};if($e.event -eq 'roster' -and $e.a -eq 1){$rosterMax=[Math]::Max($rosterMax,[long]$e.b)}}
 [ordered]@{checks=$checks;modules=$modules;maxDownloadedBytes=$maxDownloaded;maxDownloadTotalBytes=$maxTotal;maxObservedRoster=$rosterMax;failureObservations=$failures;chatDelivery='BLOCKED';renderedPixels='BLOCKED';physicalInput='BLOCKED';serverScoreboard='BLOCKED';scope='Only native numeric observations; chat input request is not send/receive; player count is not server scoreboard validation.'}
}
