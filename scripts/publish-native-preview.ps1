# CI-owned native window only, not a desktop/game capture. Separate annotation budget.
param([string]$Image)
$ErrorActionPreference='Stop'
if(!(Test-Path $Image)){return}
Add-Type -AssemblyName System.Drawing
$original=[Drawing.Image]::FromFile([IO.Path]::GetFullPath($Image))
try{
 $small=New-Object Drawing.Bitmap $original,([Drawing.Size]::new(600,430));$stream=New-Object IO.MemoryStream
 try{
  $codec=[Drawing.Imaging.ImageCodecInfo]::GetImageEncoders()|Where-Object MimeType -eq 'image/jpeg'
  $parameters=New-Object Drawing.Imaging.EncoderParameters 1;$parameters.Param[0]=[Drawing.Imaging.EncoderParameter]::new([Drawing.Imaging.Encoder]::Quality,[long]25)
  $small.Save($stream,$codec,$parameters);$base64=[Convert]::ToBase64String($stream.ToArray());$count=[int][Math]::Ceiling($base64.Length/4000.0)
  if($count -gt 10){throw 'Preview exceeds independent annotation budget; PNG retained in artifact'}
  for($i=0;$i -lt $count;$i++){$part=$base64.Substring($i*4000,[Math]::Min(4000,$base64.Length-$i*4000));Write-Host "::notice title=hub-preview-$($i+1)-of-${count}::$part"}
 }finally{$small.Dispose();$stream.Dispose()}
}finally{$original.Dispose()}
