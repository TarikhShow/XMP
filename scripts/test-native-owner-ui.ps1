# Actual Win32 owner smoke. Optional Start test ONLY with observed missing prerequisites; never launches GTA.
param([Parameter(Mandatory=$true)][string]$Executable,[Parameter(Mandatory=$true)][string]$Output,[switch]$TestMissingPrerequisites)
$ErrorActionPreference='Stop'
New-Item -ItemType Directory -Path $Output -Force | Out-Null
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class XmpOwnerUI {
 [StructLayout(LayoutKind.Sequential)] public struct Rect {public int L,T,R,B;}
 [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h,out Rect r);
 [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h,IntPtr dc,uint flags);
 [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h,uint m,IntPtr w,IntPtr l);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string cls,string title);
 [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h,out uint pid);
 [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)] static extern Microsoft.Win32.SafeHandles.SafeFileHandle CreateFile(string name,uint access,uint share,IntPtr sa,uint creation,uint flags,IntPtr template);
 [DllImport("kernel32.dll",SetLastError=true)] static extern bool GetNamedPipeServerProcessId(Microsoft.Win32.SafeHandles.SafeFileHandle h,out uint pid);
 public static bool ProbeOwnerDiscovery() {
  string name="xmp-owner-test-"+Guid.NewGuid().ToString("N");
  using(var server=new System.IO.Pipes.NamedPipeServerStream(name,System.IO.Pipes.PipeDirection.InOut,1,System.IO.Pipes.PipeTransmissionMode.Message,System.IO.Pipes.PipeOptions.Asynchronous)) {
   var pending=server.WaitForConnectionAsync();
   using(var client=CreateFile(@"\\.\pipe\"+name,0,0,IntPtr.Zero,3,0x80,IntPtr.Zero)) {
    uint pid;return !client.IsInvalid && pending.Wait(2000) && GetNamedPipeServerProcessId(client,out pid) && pid==(uint)System.Diagnostics.Process.GetCurrentProcess().Id;
   }
  }
 }

}
'@
if(![XmpOwnerUI]::ProbeOwnerDiscovery()){throw 'Actual Windows native-owner pipe PID discovery failed'}
$arguments=@()
$oldDiagnostic=$env:XMP_DIAGNOSTIC_DIR
if($TestMissingPrerequisites){
 $root=Split-Path ([IO.Path]::GetFullPath($Executable))
 $prereq=& (Join-Path $root 'Test-XmpPrerequisites.ps1') -RuntimeRoot $root
 if($prereq.status -ne 'FAIL'){throw 'Start-block test requires genuinely missing prerequisites; refusing possible game launch'}
 $env:XMP_DIAGNOSTIC_DIR=[IO.Path]::GetFullPath($Output);$arguments=@('--diagnose')
}
try{
 if($arguments.Count){$process=Start-Process -FilePath ([IO.Path]::GetFullPath($Executable)) -ArgumentList $arguments -PassThru}else{$process=Start-Process -FilePath ([IO.Path]::GetFullPath($Executable)) -PassThru}
}finally{$env:XMP_DIAGNOSTIC_DIR=$oldDiagnostic}
try {
 if(!$process.WaitForInputIdle(10000)){throw 'Native owner did not become input-idle'}
 $process.Refresh();$handle=$process.MainWindowHandle
 if($handle -eq [IntPtr]::Zero -or $process.MainWindowTitle -notmatch '^XMP'){throw 'Actual native owner window not observed'}
 if($TestMissingPrerequisites){
  # The native C runtime holds the live log exclusively. Observe only growth
  # here; assert its actual events after normal owner exit releases the file.
  $deadline=[DateTime]::UtcNow.AddSeconds(70)
  $events=Join-Path $Output 'events.jsonl'
  do{
   if((Test-Path $events) -and (Get-Item $events).Length -gt 100){break}
   Start-Sleep -Milliseconds 100
  }while([DateTime]::UtcNow -lt $deadline)
 }
 $r=New-Object XmpOwnerUI+Rect
 if(![XmpOwnerUI]::GetWindowRect($handle,[ref]$r)){throw 'Window dimensions unavailable'}
 $bitmap=New-Object Drawing.Bitmap ($r.R-$r.L),($r.B-$r.T)
 $graphics=[Drawing.Graphics]::FromImage($bitmap);$dc=$graphics.GetHdc()
 try{if(![XmpOwnerUI]::PrintWindow($handle,$dc,0)){throw 'Real window capture failed'}}finally{$graphics.ReleaseHdc($dc)}
 try{$bitmap.Save((Join-Path ([IO.Path]::GetFullPath($Output)) 'native-owner.png'),[Drawing.Imaging.ImageFormat]::Png)}finally{$graphics.Dispose();$bitmap.Dispose()}
 $null=[XmpOwnerUI]::PostMessage($handle,0x10,[IntPtr]::Zero,[IntPtr]::Zero)
 $deadline=[DateTime]::UtcNow.AddSeconds(8);$answered=$false
 while(!$process.WaitForExit(100) -and [DateTime]::UtcNow -lt $deadline){
  $dialog=[XmpOwnerUI]::FindWindow('#32770','XMP')
  if($dialog -ne [IntPtr]::Zero){[uint32]$dialogPid=0;$null=[XmpOwnerUI]::GetWindowThreadProcessId($dialog,[ref]$dialogPid);if($dialogPid -eq $process.Id){$null=[XmpOwnerUI]::PostMessage($dialog,0x111,[IntPtr]1,[IntPtr]::Zero);$answered=$true}}
 }
 if(!$process.HasExited -or $process.ExitCode -ne 0 -or !$answered){throw 'Native owner normal close confirmation failed'}
 if($TestMissingPrerequisites){
  $observed=@(Get-Content -LiteralPath $events | ForEach-Object {$_ | ConvertFrom-Json})
  if(!@($observed | Where-Object {$_.event -eq 'prerequisiteBlocked'}).Count -or @($observed | Where-Object {$_.event -eq 'bootstrap'}).Count){throw 'Native prerequisite gate not observed or bootstrap unexpectedly started'}
 }
 $record=@{classification='PASS' ;scope='Actual native Win32 owner window startup/capture/confirmed close; optional Start blocked by genuine missing prerequisites, never game acceptance';prerequisiteStartBlockTest=[bool]$TestMissingPrerequisites;gameplay='BLOCKED';gtaLaunched=$false}
 $record | ConvertTo-Json | Set-Content (Join-Path $Output 'native-owner-ui.json')
 Write-Host ('::notice title=native-owner-window::'+($record|ConvertTo-Json -Compress))
 # Mirror only this CI-owned product window PNG, never a desktop/game screenshot.
 $image=[Convert]::ToBase64String([IO.File]::ReadAllBytes((Join-Path $Output 'native-owner.png')))
 $parts=[int][Math]::Ceiling($image.Length/3500.0)
 if($parts -le 5){for($i=0;$i -lt $parts;$i++){$part=$image.Substring($i*3500,[Math]::Min(3500,$image.Length-$i*3500));Write-Host "::notice title=native-owner-image-$($i+1)-of-${parts}::$part"}}

}finally{
 # Only this CI-owned owner process is terminated on test failure; never a game.
 if(!$process.HasExited){$process.Kill();$process.WaitForExit()}
 $process.Dispose()
}
