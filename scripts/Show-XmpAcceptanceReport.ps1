# Local self-contained report UI; no telemetry uploads or external HTML/assets.
function Show-XmpAcceptanceReport($Report,[string]$OutputRoot,[string]$Language,[object[]]$Events,[switch]$NoOpen){
 $fa=$Language -eq 'fa'
 function Esc($value){[Net.WebUtility]::HtmlEncode([string]$value)}
 $title=if($fa){'XMP — آزمون واقعی بازی'}else{'XMP — Real Game Acceptance'}
 $notice=if($fa){'گیم‌پلی تأیید نشده است. مشاهدهٔ فرایند یا حالت موتور، تأیید بازی، تصویر یا تحویل گفتگو نیست. PASS فقط مشاهدهٔ نام‌برده را تأیید می‌کند؛ BLOCKED یعنی مشاهده نشده است.'}else{'GAMEPLAY-UNVERIFIED. A process or engine state is not gameplay acceptance, rendered pixels or chat delivery. PASS applies only to its named observation; BLOCKED means not observed.'}
 $guide=if($fa){'برای آزمون: مرورگر زنده را باز کنید، به سرور واقعی متصل شوید، دریافت منابع را منتظر بمانید، منوی XMP و کلید Escape، گفتگو و جدول امتیاز خود سرور را آزمایش کنید؛ سپس قطع اتصال و خروج از بازی را بزنید و در پایان پنجرهٔ XMP را ببندید. گزارش خودکار در همین پوشه ذخیره می‌شود. اگر پیش‌نیاز کم است فقط نصب رسمی مایکروسافت را استفاده و همین آزمون را دوباره اجرا کنید.'}else{'Use Live browser to connect to a real server. Wait for resources, exercise the XMP menu and Escape, chat, and the server-owned scoreboard. Disconnect, Stop game, then close the XMP window. Reports are collected automatically here. For prerequisites use only the official Microsoft installer and rerun this same action.'}
 $labels=@{escapeInputRestoration='Escape و بازگشت ورودی';keyboardMouse='کلیدها و ماوس';disconnectReturn='قطع اتصال و بازگشت به میزکار';package='یکپارچگی بسته';architecture='معماری فایل‌ها';gtaFiles='فایل‌های GTA';gameVersion='نسخهٔ بازی';directX='پیش‌نیاز DirectX';gameProcess='هویت فرایند بازی';engineIPC='کنترل احرازهویت‌شده';engineReady='آمادگی موتور';connection='پذیرش اتصال';resources='پایان دریافت منابع';gameplayState='حالت درون بازی (نه تأیید گیم‌پلی)';menuVisibilityEvents='باز و بسته شدن منو';inputOwnershipEvents='تحویل مالکیت ورودی';physicalInput='ورودی فیزیکی';rendering='تصویر واقعی';chatSendReceive='تحویل رفت‌وبرگشت گفتگو';serverScoreboard='جدول امتیاز سرور';disconnect='قطع اتصال';shutdown='خروج پاک';eventCoverage='پیوستگی رویدادها';processIdentity='هویت فرایند';authenticatedIPC='کنترل احرازهویت‌شده';loadedXmpModules='ماژول‌های بارشدهٔ XMP';menuInitialization='ساخت منوی موتور';chatInputRequests='درخواست باز کردن گفتگو';chatCommandSubmission='ارسال فرمان گفتگو به مسیر اصلی';serverChatEcho='نمایش پیام دریافتی سرور';rosterSnapshot='دادهٔ واقعی فهرست بازیکنان';resourceDownloadProgress='بایت‌های مشاهده‌شدهٔ دریافت منابع'}
 $rows=foreach($key in $Report.checks.Keys){$label=if($fa -and $labels.ContainsKey($key)){$labels[$key]}else{$key};'<tr><td>'+ (Esc $label) +'<br><small dir="ltr">'+(Esc $key)+'</small></td><td class="'+(Esc $Report.checks[$key])+'">'+(Esc $Report.checks[$key])+'</td></tr>'}
 $issues=foreach($issue in $Report.issues){
  $reason=$issue.reason;$recovery=$issue.recovery
  if($fa){
   $reason=if($issue.status -eq 'BLOCKED'){'در این اجرا مشاهده نشد؛ از اجرای فرایند یا آزمون ساختگی نتیجه‌گیری نمی‌شود.'}else{'بررسی این مؤلفه ناموفق بود؛ علت فنی ثبت‌شده در جزئیات زیر آمده است.'}
   if($issue.component -eq 'gta-detection'){$reason='پوشهٔ قانونی و مجاز GTA انتخاب یا شناسایی نشد؛ بازی اجرا نشد.'}
   if($issue.component -eq 'gta-version'){$reason='نسخهٔ انتخاب‌شده با امضای نسخهٔ کلاسیک US/EU 1.0 موتور تطبیق ندارد؛ دور زدن یا تبدیل اجرایی انجام نمی‌شود.'}
   if($issue.component -eq 'prerequisites'){$reason='پیش‌نیاز رسمی DirectX کم است یا معماری آن نادرست است؛ نام دقیق DLL در گزارش فنی آمده است.'}
   if($issue.eventCode){$reason=switch([int]$issue.eventCode){5{'مسیر اتصال موتور، اتصال را رد کرد.'}13{'مهلت اتصال یا دریافت منابع تمام شد.'}14{'خطای موتور یا منابع مشاهده شد.'}15{'فرایند بازی به‌طور غیرمنتظره پایان یافت.'}16{'خرابی موتور مشاهده شد.'}}}
   $recovery=switch($issue.component){'runtime-integrity'{'بستهٔ کامل و مورد اعتماد همین نسخه را ترمیم کنید؛ DLL تکی جایگزین نکنید.'}'runtime-architecture'{'از بستهٔ کامل بومی x86 استفاده کنید، نه ترکیب فایل‌های نسخه‌های مختلف.'}'prerequisites'{'DirectX June 2010 رسمی مایکروسافت را از پیوند گزارش پیش‌نیاز نصب و همین آزمون را دوباره اجرا کنید.'}'gta-detection'{'پوشهٔ نصب قانونی GTA کلاسیک US/EU 1.0 خود را انتخاب کنید؛ هیچ بازی دانلود نمی‌شود.'}'gta-version'{'نصب پشتیبانی‌شده و قانونی GTA خود را انتخاب کنید؛ راه‌انداز اصلی باید نسخه را بپذیرد.'}'native-lifecycle'{'پیام اصلی موتور را برای کد دقیق خطا بررسی کنید؛ پس از پایان فرایند دوباره تلاش کنید. توقف اجباری یا دور زدن سازگاری انجام نمی‌شود.'}default{'عمل نام‌برده را در نشست واقعی سرور آزمایش کنید. تصویر، ورودی، گفتگو و جدول امتیاز نیازمند مشاهدهٔ شما هستند؛ منابع کش‌شده ممکن است دریافتی نداشته باشند.'}}
  }
  '<li><b>'+ (Esc $issue.component) +'</b>: '+(Esc $issue.status)+'<p dir="auto">'+(Esc $reason)+'</p><p dir="auto">'+(Esc $recovery)+'</p><details><summary>Technical detail / جزئیات فنی</summary><p dir="ltr">'+(Esc $issue.reason)+'</p><p dir="ltr">'+(Esc $issue.recovery)+'</p></details></li>'
 }

 $eventNames=@('Start','Initialize','EngineReady','ConnectRequested','Accepted','Rejected','ResourcesStarted','ResourcesCompleted','GameplayStateObserved','DisconnectRequested','Disconnected','ShutdownRequested','CoreStopped','Timeout','EngineError','UnexpectedExit','Crash')
 $timeline=foreach($e in $Events){$description=if($e.event -eq 'lifecycle' -and $e.b -ge 0 -and $e.b -lt $eventNames.Count){$eventNames[$e.b]}else{$e.event};'<tr><td>'+ (Esc $e.ms)+'</td><td>'+(Esc $description)+'</td><td>'+(Esc $e.a)+'</td><td>'+(Esc $e.b)+'</td><td>'+(Esc $e.c)+'</td></tr>'}
 $prerequisites=''
 if($Report.prerequisites){$p=$Report.prerequisites;$prerequisites='<h2>'+$(if($fa){'پیش‌نیازهای رسمی؛ پس از نصب همین آزمون را دوباره اجرا کنید'}else{'Official prerequisites: rerun this action after installation'})+'</h2><p>'+$(if($fa){'DLLهای x86 یافت‌نشده: '}else{'Missing x86 DLLs: '})+(Esc ($p.missing -join ', '))+'</p><p>'+$(if($fa){'معماری نادرست یا فایل نامعتبر: '}else{'Wrong architecture or invalid: '})+(Esc ($p.invalidArchitecture -join ', '))+'</p><p><a href="https://www.microsoft.com/en-us/download/details.aspx?id=8109">Microsoft DirectX June 2010 (offline)</a></p>'}
 $observations=''

 if($Report.nativeObservations){$n=$Report.nativeObservations;$moduleRows=foreach($name in $n.modules.Keys){'<tr><td dir="ltr">'+(Esc $name)+'</td><td>'+(Esc $n.modules[$name])+'</td></tr>'};$observations='<h2>'+$(if($fa){'مشاهدات عددی؛ بیشینهٔ همین اجرا، نه وضعیت زنده'}else{'Numeric observations: maxima in this run, not live status'})+'</h2><p>'+$(if($fa){'بایت‌های دریافت: '}else{'Download bytes: '})+(Esc $n.maxDownloadedBytes)+' / '+(Esc $n.maxDownloadTotalBytes)+'; '+$(if($fa){'فهرست بازیکنان: '}else{'Roster: '})+(Esc $n.maxObservedRoster)+'</p><table>'+($moduleRows -join '')+'</table><details><summary>Observed facts only — NOT acceptance / فقط مشاهده؛ نه تأیید</summary><pre dir="ltr">'+(Esc ($n.facts|ConvertTo-Json -Depth 4))+'</pre></details>'}
 $feedback=''
 if($Report.ownerObservations){$feedbackRows=foreach($key in $Report.ownerObservations.checks.Keys){$value=$Report.ownerObservations.checks[$key];$label=if($fa -and $labels.ContainsKey($key)){$labels[$key]}else{$key};if($fa){$value=switch($value){'NOT-EXERCISED'{'آزمایش نشد'}'OWNER-REPORTED-WORKING'{'کارکرد صحیح؛ گزارش شخص مالک'}'OWNER-REPORTED-FAILURE'{'اشکال؛ گزارش شخص مالک'}}};'<tr><td>'+(Esc $label)+'</td><td>'+(Esc $value)+'</td></tr>'};$feedback='<h2>OWNER-REPORTED / '+$(if($fa){'مشاهدات شخص مالک؛ جدا از شواهد موتور'}else{'Separate from engine evidence'})+'</h2><table>'+($feedbackRows -join '')+'</table>'}

 $direction=if($fa){'rtl'}else{'ltr'}
 $html=@"
<!doctype html><html lang="$Language" dir="$direction"><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>$(Esc $title)</title>
<style>body{font:16px/1.7 'Segoe UI',Tahoma,sans-serif;background:#f5f4f0;color:#202a30;max-width:960px;margin:32px auto;padding:16px}h1{font-size:28px}.notice{border:2px solid #8c5c11;padding:18px;background:#fff4dc}table{border-collapse:collapse;width:100%;background:white}td,th{padding:8px;border:1px solid #d6d6d6;text-align:start}.PASS{color:#176336}.FAIL{color:#a12424}.BLOCKED{color:#72510d}small{color:#59656b}code{direction:ltr;unicode-bidi:isolate}details{margin:24px 0}li{margin:16px 0}</style>
<h1>$(Esc $title)</h1><p class="notice">$(Esc $notice)</p><p>$(Esc $guide)</p><p>Source: <code>$(Esc $Report.sourceCommit)</code></p><table>$($rows -join '')</table>
$prerequisites
$observations
$feedback
<details open><summary>$(if($fa){'علت‌ها و بازیابی / Component & recovery'}else{'Component, reason & recovery'})</summary><ul>$($issues -join '')</ul></details>
<details><summary>$(if($fa){'گزارش رویدادهای عددی (بدون پیام گفتگو یا نام بازیکن)'}else{'Numeric event timeline (no chat text or player names)'})</summary><table dir="ltr"><tr><th>ms</th><th>event</th><th>a</th><th>b</th><th>c</th></tr>$($timeline -join '')</table></details>
<p>$(if($fa){'اطلاعات فنی کامل به‌صورت محلی ذخیره شده است؛ هیچ گزارشی بارگذاری نمی‌شود.'}else{'Full technical evidence is saved locally. Nothing is uploaded automatically.'}) <a href="report.json">report.json</a></p></html>
"@
 $path=Join-Path $OutputRoot 'REPORT.html';$html|Set-Content -LiteralPath $path -Encoding UTF8
 if(!$NoOpen){Start-Process -FilePath $path}
}

function Get-XmpOwnerFeedback([string]$Language){
 Add-Type -AssemblyName System.Windows.Forms
 $fa=$Language -eq 'fa';$form=New-Object Windows.Forms.Form;$form.Text=if($fa){'XMP — مشاهدات شخص مالک'}else{'XMP — owner observations'};$form.Width=650;$form.Height=430;$form.StartPosition='CenterScreen';$form.AutoScaleMode='Dpi'
 if($fa){$form.RightToLeft='Yes';$form.RightToLeftLayout=$true}
 $intro=New-Object Windows.Forms.Label;$intro.SetBounds(18,12,595,65);$intro.Text=if($fa){'فقط آنچه در همین نشست دیدید ثبت کنید. این پاسخ‌ها گزارش شخص شماست، نه رویداد موتور یا تأیید خودکار گیم‌پلی. متن گفتگو یا نام بازیکن ثبت نمی‌شود.'}else{'Record only what you saw in THIS session. These are owner reports, not engine observations or automatic gameplay verification. No chat text or player names are collected.'};$form.Controls.Add($intro)
 $labels=if($fa){@('نمایش منو و متن فارسی/انگلیسی','Escape و بازگشت ورودی به بازی','کلیدها و ماوس منوی XMP','ارسال و دریافت واقعی گفتگو','جدول امتیاز خود سرور','قطع اتصال و بازگشت به میزکار')}else{@('Menu rendering and Persian/English text','Escape restores game input','XMP menu keyboard/mouse handling','Actual chat send AND receive','Server-owned scoreboard','Disconnect and return to desktop')}
 $keys=@('rendering','escapeInputRestoration','keyboardMouse','chatSendReceive','serverScoreboard','disconnectReturn');$boxes=@()
 for($i=0;$i -lt $keys.Count;$i++){$label=New-Object Windows.Forms.Label;$label.SetBounds(18,82+$i*40,350,30);$label.Text=$labels[$i];$form.Controls.Add($label);$box=New-Object Windows.Forms.ComboBox;$box.SetBounds(380,80+$i*40,225,30);$box.DropDownStyle='DropDownList';$choices=if($fa){@('آزمایش نشد','کارکرد صحیح مشاهده شد','اشکال مشاهده شد')}else{@('Not exercised','Observed working','Observed failure')};$box.Items.AddRange([object[]]$choices);$box.SelectedIndex=0;$form.Controls.Add($box);$boxes+=,$box}
 $button=New-Object Windows.Forms.Button;$button.SetBounds(380,330,225,32);$button.Text=if($fa){'ذخیره و نمایش گزارش'}else{'Save and open report'};$button.DialogResult='OK';$form.AcceptButton=$button;$form.Controls.Add($button)
 $result=[ordered]@{provenance='OWNER-REPORTED; not machine-observed, not proof of message delivery';checks=[ordered]@{}}
 try{$null=$form.ShowDialog();for($i=0;$i -lt $keys.Count;$i++){$result.checks[$keys[$i]]=@('NOT-EXERCISED','OWNER-REPORTED-WORKING','OWNER-REPORTED-FAILURE')[$boxes[$i].SelectedIndex]}}finally{$form.Dispose()}
 return $result
}
