# XMP 2.1.0-beta.1 — Windows Beta برای تست کاربر

**Installer واقعی ساخته شد.** نتیجه build نهایی: **SUCCESS**. وضعیت محصول: **PARTIALLY READY / Beta unvalidated**؛ نه نسخه تأییدشده برای انتشار عمومی یا gameplay.

## دانلود اصلی — Installer، نه سورس

**[دانلود بسته Windows Beta از GitHub Actions](https://github.com/TarikhShow/XMP/actions/runs/47631010766/artifacts/15980750051)**

برای دانلود ممکن است ورود به GitHub لازم باشد. ZIP را Extract کن؛ Installer داخل پوشه `launcher` قرار دارد:

`XMP-Launcher-2.1.0-beta.1-Setup.exe`

| مشخصات | مقدار |
|---|---|
| حجم خود Installer | **300,810,477 بایت**، حدود 286.88 MiB |
| SHA-256 خود Installer | `3a59ce2dd80d6146b3417674205f256ff1d381f535b5033ede0be02085913066` |
| حجم ZIP اصلی artifact | 301,358,666 بایت |
| SHA-256 ZIP طبق API سرویس Actions | `7e16ad0bf6eb9fdd3a63dd29ba131399ace63fde9c866b751e75a6a20d223aa6` |
| Commit دقیق سورس باینری | `5e631b1664652d0b912f2817e7aa107d3e37013f` |
| Run ID | `47631010766` |
| Workflow | [اجرای موفق Windows](https://github.com/TarikhShow/XMP/actions/runs/47631010766) |
| نام artifact | `XMP-2.1.0-beta.1-Windows-x64-47631010766-1-unvalidated` |
| ماندگاری | ۷ روز؛ طبق API تا `2026-12-13T09:20:46Z` |

Checksum Installer روی Windows runner از فایل واقعی محاسبه و در annotation و `SHA256SUMS.txt` ثبت شده است. API نیز وجود artifact، اندازه و digest ZIP را تأیید می‌کند. دانلود مستقل باینری به sandbox تلاش شد اما به‌علت عدم دسترسی به میزبان ذخیره‌سازی artifact با EOF مسدود ماند؛ بنابراین ادعای hash مجدد باینری دانلودشده در Linux نداریم. این محدودیت مانع دانلود مستقیم توسط مرورگر کاربر از لینک بالا نیست.

## نصب

1. ZIP اصلی artifact را دانلود و کامل Extract کن؛ فایل exe را از داخل ZIP اجرا نکن.
2. در PowerShell پوشه حاوی exe، اجرا کن و نتیجه را با SHA-256 بالا تطبیق بده:

   ```powershell
   Get-FileHash .\XMP-Launcher-2.1.0-beta.1-Setup.exe -Algorithm SHA256
   ```

3. Installer را اجرا و مسیر پیش‌فرض برنامه را ترجیح بده. آن را روی پوشه GTA یا نصب قدیمی موتور دیگر overwrite نکن. نام مسیر می‌تواند فاصله و حروف فارسی داشته باشد؛ این حالت در smoke تست شده است.
4. پس از پایان نصب، XMP را از Start Menu/shortcut یا `XMP.exe` در پوشه نصب اجرا کن. تنظیم فعلی عمداً اجرای خودکار بعد از wizard ندارد.
5. Shell بدون GTA قابل اجراست. برای تست بازی، GTA San Andreas کلاسیک و قانونی باید جداگانه نصب باشد؛ GTA همراه بسته نیست. انتخاب پوشه GTA در Shell فعلاً diagnostic است؛ انتخاب مؤثر GTA در first-run موتور انجام می‌شود.

برنامه امضای تجاری ندارد و ممکن است Windows درباره ناشر ناشناس هشدار دهد. checksum را بررسی کن؛ برای نصب، آنتی‌ویروس یا کنترل امنیتی سیستم را غیرفعال نکن.

### پیش‌نیازها و مرز محیط تست

- Windows x64 به‌روز؛ ترجیحاً ابتدا روی سیستم آزمایشی/VM، نه محیط اصلی بازی. فقط hosted runner مشخص‌شده تست شده، نه همه نسخه‌های Windows و سخت‌افزارها.
- Shell و فایل‌های runtime Electron در بسته هستند. موتور و منابع توزیع‌شدنی، manifest و مجوزها نیز بسته‌بندی شده‌اند.
- برای بازی، ممکن است runtimeهای قدیمی DirectX و Visual C++ x86 لازم باشند. Installer فعلی آزمون/نصب خودکار کامل این پیش‌نیازهای بازی را تضمین نمی‌کند. اگر موتور خطای DLL/runtime بدهد، نام دقیق DLL را ثبت و فقط از بسته رسمی Microsoft استفاده کن.
- نصب موفق روی runner از پیش آماده‌شده، اثبات اجرای بازی روی Windows خام بدون runtimeهای اضافی نیست.

## حذف نصب

ابتدا بازی و XMP را عادی ببند. از Windows Settings → Apps → XMP → Uninstall یا `Uninstall XMP.exe` استفاده کن.

smoke واقعی، حذف فایل اجرایی managed و حفظ یک فایل ناشناخته در پوشه نصب را تأیید کرد. حذف بازگشتی کل پوشه انجام نمی‌شود؛ پوشه باقی‌مانده با فایل‌های کاربر/config الزاماً خطا نیست. حفظ AppData به‌صورت پیش‌فرض تنظیم شده، اما migration/upgrade واقعی Favorites و تنظیمات هنوز روی دو نسخه ویندوزی تست نشده است. uninstall هنگام اجرای GTA یا fault injection تست نشده است.

## نتیجه تست واقعی نهایی

| بررسی | نتیجه و دامنه |
|---|---|
| کامپایل کامل موتور pinned | **PASS**؛ Release / Win32، upstream `1872235d9331ad74ba7f57de49e8346a55580be6` |
| Bridge در سورس موتور | **PASS کامپایل**؛ Core و Deathmatch ساخته شدند؛ اجرا داخل GTA هنوز نه |
| emitter بومی و Windows named pipe | **PASS**؛ MSVC x86، پیام واقعی، PID/sequence/توکن |
| بسته‌بندی Shell / Installer | **PASS**؛ Electron x64 / NSIS / `--publish never` |
| بررسی معماری PE | **PASS**؛ Shell x64، Engine و emitter x86؛ stub خود NSIS می‌تواند x86 باشد |
| نصب در مسیر دارای فاصله و فارسی | **PASS** روی runner موقت |
| اجرای Shell نصب‌شده و IPC واقعی | **PASS**؛ نسخه صحیح، Idle، فارسی/RTL و ۷ مسیر UI؛ screenshot واقعی ثبت شد |
| Uninstall و حفظ فایل ناشناخته | **PASS** در smoke محدود بالا |
| Hash و completeness | **PASS**؛ metadata Beta صریح، فایل‌ها غیرخالی، گزارش مراحل و checksum |
| تست سرویس‌های Desktop روی runner | **PASS**؛ گام npm test موفق؛ اجرای محلی نهایی 39/39 PASS |
| دانلود مستقل باینری در sandbox | **BLOCKED**؛ میزبان ذخیره‌سازی Actions قابل دسترسی نبود |
| GTA واقعی / Bridge در بازی / اتصال عمومی | **BLOCKED**؛ GTA قانونی روی runner موجود نبود؛ شبیه‌سازی جایگزین نشده |
| Repair واقعی نصب‌شده، upgrade، rollback | **NOT TESTED** روی Windows؛ تست filesystem سرویس Repair قبلاً PASS بوده است |
| Shortcutها و تمام حالت‌های wizard/UAC/قطع برق | **NOT TESTED** به‌صورت acceptance کامل؛ مسیر استاندارد NSIS حفظ شده |
| Hardware ضعیف، FPS و هزینه Bridge در بازی | **NOT TESTED** |

ابزارهای ثبت‌شده runner: **MSVC 14.52.37025** و **Windows SDK 10.0.26100.0**، runner `windows-2025-vs2026`، Node 22.22.3. این‌ها اندازه‌گیری سخت‌افزار کاربر نیستند.

## فایل‌های شواهد داخل artifact

- `artifact-report.json` و `SHA256SUMS.txt`
- `engine-manifest.json`
- `windows-bridge-smoke.json`
- `windows-shell-smoke.json`
- `windows-installer-smoke.json`
- `windows-installed-shell.png` — تصویر Shell واقعاً نصب و اجراشده روی Windows، نه mock UI

لاگ build/package نیز در [artifact عیب‌یابی همان اجرا](https://github.com/TarikhShow/XMP/actions/runs/47631010766/artifacts/15979658997) موجود است.

## خطاهایی که واقعاً رفع شدند

هیچ شکست قبلی حذف یا موفق معرفی نشد:

| Run | نتیجه |
|---|---|
| `47625657825` | FAIL در MSBuild؛ macroهای upstream در header جدید Bridge تداخل داشتند |
| `47627145872` | FAIL؛ annotation خطاها علت دقیق stdio/timing را نشان داد |
| `47628290539` | موتور/Bridge PASS؛ بسته‌بندی FAIL؛ hook خارج workspace builder بود |
| `47629749342` | CANCELLED بعد از بازتولید محلی guard hook، برای جلوگیری از تکرار سورس معیوب |
| `47629817254` | Installer، نصب، اجرای واقعی و uninstall PASS؛ completeness FAIL به‌علت نام کانال metadata |
| `47631010766` | **SUCCESS** پس از کانال Beta صریح و rebuild کامل |

اصلاحات محصول/بیلد: header سازگار با macroهای upstream؛ hook داخل workspace بدون دورزدن guard؛ تست resolver واقعی؛ کانال Beta صریح؛ گزارش خطا/نتیجه و smoke واقعی Shell. هیچ وابستگی ضروری حذف یا security gate خاموش نشد.

## محدودیت‌های باقی‌مانده برای تست کاربر

- ۱۰ finding متوسط زنجیره ابزار بسته‌بندی هنوز باز است؛ صفر High در گیت اجراشده. نسخه عمومی تأییدشده نیست.
- اتصال واقعی بازی، heartbeat/handoff بین GTA و Shell و سازگاری سرور را باید روی GTA قانونی تست کرد.
- نصب آپدیت عمداً غیرفعال است؛ rollback کامل موجود نیست. این artifact روی GitHub Releases منتشر نشده و updater از Actions artifact تغذیه نمی‌شود.
- Repair فعلاً آفلاین/manifest-driven است؛ Windows recovery و upgrade تراکنشی تأیید نشده‌اند.

## سورس تکمیلی، نه تحویل اصلی

[ZIP سورس commit دقیق build](https://codeload.github.com/TarikhShow/XMP/zip/5e631b1664652d0b912f2817e7aa107d3e37013f)

حجم: 3,405,187 بایت. SHA-256:

`cd3091b13300677f69751b5678b10043ee85874188dbdf318e867bbdabe02e62`

نسخه دانلود و checksum این ZIP در `artifacts/XMP-2.1.0-beta.1-source-5e631b1.zip` نگه داشته شده است؛ ZIP قدیمی checkpoint 60288f2 نیز حفظ شد. داده ساختاری تحویل و شواهد API: `docs/beta/evidence/windows/delivery.json` و فایل‌های همان پوشه.

فقط branch مجاز push شد. **هیچ main push، force push، tag، GitHub Release، تغییر visibility یا تنظیمات حساب انجام نشد.** Commit باینری بالا دقیقاً commit اجرای موفق است؛ checkpoint مستندات تحویل ممکن است بعد از آن باشد و باینری دیگری را القا نمی‌کند.
