# Real native application controls + per-user persistence on Windows. No game/network connection.
param([Parameter(Mandatory=$true)][string]$Executable,[Parameter(Mandatory=$true)][string]$Output,[switch]$LiveDiscovery)
$ErrorActionPreference='Stop'
New-Item -ItemType Directory -Path $Output -Force | Out-Null
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class XmpDesktopTest {
 [StructLayout(LayoutKind.Sequential)] public struct Rect{public int L,T,R,B;}
 [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h,IntPtr dc,uint flags);
 [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
 [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h,out Rect r);
 [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h,out Rect r);
 [DllImport("user32.dll")] public static extern int MapWindowPoints(IntPtr from,IntPtr to,ref Rect r,uint count);
 [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h,IntPtr after,int x,int y,int w,int height,uint flags);
 [DllImport("user32.dll",EntryPoint="SendMessageTimeoutW",CharSet=CharSet.Unicode)] private static extern IntPtr ReadText(IntPtr h,uint m,IntPtr w,System.Text.StringBuilder b,uint flags,uint timeout,out IntPtr result);
 public static string Text(IntPtr h){var b=new System.Text.StringBuilder(2048);IntPtr result;if(ReadText(h,13,(IntPtr)2048,b,2,4000,out result)==IntPtr.Zero)throw new Exception("Text read timed out");return b.ToString();}
 [DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr h);
 [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr h,IntPtr dc);
 [DllImport("gdi32.dll")] static extern IntPtr SelectObject(IntPtr dc,IntPtr obj);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int DrawText(IntPtr dc,string text,int count,ref Rect rect,uint format);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h,System.Text.StringBuilder name,int count);
 [DllImport("user32.dll")] static extern IntPtr GetWindow(IntPtr h,uint cmd);
 public static string ClippedCaptions(IntPtr parent){var failures="";for(var h=GetWindow(parent,5);h!=IntPtr.Zero;h=GetWindow(h,2)){if(!IsWindowVisible(h))continue;var cls=new System.Text.StringBuilder(32);GetClassName(h,cls,32);if(cls.ToString()!="STATIC"&&cls.ToString()!="BUTTON")continue;var text=Text(h);if(text.Length==0)continue;Rect client;GetClientRect(h,out client);var rect=client;bool button=cls.ToString()=="BUTTON";rect.R-=button?8:0;rect.B=0;var dc=GetDC(h);var old=SelectObject(dc,SendMessage(h,0x31,IntPtr.Zero,IntPtr.Zero));DrawText(dc,text,text.Length,ref rect,0x400|0x10|0x800);SelectObject(dc,old);ReleaseDC(h,dc);if(rect.B>client.B-(button?4:0))failures+=text+" [height "+rect.B+">"+client.B+"]; ";}return failures;}
 [StructLayout(LayoutKind.Sequential)] struct GuiInfo{public int Size,Flags;public IntPtr Active,Focus,Capture,MenuOwner,MoveSize,Caret;public Rect CaretRect;}
 [DllImport("user32.dll")] static extern bool GetGUIThreadInfo(uint id,ref GuiInfo info);
 public static IntPtr ThreadFocus(IntPtr h){uint pid;var thread=GetWindowThreadProcessId(h,out pid);var info=new GuiInfo();info.Size=Marshal.SizeOf(info);if(!GetGUIThreadInfo(thread,ref info))throw new Exception("Cannot query actual UI thread focus");return info.Focus;}

 [DllImport("user32.dll",EntryPoint="GetWindowLongPtrW")] public static extern IntPtr WindowStyle(IntPtr h,int index);
 [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
 [DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr h,int id);
 [DllImport("user32.dll",EntryPoint="SendMessageTimeoutW",CharSet=CharSet.Unicode,SetLastError=true)] private static extern IntPtr SendText(IntPtr h,uint m,IntPtr w,string text,uint flags,uint timeout,out IntPtr result);
 public static bool SetWindowText(IntPtr h,string text){IntPtr result;if(SendText(h,0xC,IntPtr.Zero,text,2,4000,out result)==IntPtr.Zero)throw new Exception("Desktop text message timed out");return result!=IntPtr.Zero;}
 [DllImport("user32.dll",SetLastError=true)] private static extern IntPtr SendMessageTimeout(IntPtr h,uint m,IntPtr w,IntPtr l,uint flags,uint timeout,out IntPtr result);
 public static IntPtr SendMessage(IntPtr h,uint m,IntPtr w,IntPtr l){IntPtr result;if(SendMessageTimeout(h,m,w,l,2,4000,out result)==IntPtr.Zero)throw new Exception("Desktop control message timed out: "+m+" id="+w);return result;}
 [DllImport("user32.dll")] public static extern IntPtr FindWindow(string cls,string title);
 [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h,uint m,IntPtr w,IntPtr l);
 [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h,out uint pid);
}
'@
$local=Join-Path $env:TEMP ('XMP-desktop-'+[Guid]::NewGuid().ToString('N'));New-Item -ItemType Directory $local | Out-Null
$old=$env:LOCALAPPDATA;$process=$null;$startupSamples=New-Object System.Collections.Generic.List[double]
function Launch {
 $watch=[Diagnostics.Stopwatch]::StartNew()
 $env:LOCALAPPDATA=$local
 try{$script:process=Start-Process -FilePath ([IO.Path]::GetFullPath($Executable)) -PassThru}finally{$env:LOCALAPPDATA=$old}
 if(!$process.WaitForInputIdle(10000)){throw 'Actual desktop did not become input idle'}
 $watch.Stop();$startupSamples.Add($watch.Elapsed.TotalMilliseconds)
 $process.Refresh();if(!$process.MainWindowHandle){throw 'Actual XMP window absent'}
 return $process.MainWindowHandle
}
function CloseOwner([IntPtr]$h){
 $null=[XmpDesktopTest]::PostMessage($h,0x10,[IntPtr]::Zero,[IntPtr]::Zero)
 $deadline=[DateTime]::UtcNow.AddSeconds(8)
 while(!$process.WaitForExit(100) -and [DateTime]::UtcNow -lt $deadline){$dialog=[XmpDesktopTest]::FindWindow('#32770','XMP');if($dialog -ne [IntPtr]::Zero){[uint32]$pidValue=0;$null=[XmpDesktopTest]::GetWindowThreadProcessId($dialog,[ref]$pidValue);if($pidValue -eq $process.Id){$null=[XmpDesktopTest]::PostMessage($dialog,0x111,[IntPtr]1,[IntPtr]::Zero)}}}
 if(!$process.HasExited -or $process.ExitCode -ne 0){throw 'Native desktop normal close failed'}
 $process.Dispose();$script:process=$null
}
function CaptureHub([IntPtr]$h){
 $r=New-Object XmpDesktopTest+Rect;$null=[XmpDesktopTest]::GetWindowRect($h,[ref]$r)
 $bitmap=New-Object Drawing.Bitmap ($r.R-$r.L),($r.B-$r.T);$graphics=[Drawing.Graphics]::FromImage($bitmap);$dc=$graphics.GetHdc()
 try{if(![XmpDesktopTest]::PrintWindow($h,$dc,0)){throw 'Native hub capture failed'}}finally{$graphics.ReleaseHdc($dc);$graphics.Dispose()}
 try{
  $bitmap.Save((Join-Path ([IO.Path]::GetFullPath($Output)) 'native-hub-home.png'),[Drawing.Imaging.ImageFormat]::Png)

 }finally{$bitmap.Dispose()}
}
try{
 Write-Host 'Desktop smoke: launch' 
 $h=Launch
 CaptureHub $h
 $before=$process.TotalProcessorTime;$idle=[Diagnostics.Stopwatch]::StartNew();Start-Sleep -Milliseconds 1000;$process.Refresh();$idle.Stop();$cpuMs=($process.TotalProcessorTime-$before).TotalMilliseconds;$workingSet=$process.WorkingSet64
 $null=[XmpDesktopTest]::SetWindowText([XmpDesktopTest]::GetDlgItem($h,104),'mtasa://127.0.0.1:22003')
 $null=[XmpDesktopTest]::SendMessage($h,0x111,[IntPtr]201,[IntPtr]::Zero)
 Write-Host 'Desktop smoke: favorite insert'
 $null=[XmpDesktopTest]::SendMessage($h,0x111,[IntPtr]110,[IntPtr]::Zero)
 $list=[XmpDesktopTest]::GetDlgItem($h,103)
 if([XmpDesktopTest]::SendMessage($list,0x18B,[IntPtr]::Zero,[IntPtr]::Zero).ToInt32() -ne 1){throw 'Actual favorite not inserted'}
 $null=[XmpDesktopTest]::SetWindowText([XmpDesktopTest]::GetDlgItem($h,105),'XmpOwner')
 Write-Host 'Desktop smoke: profile save'
 $null=[XmpDesktopTest]::SendMessage($h,0x111,[IntPtr]112,[IntPtr]::Zero)
 $null=[XmpDesktopTest]::SetWindowText([XmpDesktopTest]::GetDlgItem($h,101),'not-matching')
 if([XmpDesktopTest]::SendMessage($list,0x18B,[IntPtr]::Zero,[IntPtr]::Zero).ToInt32() -ne 0){throw 'Actual saved-address search did not filter'}
 Write-Host 'Desktop smoke: Persian switch / actual mirrored address position'
 $beforeRect=New-Object XmpDesktopTest+Rect;$null=[XmpDesktopTest]::GetWindowRect([XmpDesktopTest]::GetDlgItem($h,104),[ref]$beforeRect)
 $null=[XmpDesktopTest]::SendMessage($h,0x111,[IntPtr]115,[IntPtr]::Zero)
 if([XmpDesktopTest]::Text([XmpDesktopTest]::GetDlgItem($h,1)) -notmatch '[\u0600-\u06ff]'){throw 'Persian caption absent'}
 $afterRect=New-Object XmpDesktopTest+Rect;$null=[XmpDesktopTest]::GetWindowRect([XmpDesktopTest]::GetDlgItem($h,104),[ref]$afterRect)
 if(([XmpDesktopTest]::WindowStyle([XmpDesktopTest]::GetDlgItem($h,101),-16).ToInt64() -band 2) -eq 0){throw 'Persian search edit is not right aligned'}
 if(([XmpDesktopTest]::WindowStyle([XmpDesktopTest]::GetDlgItem($h,104),-20).ToInt64() -band 0x2000) -ne 0){throw 'Technical direct address was incorrectly forced to RTL'}
 if($afterRect.L -le $beforeRect.L){throw 'RTL did not mirror the edit position'}
 # Exercise Windows dialog keyboard traversal; not physical-key certification.
 $null=[XmpDesktopTest]::SetForegroundWindow($h)
 $searchControl=[XmpDesktopTest]::GetDlgItem($h,101);$null=[XmpDesktopTest]::SendMessage($h,0x28,$searchControl,[IntPtr]1)
 $prior=[XmpDesktopTest]::ThreadFocus($h)
 if($prior -ne $searchControl){throw ("Could not establish actual window focus for keyboard test: "+$prior+" expected="+$searchControl)}
 foreach($step in 1..3){$null=[XmpDesktopTest]::PostMessage($h,0x100,[IntPtr]9,[IntPtr]::Zero);Start-Sleep -Milliseconds 100;$focus=[XmpDesktopTest]::ThreadFocus($h);if($focus -eq [IntPtr]::Zero -or $focus -eq $prior){throw ("Actual dialog TAB did not move focus: step="+$step+" previous="+$prior+" actual="+$focus)};$prior=$focus}
 Write-Host 'Desktop smoke: resize'
 $null=[XmpDesktopTest]::SetWindowPos($h,[IntPtr]::Zero,0,0,900,640,6)
 $bounds=New-Object XmpDesktopTest+Rect;$null=[XmpDesktopTest]::GetClientRect($h,[ref]$bounds)
 foreach($id in @(1,2,3,4,5,6,7,101,102,103,104,105,110,111,112,113,114,115)){$control=[XmpDesktopTest]::GetDlgItem($h,$id);$r=New-Object XmpDesktopTest+Rect;$null=[XmpDesktopTest]::GetWindowRect($control,[ref]$r);$null=[XmpDesktopTest]::MapWindowPoints([IntPtr]::Zero,$h,[ref]$r,2);if(!$control -or $r.L -lt 0 -or $r.T -lt 0 -or $r.R -gt $bounds.R -or $r.B -gt $bounds.B){throw "Native control clipped after actual 900x640 resize: $id"}}
 $buttonRects=@()
 foreach($id in @(1,2,3,4,5,6,7,113,114,115)){$control=[XmpDesktopTest]::GetDlgItem($h,$id);if(![XmpDesktopTest]::IsWindowVisible($control)){continue};$r=New-Object XmpDesktopTest+Rect;$null=[XmpDesktopTest]::GetWindowRect($control,[ref]$r);foreach($b in $buttonRects){if($r.L -lt $b.R -and $r.R -gt $b.L -and $r.T -lt $b.B -and $r.B -gt $b.T){throw "Native action buttons overlap: $id"}};$buttonRects+=,$r}
 foreach($page in 200..204){$null=[XmpDesktopTest]::SendMessage($h,0x111,[IntPtr]$page,[IntPtr]::Zero);$clipped=[XmpDesktopTest]::ClippedCaptions($h);if($clipped){throw ('Persian visible page captions clipped at 900x640, page '+$page+': '+$clipped)}}
 Write-Host 'Desktop smoke: normal close'
 CloseOwner $h
 $ini=Join-Path $local 'XMP/NativeProfile/desktop.ini'
 if(!(Test-Path $ini)){throw 'Per-user profile was not written'}
 $text=Get-Content $ini -Raw
 if($text -notmatch '127.0.0.1:22003\|1\|0' -or $text -notmatch 'XmpOwner'){throw 'Real profile/favorite persistence mismatch or fabricated recent flag'}
 $h=Launch;if([XmpDesktopTest]::Text([XmpDesktopTest]::GetDlgItem($h,1)) -notmatch '[\u0600-\u06ff]'){throw 'Language was not restored'}
 $null=[XmpDesktopTest]::SendMessage($h,0x111,[IntPtr]115,[IntPtr]::Zero)
 if([XmpDesktopTest]::Text([XmpDesktopTest]::GetDlgItem($h,1)) -ne 'Start / focus game'){throw 'English switch failed'}
 $list=[XmpDesktopTest]::GetDlgItem($h,103)
 if([XmpDesktopTest]::SendMessage($list,0x18B,[IntPtr]::Zero,[IntPtr]::Zero).ToInt32() -ne 1){throw 'Favorite not restored across actual process restart'}
 $liveRows=0
 if($LiveDiscovery){
  $null=[XmpDesktopTest]::SendMessage($h,0x111,[IntPtr]201,[IntPtr]::Zero)
  $null=[XmpDesktopTest]::SendMessage($h,0x111,[IntPtr]120,[IntPtr]::Zero)
  $deadline=[DateTime]::UtcNow.AddSeconds(30)
  do{Start-Sleep -Milliseconds 250;$liveRows=[XmpDesktopTest]::SendMessage($list,0x18B,[IntPtr]::Zero,[IntPtr]::Zero).ToInt32()}while($liveRows -le 1 -and [DateTime]::UtcNow -lt $deadline)
  if($liveRows -le 1){throw 'Actual desktop browser did not import a live master list; saved address fixture is not live data'}
  CaptureHub $h
  Write-Output ("::notice title=actual-desktop-live-browser::PASS native UI Refresh received $liveRows rows from live MTA discovery (includes one isolated saved-address fixture); no game or connection")
 }

 Write-Host 'Desktop smoke: normal close'
 CloseOwner $h
 $record=@{classification='PASS';scope='Actual paged native XMP navigation/favorite/search/profile persistence and normal close/restart';gta='BLOCKED';liveServerQueried=[bool]$LiveDiscovery;liveRowsInActualList=$liveRows;connectClicked=$false;language='PASS actual fa/en captions, RTL mirroring, persistence, caption text extents and dialog traversal';desktopResize='PASS actual controls remain inside 900x640 window';ownerStartupMs=@($startupSamples);idleSampleWallMs=$idle.Elapsed.TotalMilliseconds;idleCpuMs=$cpuMs;workingSetBytes=$workingSet}
 $record | ConvertTo-Json | Set-Content (Join-Path $Output 'native-desktop.json')
 Write-Host ('::notice title=native-desktop::'+($record | ConvertTo-Json -Compress))
}finally{if($process -and !$process.HasExited){$process.Kill();$process.WaitForExit()};$env:LOCALAPPDATA=$old}
