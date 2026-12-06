# XMP — Product & Architecture Audit

**وضعیت:** Phase 1 تکمیل در حد بررسی سورس، تست‌های موجود و شواهد CI؛ طرح Phase 2 برای اجرا پیشنهاد شده است.

**تاریخ:** 2026-12-05 — **نوع خروجی:** Audit و تصمیم‌نامه؛ نه اعلام تکمیل پلتفرم.

این سند جایگزین جهت‌گیری محدود «لانچر مستقل» در brief قبلی است. XMP باید یک محصول یکپارچه با Launcher، Client، Game Integration و خدمات قابل توسعه باشد. چندپردازشی بودن مجاز است؛ تجربه چند محصول نامرتبط قابل قبول نیست.

در این مرحله کد، تنظیمات بیلد و ریلیز تغییر نکرده‌اند؛ فایل جدیدی ایجاد نشده است. فقط همین سند موجود بازنویسی شده است.

---

## 1. خلاصه تصمیم مهندسی

**امروز یک Desktop Frontend قابل بسته‌بندی همراه یک کلاینت مشتق‌شده از MTA داریم؛ نه یک Multiplayer Platform یکپارچه.**

اشتباه اصلی قبلی این بود که تعویض محیط ورودی و اجرای موتور را پیشرفت کافی برای استقلال محصول در نظر گرفتیم. تفاوت اصلی با مقصد پروژه، کمبود چند صفحه نیست؛ نبودن قرارداد اجرایی میان محیط دسکتاپ و کلاینت بازی است.

تصمیم پیشنهادی:

1. همین ریپو، مسیر بیلد موتور و قابلیت‌های موجود حفظ شوند.
2. Electron فعلاً حفظ شود؛ تعویض فناوری پیش از اندازه‌گیری، مشکل یکپارچگی را حل نمی‌کند.
3. main.cjs از فایل همه‌کاره به Composition Root تبدیل شود؛ سرویس‌های داخلی مسئولیت‌های مستقل بگیرند.
4. مالک وضعیت بازی، جلسات، سلامت نصب و سازگاری، XMP Client باشد؛ نه DOM و نه یک تایمر سه‌ثانیه‌ای.
5. موتور از طریق Bridge نسخه‌دار و محدود، وضعیت واقعی را به محصول گزارش کند.
6. UI داخل بازی و دسکتاپ هر دو در محدوده محصول باشند. لازم نیست renderer یکسان داشته باشند؛ مدل تنظیمات، قراردادها، هویت و گردش کار باید یکسان باشند.
7. هیچ‌کدام از این پیشنهادها تا قبل از پیاده‌سازی و تست، قابلیت موجود محسوب نمی‌شوند.

---

## 2. دامنه بررسی و اعتبار شواهد

### منابع محلی بررسی‌شده

- `launcher/main.cjs`: IPC، اجرای موتور، Favorites، دریافت سرورها، Update.
- `launcher/core.cjs`: اعتبارسنجی host:port و Parser فهرست عمومی v0/v2.
- `launcher/preload.cjs`: API محدود Renderer.
- `launcher/ui/index.html`, `app.js`, `style.css`: صفحات و رفتار فعلی.
- `launcher/package.json`, `package-lock.json`: بسته‌بندی، وابستگی‌ها، نسخه‌ها.
- `launcher/test/core.test.cjs`: کل تست‌های فعلی.
- `scripts/apply-branding.py`, `scripts/desktop-engine.py`: تغییرات موتور.
- هر سه Workflow در `.github/workflows/`، اینستالر قدیمی، README و brief قبلی.

### بررسی‌های اجراشده در این Audit

| بررسی | نتیجه | محدودیت نتیجه |
|---|---|---|
| `npm test --prefix launcher` | 6 تست موفق | ورودی/آدرس و fixture مصنوعی parser؛ نه UI و اتصال زنده |
| `node --check` برای main، preload و app.js | موفق | بررسی syntax؛ نه اجرای Electron |
| `git diff --check` | بدون گزارش خطای whitespace | صحت رفتار را اثبات نمی‌کند |
| GitHub Actions run `47570122069` | success | بیلد موتور، بسته‌بندی دسکتاپ، تست موجود و انتشار موفق بوده‌اند |
| GitHub release `v2.0.0` | وجود ستاپ، blockmap و latest.yml تأیید شد | دریافت و نصب باینری در ویندوز اینجا انجام نشد |
| تطبیق SHA-256 فایل main.cjs محلی و سورس commit ریلیز | برابر | تمام فایل‌ها یا باینری ریلیز به‌صورت مستقل تطبیق داده نشده‌اند |

ریلیز به commit `52a9f708ecd6ff8942cb175d4e2bd5936bb69010` اشاره می‌کند. ستاپ منتشرشده 300,645,300 بایت است؛ این عدد اندازه دانلود است، نه RAM یا فضای نصب.

**یافته کنترل نسخه:** در checkout فعلی، HEAD برابر `6eb46c4` است و `git ls-files` فقط README را نشان می‌دهد؛ پوشه‌های محصول در وضعیت untracked هستند. این وضعیت با تاریخچه موجود در GitHub متفاوت است. فایل‌ها وجود دارند و حذف/بازنشانی نشده‌اند. پیش از توسعه باید baseline همین working tree با ریلیز و تغییرات احتمالی مقایسه و روی همین branch تثبیت شود؛ هیچ reset، تغییر branch یا overwrite کور مجاز نیست.

### مواردی که اجرا یا اثبات نشده‌اند

- اجرای Electron و بازی در ویندوز، نصب تمیز، uninstall و migration از v1.
- اتصال واقعی به سرور، رمز اشتباه، سرور پر، disconnect، timeout و crash.
- fixture ضبط‌شده از پاسخ زنده فهرست عمومی؛ دسترسی این محیط به آن سرویس محدود است.
- آپدیت واقعی بین دو نسخه، دانلود خراب، قطع برق، فایل قفل‌شده، rollback.
- benchmark مصرف CPU/RAM/GPU، FPS بازی، accessibility و آزمون بصری.
- ممیزی کامل امنیت وابستگی‌ها، باینری‌های upstream و تمام اجزای third-party.

بنابراین عبارت «بیلد موفق» در این سند هرگز معادل «بازی موفق اجرا شد» نیست.

---

## 3. دقیقاً چه محصولی داریم؟

```text
Electron Renderer: صفحات فارسی ساده
        ↓ preload / invoke
Electron main.cjs
  ├─ Favorites → preferences.json
  ├─ HTTP fetch → Public Master List → Parser
  ├─ electron-updater → GitHub Releases
  └─ spawn → bundled Multi Theft Auto.exe → موتور و بازی
                         ✕ مسیر برگشت وضعیت به XMP وجود ندارد
```

- Desktop runtime در lockfile: Electron `45.6.1`.
- Updater: `electron-updater 6.8.11`؛ packager: `electron-builder 26.18.0`.
- نسخه دسکتاپ: `2.0.0`؛ موتور از SHA ثابت `1872235d9331ad74ba7f57de49e8346a55580be6` ساخته می‌شود.
- بسته دسکتاپ x64 است، موتور در CI با `win32` بیلد می‌شود. این ترکیب فی‌نفسه خطا نیست، ولی لانچر روی ویندوز 32 بیتی قابل نصب/اجرا فرض نمی‌شود.
- پنجره دسکتاپ، Browser جداگانه Electron دارد؛ موتور هم مسیر CEF خودش را دارد. هزینه تجمعی این دو باید اندازه‌گیری شود، نه حدس زده شود.
- تنها صفحات فعلی: کشف سرورها، Favorites و مرکز برنامه/آپدیت. Dashboard واقعی، مرکز عملکرد، مدیریت بازی و دانلود مستقل نداریم.

### موجودی قابلیت‌ها

| حوزه | واقعاً در سورس موجود است | چه چیزی هنوز نداریم؟ |
|---|---|---|
| هویت و UI | فارسی/RTL ثابت، پالت مشخص، ناوبری سه‌بخشی | زبان انگلیسی، Theme system، تنظیمات پایدار UI، design tokens مشترک با داخل بازی |
| فهرست سرور | fetch واقعیِ پیاده‌شده، timeout، محدودیت حجم، cache یک‌دقیقه‌ای، Parser v0/v2 | تأیید زنده Provider، Provider interface، fallback، cancellation کاربر و freshness واضح |
| اطلاعات سرور | نام/بازیکن/ظرفیت/mode در صورت وجود در پاسخ v2 | ping واقعی، query تک‌سرور، جزئیات کامل، فیلتر و دسته‌بندی |
| نمایش اطلاعات | جست‌وجوی نام/آدرس/mode، نمایش تدریجی 75 ردیف | تعداد بازیکن فقط در شاخه‌ای نمایش داده می‌شود که name موجود باشد؛ Favorites فقط آدرس را نگه می‌دارد |
| Favorites | toggle و نوشتن JSON محلی | تست persistence/خرابی/نوشتن همزمان، schema migration، backup اتمیک |
| اجرای بازی | مسیر ثابت موتور، `spawn` بدون shell، دریافت خطای ایجاد process | مالکیت process tree، تشخیص game ready/connected/exit، جلوگیری واقعی از اجرای تکراری |
| تشخیص نصب | فقط وجود مسیر exe با `fs.access` | DLLها، hash، نسخه فایل، GTA path/version و پیش‌نیازها |
| Update | بررسی GitHub و رویدادهای درصد دانلود، دانلود و نصب به تأیید کاربر | چرخه تست‌شده، rollback، channel selector، مدیریت lock بازی و نسخه مستقل Client |
| Download Manager | یک دانلود از مسیر Updater | صف عمومی، سرعت در UI، pause/resume قراردادی، مدیریت cache و محتوای ناقص |
| Installer دسکتاپ | NSIS تولیدشده با electron-builder، انتخاب مسیر، اجزای استاندارد نصب/حذف | repair اختصاصی، نصب تراکنشی محصول، انتخاب اجزای آگاه به موتور و health validation |
| Game Integration | ارسال URI به exe و patch محدود موتور | Bridge دوطرفه، session identity، وضعیت واقعی و تنظیمات مشترک |
| Performance | CSS reduced-motion وابسته به تنظیم OS | پروفایل Lite/Balanced/Premium، مانیتورینگ، بودجه و اندازه‌گیری منابع |
| Social | هیچ Backend جعلی وجود ندارد | قرارداد قابلیت‌ها، پروفایل/دوستان/دعوت واقعی؛ فعلاً نباید آنلاین نمایش داده شوند |

دکمه‌های فعلی handler دارند، اما وجود handler اثبات موفقیت end-to-end نیست. خود `state` بازی را گزارش نمی‌کند؛ تنها نسخه، Favorites، Update و وجود exe را برمی‌گرداند.

---

## 4. مشکلات و ریسک‌ها، به‌ترتیب اهمیت

### P0 — پیش از توسعه گسترده یا ادعای نسخه پایدار

**A. نبود lifecycle واقعی Client**

در `main.cjs` از `spawn(... detached:true)` و `child.unref()` استفاده شده و پاسخ موفق در رویداد spawn داده می‌شود. این فقط ایجاد process را ثابت می‌کند. وضعیت busy بعد از سه ثانیه آزاد می‌شود، حتی اگر بازی هنوز باز باشد. exit، crash، اتصال و process handoff موتور رصد نمی‌شوند.

**B. نصب امن آپدیت در حضور بازی اثبات نشده است**

پیش از `quitAndInstall` تنها هشدار متنی داریم؛ process بازی و قفل فایل‌ها بررسی نمی‌شوند. پیام «بازی را ببند» جای lock و هماهنگی واقعی را نمی‌گیرد. Staging، health check و rollback اختصاصی در کد محصول وجود ندارند. سازوکارهای داخلی کتابخانه باید جداگانه تست شوند؛ استفاده از کتابخانه به معنی تضمین ما نیست.

**C. سلامت نصب با وجود exe اشتباه گرفته شده است**

یک فایل هم‌نامِ موجود می‌تواند نصب ناقص یا خراب را پنهان کند. manifest قابل اعتماد، بررسی فایل‌های حیاتی، معماری، مسیر و نسخه لازم است. پیش از اجرای باینری باید زنجیره اعتماد و سیاست اعتبارسنجی مشخص باشد.

**D. baseline کنترل نسخه قابل اتکا در checkout فعلی ثبت نیست**

توسعه قبل از تطبیق سورس محلی/ریلیز خطر از دست‌رفتن traceability دارد. این موضوع را با پاک‌کردن فایل‌های untracked حل نمی‌کنیم.

### P1 — یکپارچگی، پایداری و امنیت محصول

- main.cjs هم‌زمان سرویس سرور، تنظیمات، lifecycle و updater است؛ تغییر هرکدام بقیه را در معرض regression قرار می‌دهد.
- تنها روش ذخیره تنظیمات `writeFile` مستقیم است؛ خرابی JSON هنگام startup بی‌صدا نادیده گرفته می‌شود. schema، migration، صف نوشتن و atomic replace نداریم.
- Address validator فقط IPv4/hostname:port را هدف گرفته؛ IPv6 و نیازهای واقعی پروتکل باید صریح تعیین شوند.
- Parser محدود به بخشی از metadata v2 است. تست‌های فعلی synthetic هستند و قابلیت نسخه‌های ناشناخته/فهرست خالی/داده ناقص باید با fixture مستقل پوشش داده شود.
- بعد از شکست refresh ممکن است داده قبلی باقی بماند، اما stale بودن آن به‌صورت ساختاری نمایش داده نمی‌شود.
- تنظیمات، زبان و تم به DOM/CSS گره خورده‌اند؛ مدل مرکزی ندارند.
- نسخه Launcher و نسخه/قابلیت‌های Client به‌صورت مستقل مدل نشده‌اند؛ startup handshake هم نداریم.
- patch موتور مسیر updater/sidegrade/repair upstream را مسدود می‌کند، ولی XMP هنوز repair یا سیاست سازگاری جایگزین ندارد. این patch نیازمند آزمون رفتاری است؛ صرف compile موفق کافی نیست.
- news/diagnostics upstream با این patch حذف نشده‌اند. استقلال برند به معنی استقلال ترافیک و حریم خصوصی نیست؛ مقصدها و سیاست ارسال باید inventory شوند.
- دو مسیر انتشار legacy و desktop داریم؛ legacy روی main و تگ‌های v* هم فعال است. خطر تداخل tag/release/feed و ساخت دو محصول با معنای نسخه متفاوت باید رفع شود، بدون حذف عجولانه نسخه قدیمی.
- عنوان ریلیز Preview است ولی در دستور انتشار `--prerelease` نیست. جداسازی Stable/Beta هنوز عملیاتی نیست.
- CI مستقیم پس از build و unit test منتشر می‌کند؛ Windows runtime gate، QA approval، تست ارتقا و ماتریس سیستم‌های پشتیبانی‌شده ندارد.
- upstream SHA ثابت و npm lockfile نقاط مثبت‌اند؛ اما actions با tag، Pillow بدون pin و دانلود SDK/داده بدون manifest محصول، بازتولیدپذیری کامل را تضمین نمی‌کنند.
- امضای تجاری پیکربندی نشده است. Hash تمامیت فایل را می‌سنجد؛ هویت ناشر و اصالت metadata به اعتماد جداگانه نیاز دارند.
- CSP، sandbox، context isolation، منع navigation/window و `shell:false` نقاط قوت فعلی هستند و باید حفظ شوند. با این حال IPC schema/rate limit و تست مرز اعتماد کامل نداریم.

### P2 — نگهداری و تجربه کاربری

- کد UI و CSS بسیار فشرده است؛ مرور، تست و تغییر امن دشوار می‌شود.
- polling هر 1.5 ثانیه حتی وقتی کار مفیدی وجود ندارد ادامه دارد و state هم file access انجام می‌دهد. کنترل visibility و event subscription نداریم.
- بارگذاری تدریجی DOM داریم، اما virtualized list واقعی نیست؛ با «نمایش بیشتر» هزینه DOM رشد می‌کند.
- حداقل عرض پنجره 940px است؛ مقیاس نمایش، رزولوشن پایین و دسترس‌پذیری هنوز تست نشده‌اند.
- Notifications، گزارش خطای ساختاریافته، Diagnostics Export و telemetry policy محصول وجود ندارند.

### نکته جداگانه درباره Installer قدیمی

`installer/xmp-installer.nsi` در مسیر بسته‌بندی v2 دسکتاپ استفاده نمی‌شود؛ مشکلاتش را نباید به NSIS تولیدشده electron-builder نسبت داد.

با این حال برای نگهداری legacy باید بررسی شود: `RMDir /r $INSTDIR`، حذف ثابت `$PROGRAMFILES\XMP` و حذف بدون بررسی مالکیتِ کلید protocol می‌توانند با فایل‌های کاربر یا نصب دیگر تداخل کنند. مدیریت ownership و حفظ داده باید قبل از migration/repair طراحی شود.

---

## 5. بررسی محصولات مرجع؛ نتیجه معماری، نه کپی ظاهر

### MTA

در سورس pinned، `Client/` شامل core، loader، game_sa، multiplayer_sa، gui، mods و cefweb است. Server Browser و وضعیت اتصال در core به رفتار واقعی بازی وصل‌اند. `CCore::SetConnected` و چرخه اجرای `CClientGame` از نقاط بررسی‌شده‌اند. در CClientGame حتی رویداد readiness به ترکیب game-loaded و connected وابسته است؛ یک Boolean زودهنگام برای اثبات ورود کامل کافی نیست.

**درس برای XMP:** وضعیت و سرویس‌های محصول باید به هسته کلاینت متصل باشند، نه صرفاً launch یک exe.

### FiveM

README و ساختار `citizenfx/fivem/code/components` بررسی شد: جداسازی game IPC، game integration، شبکه، resource runtime، scripting و NUI در سورس دیده می‌شود.

**درس برای XMP:** چند فناوری و چند process با محصول یکپارچه منافات ندارند؛ قراردادهای lifecycle، resource ownership و UI integration تعیین‌کننده‌اند. بررسی حاضر source-level است، نه ارزیابی عملی UX FiveM. سورس یا assetها بدون بررسی مجوز به XMP منتقل نمی‌شوند.

### VMP

نام VMP به‌تنهایی برای شناسایی قطعی محصول/ریپوی مرجع کافی نیست. لینک رسمی لازم است؛ فعلاً هیچ ادعای فنی یا مقایسه تأییدنشده‌ای درباره آن وارد معماری نشده است. این ابهام مانع شروع مراحل پایه XMP نیست.

**محدودیت مهم استقلال:** تعویض Server Directory Provider، وابستگی به پروتکل شبکه و engine runtime را حذف نمی‌کند. API حساب کاربری، فهرست سرورها، محتوای محصول و game protocol باید مرزهای متفاوت داشته باشند. هدف تبدیل‌شدن به بازی/موتور مستقل، برنامه بلندمدت جدا با ارزیابی فنی و حقوقی است؛ از طریق rebrand به دست نمی‌آید.

---

## 6. معماری هدف: یک محصول، مسئولیت‌های مشخص

این بخش طرح پیشنهادی است؛ هیچ‌یک از ماژول‌های زیر صرفاً با درج در نمودار پیاده‌سازی‌شده محسوب نمی‌شود.

```text
                    XMP Product Shell / Design System
                       Desktop UI + In-game UI
                                  │
                         Versioned Product API
                                  │
                         XMP Client Coordinator
         ┌────────────┬────────────┼────────────┬─────────────┐
      Sessions     Game          Servers    Performance  Notifications
                   Integration      │
                       │         Provider interface
             Versioned local Bridge  ├─ Public MTA directory (now)
                       │             └─ XMP API (later)
               Bundled engine

       Content Manager ←→ Download jobs ←→ Update Coordinator
                 │                              │
         Manifest / Hash / Cache      GitHub provider → future provider
                 └──────── Staged install / repair / rollback ───────┘
```

### مسئولیت ماژول‌ها

| جزء | مالکیت و قرارداد |
|---|---|
| Launcher / Product Shell | نمایش Dashboard و جریان کار؛ بدون تصمیم‌گیری مستقیم درباره اجرای باینری یا نصب |
| Client Coordinator | session ID، state machine، launch exclusivity، اتصال/خروج/crash و اعلان‌های واقعی |
| Game Integration | engine adapter، کنترل و تشخیص process handoff، GTA discovery، سازگاری و bridge |
| Server System | مدل نرمال ServerRecord، freshness، filtering، provider، query محدود و cancellation |
| Performance Engine | سیاست UI/runtime؛ تنظیمات گرافیکی موتور فقط از API معتبر engine adapter |
| Content Manager | بسته‌های مجاز، inventory، manifest، dependency/compatibility، hash، cache و repair |
| Update System | channel، metadata، نسخه‌های Shell/Client/Content، staging و هماهنگی نصب |
| Installer | bootstrap، پیش‌نیاز، ownership فایل، نصب/حذف/repair و مهاجرت قابل بازیابی |
| Social Foundation | قراردادهای Profile/Friends/Presence/Invites/Stats و capability flags؛ بدون آنلاین‌نمایی ساختگی |

### چه فناوری‌هایی حفظ می‌شوند؟

- Electron، vanilla UI، Node service layer و C++ موتور فعلاً حفظ شوند.
- افزودن framework UI، دیتابیس، Rust/Tauri یا سرویس ویندوز در این مرحله ضرورت اثبات‌شده ندارد.
- JSON نسخه‌دار و اتمیک برای تنظیمات محدود کافی است؛ در صورت رشد واقعی history/jobs، datastore تراکنشی بررسی شود.
- Win32 named pipe گزینه اولیه bridge است؛ DLL injection یا API آزاد برای JavaScript سرورها راه‌حل این محصول نیست.
- جابه‌جایی Shell به فناوری سبک‌تر تنها پس از benchmark و اگر بودجه Lite با اصلاحات فعلی قابل دستیابی نبود، با ADR و prototype انجام شود؛ پروژه موازی دائمی ایجاد نشود.

---

## 7. چگونه Launcher و Client واقعاً یکپارچه شوند؟

### state machine پیشنهادی

```text
Idle → Validating → Launching → EngineReady → Connecting → Connected
                   │              │             │           │
                   └── Failed ────┴─────────────┴───────────┘
Connected → Disconnected → EngineReady
هر وضعیت فعال → Stopping → Exited
قطع bridge → Unknown/Recovering، نه Connected یا Exited حدسی
```

«EngineReady» باید معنای readiness خود موتور را داشته باشد؛ با «اتصال به سرور» و «بارگذاری کامل محیط بازی» یکسان نیست. برای loading resources/game-world-ready رویداد مستقل تعریف شود.

### قرارداد Bridge

- handshake شامل protocolVersion، clientVersion، engine SHA، sessionId و capability list.
- رویدادهای allowlisted مانند engineReady، connecting، connected، resourcesLoading، worldReady، disconnected، stopping و startupFailed.
- commandهای محدود و نسخه‌دار برای connect/disconnect، بازکردن Settings معتبر و درخواست snapshot وضعیت.
- correlation ID، timeout، deduplication، حداکثر اندازه پیام، validation و صف اجرای engine روی thread مناسب.
- named pipe با ACL کاربر جاری و شناسه تصادفی per-launch؛ peer/session بررسی شود. این طراحی محافظت مطلق در برابر بدافزار هم‌سطح کاربر نیست.
- هیچ shell، اجرای مسیر دلخواه، خواندن آزاد فایل یا API privileged در اختیار HTML سرورها و resourceهای نامطمئن قرار نگیرد.
- token، password و اطلاعات حساس در URL log، history یا diagnostics ذخیره نشوند.
- پس از restart محیط دسکتاپ، attach مجدد یا نمایش صریح «وضعیت نامشخص»؛ عدم اجرای دوباره بازی از روی حدس.

### تجربه یکپارچه

یک تنظیمات و یک مدل session؛ دیالوگ‌های خطا با کد قابل پیگیری؛ تمرکز پنجره و minimize/resume هماهنگ؛ پنل داخل بازی برای تنظیمات و وضعیت واقعی؛ بازگشت به Shell پس از خروج. لازم نیست همان WebView دسکتاپ در بازی embed شود؛ دو Browser سنگینِ دائماً فعال انتخاب پیش‌فرض نیست.

UI داخل بازی بخشی از همین roadmap است. در مرحله نخست منوی ورود، تنظیمات محلی و disconnect flow اولویت دارند. HUD و gameplay اختصاصی سرورها بدون قرارداد و اختیار سرور جایگزین نمی‌شوند. قابلیت‌های client-side نباید سازگاری یا سیاست امنیتی سرور را دور بزنند.

---

## 8. قابلیت‌های قابل ساخت همین حالا، بدون Backend اختصاصی

| قابلیت | پیاده‌سازی واقعی و محدودیت |
|---|---|
| Dashboard | وضعیت engine از bridge، نسخه‌ها، Quick Launch، Favorites و History محلی |
| Session History | ثبت attempt جدا از connected؛ مدت واقعی جلسه فقط با event معتبر؛ crash با نشانه و وضعیت اطمینان |
| Server Details/Filters | مدل نرمال و query پشتیبانی‌شده؛ ping درخواست on-demand با concurrency/timeout محدود؛ حالت Unsupported یا Unavailable صریح |
| Game Diagnostics | مسیر GTA با انتخاب کاربر/روش معتبر، فایل‌های الزامی، معماری و hash/version شناخته‌شده؛ Unknown را Compatible اعلام نکنیم |
| Personalization | i18n فارسی/انگلیسی، RTL/LTR، تم و accent محدود، motion/sound واقعی، reset و persistence |
| Performance Center | پروفایل‌ها با اثر واقعی، sampling منابع و رفتار پس‌زمینه کنترل‌شده |
| Download/Cache | job state پایدار، bytes/total/speed واقعی، partial files و اعتبارسنجی قبل از promotion |
| Screenshot Manager | انتخاب یا کشف مسیر معتبر، thumbnail تنبل، بازکردن محل؛ حذف با تأیید؛ بدون نسبت‌دادن ساختگی screenshot به session |
| Game Profiles | ابتدا ترجیحات محلی/محصول برای هر سرور؛ تنظیم engine تنها بعد از adapter معتبر، backup و قابلیت restore |
| Safe Mode | ابتدا Shell بدون جلوه/افزونه اختیاری؛ reset تنظیمات engine تنها با مکانیزم معتبر و نسخه پشتیبان |
| Diagnostics Export | گزارش redactشده با preview و انتخاب کاربر؛ هیچ upload خودکار لازم نیست |
| News/Announcements | خواندن اطلاعیه نسخه از GitHub به‌صورت متن امن، با زمان و منبع؛ feed اختصاصی اختیاری بعداً |
| Notifications | رویدادهای محلی واقعی: دانلود، update، failure و پایان اعتبارسنجی؛ نه دعوت/دوست جعلی |
| Content Foundation | inventory و repair فایل‌های توزیع XMP؛ content اجرایی arbitrary یا mod ناسازگار نصب نشود |

Profile محلی را می‌توان ساخت، اما «حساب آنلاین»، Friends، cross-device Presence، دعوت شبکه‌ای و آمار معتبر بین سرورها بدون Backend/همکاری سرور ارائه نمی‌شوند. این بخش‌ها با capability negotiation در آینده فعال می‌شوند، نه placeholder تعاملی بی‌عمل.

---

## 9. Performance و Low-End: برنامه عملی

### وضعیت فعلی

هیچ اندازه‌گیری معتبر CPU/RAM/FPS نداریم. مقدار مصرف یا افزایش FPS اعلام نمی‌شود. CSS فعلی blur سنگین ندارد؛ صرف افزودن گزینه «Blur Off» بدون مصرف‌کننده واقعی ارزش نیست. Hardware acceleration تنظیم قابل restart است، نه تیک ظاهری برای افزایش FPS.

### پروفایل‌ها

| رفتار | Lite | Balanced | Premium |
|---|---|---|---|
| حرکت UI | خاموش/حداقل | کوتاه و کم‌تعداد | کامل‌تر اما محدود |
| Background effects | خاموش | static/سبک | محدود و قابل خاموش‌شدن |
| Blur/Shadow | blur خاموش، shadow حداقل | در صورت بودجه | فقط در سطوح محدود |
| تصاویر | thumbnail کوچک و lazy | متعادل | کیفیت بالاتر فقط در assetهای واقعی |
| فعالیت هنگام بازی | توقف refresh و محتوای غیرضروری | throttle | همان محدودیت‌های ایمنی |
| فعالیت هنگام hidden | event-driven، sampling حداقل | throttle | بدون کار بی‌دلیل |
| cache | سقف کوچک قابل تنظیم | سقف متوسط | بزرگ‌تر با سقف مشخص |

تمام گزینه‌های مهم manual override و reset دارند؛ انتخاب خودکار تنها با توضیح و امکان تغییر. پروفایل UI هرگز معادل تغییر گرافیک GTA نیست.

### اقدامات با اولویت

1. حذف polling بی‌دلیل و جایگزینی push events؛ کاهش کار هنگام minimize و gameplay.
2. virtualized list، debounce جست‌وجو و cache داده نرمال با سقف حجم و TTL.
3. lazy-load صفحات و تصاویر، آزادسازی thumbnailها و subscriptions؛ نه memory cleaner نمایشی.
4. عدم استفاده از پردازش دایمی screenshot، ویدئو پس‌زمینه یا refresh خودکار بدون نیاز.
5. pause/suspend renderer دسکتاپ بعد از handoff، فقط پس از تست بازگشت و حفظ update/download state؛ process حیاتی کلاینت متوقف نشود.
6. اندازه‌گیری جداگانه Shell، engine و مجموع process tree؛ جمع ساده RSS می‌تواند حافظه اشتراکی را دوباره بشمارد.
7. Hardware acceleration با تغییر قبل از ready و restart تأییدشده؛ A/B واقعی، بدون وعده برتری همیشگی حالت خاموش.

### معیار سنجش پیشنهادی، نه نتیجه تست

ماتریس اولیه: ویندوز 64 بیتیِ مورد پشتیبانی runtime، دستگاه کم‌مصرف 4GB/گرافیک مجتمع، دستگاه میانی 8GB و دستگاه قوی‌تر؛ مدل CPU/GPU، دیسک، رزولوشن و نسخه OS دقیق ثبت شود. انتخاب نهایی حداقل OS بعد از بررسی پشتیبانی Electron و آزمون واقعی است.

اندازه‌گیری: startup سرد/گرم، CPU idle ده‌دقیقه‌ای، RAM working/private set، GPU، پاسخ جست‌وجوی فهرست بزرگ، p95 latency، بازگشت از بازی و FPS بازی با/بدون Shell در سناریوی یکسان. بودجه عددی نهایی پس از baseline تعیین و پیش از عرضه Lite تصویب می‌شود؛ تا آن زمان برچسب «تضمین مناسب سیستم ضعیف» نداریم.

---

## 10. Download، Content و Update ایمن

### Download job

قرارداد: شناسه، purpose، منبع مجاز، اندازه مورد انتظار، hash، bytesReceived، سرعت میانگین، retry و state پایدار. فقط progress با total معتبر نمایش درصد دارد؛ در نبود total، indeterminate نشان داده می‌شود.

Pause/Resume فقط وقتی adapter واقعاً پشتیبانی کند. Resume HTTP نیازمند Range و بررسی ETag/Last-Modified/Content-Range است؛ در صورت تغییر منبع یا پاسخ کامل به Range، فایل partial نباید کورکورانه append شود. قابلیت updater و content downloader یکسان فرض نشود.

فایل‌ها در staging غیرقابل اجرا دریافت شوند؛ بعد از اندازه/hash و سیاست اصالت metadata، به محل نصب منتقل شوند. hash فایل کافی نیست اگر خود manifest از منبع نامطمئن آمده باشد. پاکسازی cache سقف‌دار است و هرگز نسخه فعال، rollback معتبر یا دانلود در حال استفاده را حذف نمی‌کند.

### Update orchestration

- Provider GitHub پشت interface بماند؛ migration به API آینده نباید مدل UI و jobها را عوض کند.
- نسخه Shell، Client، content و نسخه Bridge جدا و در manifest محصول ثبت شوند؛ در ابتدا انتشار اتمیک bundle قابل قبول است.
- Stable/Beta واقعی با semver، metadata و انتخاب صریح؛ downgrade فقط با سیاست و migration داده.
- دانلود → validation → staging → بررسی بازی/فایل‌های در استفاده → switch → startup health check → commit.
- health check نصب، آمادگی local engine/bridge است؛ شکست اینترنت یا سرور پر دلیل rollback باینری سالم نیست.
- نسخه قبلی تا commit نگه داشته شود؛ recovery helper و journal بیرون از فایل‌های در حال جایگزینی طراحی و روی ویندوز تست شوند.
- metadata و بسته باید سیاست اعتماد/امضا داشته باشند؛ code signing و حفاظت حساب انتشار در برنامه release engineering قرار گیرد.
- هیچ ادعای rollback صرفاً به‌دلیل استفاده از NSIS یا electron-updater پذیرفته نیست.

---

## 11. تصمیم Installer

### ارزیابی ابزار

- **electron-builder + NSIS موجود:** هم‌راستا با Electron و updater فعلی؛ مناسب ادامه ارزیابی، به‌جای شروع پروژه installer موازی.
- **WiX/Burn:** گزینه بررسی در صورت نیاز اثبات‌شده به prerequisites و repair/upgrade سازمان‌یافته؛ هزینه نگهداری و اتصال به updater بیشتر است.
- **MSIX:** هویت و نصب مدیریت‌شده دارد، ولی محدودیت مسیر/اجرا و سازگاری موتور/بازی باید در prototype بررسی شود؛ انتخاب پیش‌فرض بدون آزمون نیست.

**تصمیم فعلی:** حفظ toolchain موجود، ولی طراحی دوباره قرارداد نصب و custom hooks محصول. اگر recovery لازم با آن قابل اثبات نبود، ADR انتخاب ابزار صادر شود. خود NSIS مشکل اصلی نیست؛ تغییر نام Wizard هم کافی نیست.

### معیار پذیرش Installer جدید

- Welcome و هویت XMP، انتخاب مسیر و اجزای معنادار؛ GTA همراه بسته توزیع نمی‌شود.
- بررسی Windows/architecture/runtime، فضای payload + staging + rollback، مسیرهای غیرمجاز و دسترسی لازم.
- health manifest و validation فایل‌های ضروری؛ progress مبتنی بر عملیات واقعی.
- جلوگیری از دو نصب/آپدیت همزمان؛ تشخیص engine فعال، cancel قابل بازیابی و حفظ نسخه سالم قبلی.
- repair از manifest و بسته معتبر؛ فایل ناشناس حذف نشود.
- migration از v1/v2، حفظ config/history و عدم تصاحب یا حذف protocol برنامه دیگر بدون سیاست ownership.
- uninstall اختصاصی با انتخاب حفظ داده؛ بدون حذف بازگشتی مسیر عمومی یا پوشه بازی.
- آزمون مسیر فارسی/فاصله، کاربر محدود، کمبود فضا، فایل قفل‌شده، reboot و قطع نصب.

---

## 12. قابلیت‌های اختصاصی پیشنهادی با ارزش روشن

| قابلیت | ارزش | وابستگی |
|---|---|---|
| Quick Launch / Recent Sessions | برگشت سریع به بازی با تاریخچه قابل اعتماد | session events، نه فقط ثبت کلیک |
| Smart Diagnostics | توضیح مشکل و اقدام مشخص به‌جای نصب مجدد کور | manifest، GTA/engine adapter |
| Known-Good Recovery | بازیابی نسخه سالم پس از update ناموفق | transactional install و health check |
| Offline Library | مشاهده Favorites، History، Screenshots و تنظیمات بدون اینترنت | ذخیره محلی؛ اتصال آنلاین جعل نشود |
| Per-server Compatibility Card | توضیح version/password/full/unavailable با زمان مشاهده | داده واقعی Provider/query/engine |
| Privacy & Connection Ledger | مشخص‌بودن مقصد تماس شبکه، crash reports و consent | inventory ترافیک، redaction |
| Session-linked Support Bundle | عیب‌یابی قابل تکرار بدون ارسال رمز و شناسه حساس | correlation IDs، preview/export |
| Server Profile Restore | بازگشت امن از تنظیمات اختصاصی یک سرور | engine settings adapter و snapshot معتبر |
| Accessibility Pack | RTL/LTR صحیح، keyboard navigation، کنتراست و text scaling | design system و تست واقعی |

Session History، Screenshot Manager و local Resource Monitor را می‌توان زود ساخت؛ آمار authoritative بازیکن و social آنلاین نیازمند Backend واقعی‌اند. Content Management نباید نصب mod ناسازگار یا ابزار دورزدن سیاست سرور را به نام قابلیت اختصاصی ارائه کند.

---

## 13. نقشه راه فنی و معیار خروج هر مرحله

مراحل اسمی حفظ شده‌اند؛ قابلیت‌های تکراری UI پیش از قراردادهای فنی تثبیت نمی‌شوند. در هر مرحله فقط subset یکپارچه و قابل آزمون تحویل می‌شود.

| Phase | خروجی قابل بررسی | معیار خروج |
|---|---|---|
| 1 — Audit | همین سند، موجودی و ریسک‌ها | شواهد اجراشده/نشده مشخص؛ بدون تغییر کد |
| 2 — Architecture & Roadmap | قرارداد Client/Bridge/Provider، state machine، ماتریس سازگاری، threat model و ADR | نگاشت هر نیاز به مالک/وابستگی/تست؛ قابلیت فرضی با موجود قاطی نشود |
| 3 — Correction | تثبیت baseline روی همین branch؛ ماژول‌بندی سرویس‌ها، خطا/ذخیره‌سازی نسخه‌دار، تفکیک legacy و release gates | تست regression قابلیت‌های موجود؛ بدون feature loss یا انتشار خودکار ناخواسته |
| 4 — Design System | tokens، UI primitives، i18n، دسترس‌پذیری و skeleton معنادار صفحات | صفحه بی‌قابلیت/دکمه بی‌عمل نمایش داده نشود؛ RTL/LTR و scale آزموده شوند |
| 5 — Launcher & Client | Coordinator، sessions، مالکیت process tree و event API | launch تکراری، exit، crash و Shell restart قابل تشخیص؛ spawn با ready اشتباه نشود |
| 6 — Game Integration | bridge C++، game readiness، اتصال/قطع و تنظیمات معتبر، اولین flow اختصاصی داخل بازی | تست واقعی روی ویندوز، mismatch protocol، قطع bridge، password/timeout؛ UI داخل بازی در محصول ادغام شود |
| 7 — Server System | Provider عمومی پشت interface، جزئیات، filter، history، query محدود و Quick Launch | fixture واقعی، اختلال/داده قدیمی، Provider replacement test؛ بدون ping حدسی |
| 8 — Performance/Personalization | Lite/Balanced/Premium، overrides، Resource Monitor، reset و زبان‌ها | benchmark ثبت‌شده روی ماتریس سخت‌افزار؛ اثر واقعی هر گزینه مشخص |
| 9 — Downloads/Content/Update | jobها، validation، cache، staging، stable/beta و recovery | دو نسخه واقعی، فایل خراب، Range unsupported، قطع ارتباط و update حین بازی آزموده شوند |
| 10 — Installer | جریان نصب/repair/migration آگاه از وضعیت محصول | VM تمیز و نسخه قبلی، فضای کم، مسیر فارسی، فایل قفل‌شده، cancel و uninstall بدون آسیب |
| 11 — Testing/Optimization | unit، integration، UI/E2E و fault injection؛ regression/performance/security gates | تمام blockerها بسته، ریسک باقی‌مانده مستند، تست اجرا‌نشده با برچسب روشن |
| 12 — Windows Release | candidate، checksum/metadata/source manifest، release notes و feed صحیح | QA ویندوز، ارتقا/بازیابی اثبات‌شده و تأیید انتشار؛ build به‌تنهایی کافی نیست |

### اولویت اجرایی بعدی

1. تطبیق baseline محلی و ریلیز، بدون دست‌کاری یا حذف تغییرات موجود.
2. قراردادها و state machine؛ سپس refactor کوچک با حفظ رفتار موجود.
3. یک vertical slice واقعی: انتخاب سرور → preflight → engine handshake → اتصال واقعی → disconnect → ثبت History و بازگشت UI.
4. به‌موازات این مسیر، پایه i18n/Performance و سنجش منابع؛ نه چند صفحه مستقل بدون integration.
5. قبل از ریلیز پایدار بعدی، بستن P0های update/install و اجرای Windows acceptance.

در این Audit هیچ Phase توسعه‌ای به‌اشتباه «انجام‌شده» علامت نخورده و ریلیز تازه‌ای ساخته نشده است. ادامه کار از Phase 2 و اصلاح کنترل‌شده Phase 3 است، نه شروع مجدد یک لانچر یا پروژه موازی.

---

## 14. منابع قابل بازبینی

- سورس فعلی همین working tree: مسیرهای بخش 2.
- [ریلیز XMP v2.0.0](https://github.com/TarikhShow/XMP/releases/tag/v2.0.0)
- [بیلد موفق ثبت‌شده](https://github.com/TarikhShow/XMP/actions/runs/47570122069)
- [سورس commit ریلیز](https://github.com/TarikhShow/XMP/tree/52a9f708ecd6ff8942cb175d4e2bd5936bb69010)
- [ساختار Client موتور pinned](https://github.com/multitheftauto/mtasa-blue/tree/1872235d9331ad74ba7f57de49e8346a55580be6/Client)
- [Parser مرجع](https://github.com/multitheftauto/mtasa-blue/blob/1872235d9331ad74ba7f57de49e8346a55580be6/Client/core/ServerBrowser/CServerBrowser.RemoteMasterServer.cpp)
- [CCore و وضعیت اتصال](https://github.com/multitheftauto/mtasa-blue/blob/1872235d9331ad74ba7f57de49e8346a55580be6/Client/core/CCore.cpp)
- [CClientGame و readiness/connection](https://github.com/multitheftauto/mtasa-blue/blob/1872235d9331ad74ba7f57de49e8346a55580be6/Client/mods/deathmatch/logic/CClientGame.cpp)
- [FiveM README و محدودیت‌های مجوز](https://github.com/citizenfx/fivem/blob/master/README.md)
- [FiveM components](https://github.com/citizenfx/fivem/tree/master/code/components)

**جمع‌بندی:** کد موجود نقطه شروع قابل استفاده است، ولی هنوز integration محصول نیست. مسیر درست، حفظ سرمایه فعلی و ساخت Client Coordinator، Bridge، قراردادهای قابل جایگزینی و نصب/آپدیت قابل بازیابی است؛ هویت مستقل از همین یکپارچگی و کیفیت به دست می‌آید، نه فقط نام exe یا ظاهر جدید.
