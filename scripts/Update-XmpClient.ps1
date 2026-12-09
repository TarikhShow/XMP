# XMP-owned updates only. Explicit UI action; HTTPS metadata + GitHub asset SHA256.
# Never installs prerequisites, executes downloaded files or overwrites a runtime.
param([ValidateSet('Check','Download')][string]$Action='Check',[Parameter(Mandatory=$true)][string]$Output,[string]$CancelFile,[string]$CurrentVersion='0.16.0.1',[string]$DownloadRoot=(Join-Path $env:LOCALAPPDATA 'XMP/Downloads'))
$ErrorActionPreference='Stop'
function NoLink([string]$Path){$p=[IO.Path]::GetFullPath($Path);while($p){if((Test-Path -LiteralPath $p) -and ((Get-Item -LiteralPath $p -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Redirected update path refused'};$p=[IO.Path]::GetDirectoryName($p)}}
$state='Checking';$version='';$file='';$hash='';$received=0L;$total=0L;$partial=$null
function Emit([string]$State){
 $script:state=$State;NoLink $Output;NoLink ($Output+'.previous');$temp=$Output+'.new';NoLink $temp
 @('[update]',"state=$State","version=$version","file=$file","sha256=$hash","received=$received","total=$total")|Set-Content -LiteralPath $temp -Encoding Unicode
 if(Test-Path -LiteralPath $Output){[IO.File]::Replace($temp,$Output,($Output+'.previous'))}else{[IO.File]::Move($temp,$Output)}
}
try{
 NoLink $DownloadRoot;NoLink $Output;New-Item -ItemType Directory -Force ([IO.Path]::GetDirectoryName([IO.Path]::GetFullPath($Output)))|Out-Null
 Emit Checking
 [Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
 $headers=@{'User-Agent'='XMP-Native-Update';'Accept'='application/vnd.github+json'}
 $releases=Invoke-RestMethod -Uri 'https://api.github.com/repos/TarikhShow/XMP/releases?per_page=50' -Headers $headers -TimeoutSec 25
 $choices=@(foreach($release in $releases){if(!$release.draft -and $release.tag_name -match '^v(0\.\d+\.\d+)-beta\.(\d+)$'){
  [pscustomobject]@{release=$release;order=[Version]($Matches[1]+'.'+$Matches[2])}
 }})
 $choice=$choices|Sort-Object order -Descending|Select-Object -First 1
 if(!$choice){Emit Unavailable;exit 0}
 $version=$choice.release.tag_name
 if($choice.order -le [Version]$CurrentVersion){Emit Current;exit 0}
 $assets=@($choice.release.assets|Where-Object {$_.name -match '^XMP-Native-[a-f0-9]{12}-Setup-GAMEPLAY-UNVERIFIED\.exe$'})
 if($assets.Count -ne 1){throw 'Missing unique native Setup asset'}
 $asset=$assets[0];$total=[long]$asset.size
 if($total -lt 1000000 -or $total -gt 1073741824 -or $asset.digest -notmatch '^sha256:([a-f0-9]{64})$'){throw 'Missing authoritative asset SHA256/size'}
 $hash=$Matches[1]
 $expected='https://github.com/TarikhShow/XMP/releases/download/'+$version+'/'+$asset.name
 if($asset.browser_download_url -ne $expected){throw 'Unexpected update origin'}
 Emit Available;if($Action -eq 'Check'){exit 0}
 NoLink $DownloadRoot;New-Item -ItemType Directory -Force $DownloadRoot|Out-Null
 $destination=Join-Path $DownloadRoot $asset.name;NoLink $destination
 if((Test-Path -LiteralPath $destination) -and (Get-FileHash -LiteralPath $destination).Hash -eq $hash){$file=$destination;$received=$total;Emit Ready;exit 0}
 Add-Type -AssemblyName System.Net.Http
 $client=New-Object Net.Http.HttpClient;$client.Timeout=[TimeSpan]::FromMinutes(15);$client.DefaultRequestHeaders.UserAgent.ParseAdd('XMP-Native-Update')
 $response=$null;$source=$null;$stream=$null
 try{
  $response=$client.GetAsync($expected,[Net.Http.HttpCompletionOption]::ResponseHeadersRead).GetAwaiter().GetResult();$response.EnsureSuccessStatusCode()|Out-Null
  $uri=$response.RequestMessage.RequestUri
  if($uri.Scheme -ne 'https' -or $uri.Host -notin @('github.com','release-assets.githubusercontent.com','objects.githubusercontent.com')){throw 'Unexpected redirected update origin'}
  $partial=$destination+'.partial-'+[Guid]::NewGuid().ToString('N');NoLink $partial
  $stream=[IO.File]::Open($partial,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
  $source=$response.Content.ReadAsStreamAsync().GetAwaiter().GetResult();$buffer=New-Object byte[] 65536;$last=[DateTime]::UtcNow
  Emit Downloading
  while(($count=$source.Read($buffer,0,$buffer.Length)) -gt 0){
   if($CancelFile -and (Test-Path -LiteralPath $CancelFile)){Emit Cancelled;exit 0}
   $received+=$count;if($received -gt $total){throw 'Update exceeds published size'};$stream.Write($buffer,0,$count)
   if(([DateTime]::UtcNow-$last).TotalMilliseconds -ge 300){Emit Downloading;$last=[DateTime]::UtcNow}
  }
  $stream.Dispose();$stream=$null
 }finally{if($stream){$stream.Dispose()};if($source){$source.Dispose()};if($response){$response.Dispose()};$client.Dispose()}
 Emit Verifying
 if($received -ne $total -or (Get-FileHash -LiteralPath $partial).Hash -ne $hash){throw 'Downloaded Setup hash/size mismatch'}
 if(Test-Path -LiteralPath $destination){Move-Item -LiteralPath $destination -Destination ($destination+'.owner-backup-'+[Guid]::NewGuid().ToString('N'))}
 [IO.File]::Move($partial,$destination);$partial=$null;$file=$destination;Emit Ready
}catch{try{Emit Failed}catch{};exit 1}finally{if($partial -and (Test-Path -LiteralPath $partial)){Remove-Item -LiteralPath $partial -Force}}
