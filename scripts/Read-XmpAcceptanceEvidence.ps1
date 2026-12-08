# Acceptance is not a counter scoreboard. All rendering/input/delivery criteria
# remain BLOCKED; numeric facts are retained separately and never promoted.
function Read-XmpAcceptanceEvidence([object[]]$Events) {
 $checks=[ordered]@{processIdentity='BLOCKED';authenticatedIPC='BLOCKED';loadedXmpModules='BLOCKED';engineReady='BLOCKED';connection='BLOCKED';resources='BLOCKED';gameplayState='BLOCKED';disconnect='BLOCKED';shutdown='BLOCKED';menuInitialization='BLOCKED';menuVisibilityEvents='BLOCKED';inputOwnershipEvents='BLOCKED';chatInputRequests='BLOCKED';chatCommandSubmission='BLOCKED';serverChatEcho='BLOCKED';rosterSnapshot='BLOCKED';resourceDownloadProgress='BLOCKED'}
 $facts=[ordered]@{menuCreations=0L;chatInputRequests=0L;chatCommands=0L;serverEchoes=0L;inGameStateObserved=$false}
 $modules=[ordered]@{};foreach($name in @('core.dll','client.dll','cgui.dll','game_sa.dll','multiplayer_sa.dll')){$modules[$name]='NOT-OBSERVED'}
 # New owner evidence identifies each launch. Never merge two game processes or
 # promote legacy/unattributed counters. Prior attempts remain in the raw timeline.
 $latestLaunch=($Events|Where-Object {$_.launch -gt 0}|Measure-Object -Property launch -Maximum).Maximum
 $engine=@($Events|Where-Object {$_.event -eq 'engine' -and $_.launch -eq $latestLaunch -and $_.launch -gt 0 -and $_.a -gt 0 -and $_.b -eq 1 -and $_.c -eq 1}|Sort-Object launch|Select-Object -Last 1)
 $session=@();$launch=0;$pidValue=0
 if($engine.Count){$launch=$engine[0].launch;$pidValue=$engine[0].a;$session=@($Events|Where-Object {$_.launch -eq $launch});$checks.processIdentity='PASS'}
 $ipc=@($session|Where-Object {$_.event -eq 'ipc' -and $_.b -eq 0 -and $_.c -ge 0 -and $_.c -le 10})
 $authenticated=$checks.processIdentity -eq 'PASS' -and $ipc.Count -gt 0
 $maxDownloaded=0L;$maxTotal=0L;$rosterMax=0L
 if($authenticated){
  $checks.authenticatedIPC='PASS';$moduleEvents=@($session|Where-Object {$_.event -eq 'modules' -and $_.a -eq $pidValue -and $_.c -eq 1})
  if(@($moduleEvents|Where-Object {($_.b -band 31) -eq 31}).Count){$checks.loadedXmpModules='PASS'}
  $i=0;foreach($name in @($modules.Keys)){$bit=1 -shl $i;if(@($moduleEvents|Where-Object {($_.b -band $bit) -ne 0}).Count){$modules[$name]='OBSERVED-LOADED'};$i++}
  $attempt=0;$acceptedAt=$null;$completedAt=$null;$disconnectedAt=$null;$readyAt=$null;$transferSeen=$false
  foreach($e in $session){
   if($e.event -eq 'lifecycle'){
    switch([int]$e.b){
     2 {$readyAt=$e.ms}
     3 {$attempt=$e.a;$acceptedAt=$null;$completedAt=$null;$disconnectedAt=$null;$transferSeen=$false}
     4 {if($attempt -gt 0 -and $e.a -gt $attempt){$acceptedAt=$e.ms}}
     6 {$completedAt=$null;$transferSeen=$false}
     7 {if($null -ne $acceptedAt -and $transferSeen){$completedAt=$e.ms}}
     8 {$facts.inGameStateObserved=$true}
     10 {$disconnectedAt=$e.ms;$attempt=0;$acceptedAt=$null;$completedAt=$null}
     {$_ -in @(5,9,11,13,14,15,16)} {$attempt=0;$acceptedAt=$null;$completedAt=$null}
    }
   }
   if($e.event -eq 'ipc' -and $e.b -eq 0){
    if($null -ne $readyAt -and $e.ms -ge $readyAt -and $e.c -eq 3){$checks.engineReady='PASS'}
    if($null -ne $acceptedAt -and $e.ms -ge $acceptedAt -and $e.c -in @(5,6,7)){$checks.connection='PASS'}
    if($null -ne $completedAt -and $e.ms -ge $completedAt -and $e.c -in @(5,7)){$checks.resources='PASS'}
    if($null -ne $disconnectedAt -and $e.ms -ge $disconnectedAt -and $e.c -eq 3){$checks.disconnect='PASS'}
   }
   if($e.event -eq 'menuInitialized'){$facts.menuCreations=[Math]::Max($facts.menuCreations,[long]$e.a)}
   if($e.event -eq 'actions'){$facts.chatInputRequests=[Math]::Max($facts.chatInputRequests,[long]$e.a)}
   if($e.event -eq 'chat'){$facts.chatCommands=[Math]::Max($facts.chatCommands,[long]$e.a);$facts.serverEchoes=[Math]::Max($facts.serverEchoes,[long]$e.b)}
   if($e.event -eq 'download' -and $e.a -ge 0 -and $e.b -gt 0 -and $e.a -le $e.b){$maxDownloaded=[Math]::Max($maxDownloaded,[long]$e.a);$maxTotal=[Math]::Max($maxTotal,[long]$e.b);if($attempt -gt 0 -and $e.a -gt 0){$transferSeen=$true}}
   if($e.event -eq 'roster' -and $e.a -eq 1 -and $e.b -ge $e.c -and $e.c -gt 0){$rosterMax=[Math]::Max($rosterMax,[long]$e.b)}
  }
  if(@($session|Where-Object {$_.event -eq 'gameExit' -and $_.a -eq 0 -and $_.b -eq 1 -and $_.c -eq 0}).Count){$checks.shutdown='PASS'}
  if(@($session|Where-Object {$_.event -eq 'gap'}).Count){foreach($key in @('connection','resources','disconnect')){$checks[$key]='BLOCKED'}}
 }
 [ordered]@{checks=$checks;facts=$facts;launch=$launch;processId=$pidValue;modules=$modules;maxDownloadedBytes=$maxDownloaded;maxDownloadTotalBytes=$maxTotal;maxObservedRoster=$rosterMax;failureObservations=@($session|Where-Object {$_.event -eq 'lifecycle' -and $_.b -in @(5,13,14,15,16)});chatDelivery='BLOCKED';renderedPixels='BLOCKED';physicalInput='BLOCKED';serverScoreboard='BLOCKED';scope='Latest authenticated launch only; lifecycle plus matching successful state response required. Counters are facts, never visual/input/delivery acceptance.'}
}
