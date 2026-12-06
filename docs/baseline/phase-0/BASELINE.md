# XMP Beta — Phase 0 Baseline

**تاریخ ثبت:** 2026-12-05
**وضعیت:** snapshot و شواهد مرحله صفر؛ منتظر تأیید کاربر پیش از مرحله اول.
**اعتبار:** baseline سورس و مستندات، نه نسخه اثبات‌شده سالم در اجرای بازی.

## 1. دامنه و خط قرمز این مرحله

فقط وضعیت موجود بررسی و ثبت شد. هیچ رفتار برنامه، UI، موتور، Installer، Updater، dependency یا Workflow تغییر نکرد. هیچ فایل اولیه حذف، جابه‌جا یا بازنویسی نشد؛ به‌ویژه سند Audit تأییدشده حفظ شد. فایل‌های جدید این مرحله صرفاً گزارش و شواهد baseline در همین پوشه‌اند.

بیلد جدید، نصب وابستگی، اجرای اسکریپت‌های patch/assets، انتشار، push یا پیاده‌سازی مرحله اول انجام نشد. فایل‌های executable ریلیز دانلود یا اجرا نشدند.

## 2. هویت baseline و وضعیت اولیه Git

| مورد | مقدار ثبت‌شده |
|---|---|
| Repository | `TarikhShow/XMP` |
| Branch جاری و ثابت | `arena/9b9dce2f-xmp` |
| HEAD محلی پیش از ثبت | `6eb46c4a0d54fcf4b0dc783ba560d52d7d51bd8c` |
| HEAD branch روی origin هنگام بررسی | `52a9f708ecd6ff8942cb175d4e2bd5936bb69010` |
| سورس ریلیز قبلی | همان commit بالا، tag برابر `v2.0.0` |
| رابطه اولیه تاریخچه | remote ده commit جلوتر از HEAD محلی؛ HEAD محلی جد مشترک/ancestor آن است |
| فایل‌های tracked در شروع | فقط `README.md`، با تغییر محلی |
| فایل‌های untracked غیرignored در شروع | 37 فایل |
| فایل‌های ignored گزارش‌شده | صفر؛ این به معنی نصب بودن dependencies یا وجود build outputs نیست |
| کل فایل‌های اولیه | 38 فایل، 3,015,185 بایت |

وضعیت کامل قبل از عملیات در `inventory.json` ذخیره شده است. هیچ stash، reset، checkout، تعویض branch یا force push برای رفع تفاوت تاریخچه استفاده نمی‌شود.

### روش ثبت نقطه بازگشت

برای حفظ هم‌زمان working tree و تاریخچه منتشرشده، فقط branch جاری از origin fetch شد؛ fetch فایل‌های کاری را تغییر نمی‌دهد. parent نقطه بازگشت باید commit تأییدشده remote یعنی `52a9f70…` باشد و tree آن دقیقاً snapshot بررسی‌شده به‌اضافه شواهد این پوشه باشد.

ثبت checkpoint با Git tree/commit و به‌روزرسانی شرطی ref همان branch انجام می‌شود؛ نه reset فایل‌ها یا بازنویسی remote. پیش از حرکت ref، ancestor بودن HEAD اولیه و ثابت‌بودن parent بررسی می‌شود. این روش تاریخچه قبلی GitHub را حفظ می‌کند و از ایجاد divergence غیرضروری جلوگیری می‌کند.

**پیام checkpoint:** `chore: preserve approved XMP pre-beta baseline (phase 0)`

شناسه نهایی commit در گزارش تحویل مرحله اعلام می‌شود؛ برای جلوگیری از خودارجاعی، hash کامیتی که همین سند را شامل می‌شود در متن خودش درج نمی‌شود. checkpoint فقط محلی است؛ remote و tag ریلیز تغییری نمی‌کنند.

## 3. موجودی حفظ‌شده

| بخش | محتوا |
|---|---|
| `launcher/` | Shell موجود، main/preload/core، UI، تست‌ها، package و lockfile |
| `scripts/` | برندینگ موتور و محدودسازی updater upstream برای بسته دسکتاپ |
| `branding/` | تولیدکننده و artwork/icon/menu assets فعلی |
| `installer/` | اسکریپت و راهنمای Installer قدیمی |
| `.github/workflows/` | مسیر بیلد دسکتاپ، legacy و تست NSIS |
| `docs/XMP-V2-BRIEF.md` | Audit تأییدشده، بدون تغییر در این مرحله |
| Root | README فعلی، GPL LICENSE و .gitignore |

برای تمام 38 فایل، مسیر، اندازه، SHA-256، Git blob ID و mode اجرایی در `inventory.json` ثبت شده است. فایل‌های تولیدشده baseline عمداً در این inventory اولیه نیستند؛ خود Git commit آن‌ها را نسخه‌بندی می‌کند.

## 4. تطبیق کامل با سورس ریلیز

کل tree سورس commit ریلیز از GitHub دریافت و با Git blob ID و file mode فایل‌های محلی مقایسه شد؛ صرفاً نام فایل یا یک فایل نمونه بررسی نشده است.

| نتیجه | تعداد |
|---|---:|
| دقیقاً برابر | 37 |
| متفاوت | 1 |
| فقط محلی | 0 |
| فقط در ریلیز | 0 |

**تنها تفاوت:** `docs/XMP-V2-BRIEF.md`؛ brief تاریخی ریلیز 34 خط و Audit فعلی 442 خط است. اختلاف مستندات شناخته‌شده است و حفظ شد. تمام source/runtime/UI/workflow/assets فعلی با tree سورس ریلیز برابرند؛ baseline این مرحله تغییری در آن‌ها ایجاد نمی‌کند.

این تطبیق، برابر بودن سورس را نشان می‌دهد؛ اثبات نمی‌کند که باینری منتشرشده مستقلاً از همان سورس بازتولید و byte-for-byte تطبیق داده شده است.

جزئیات machine-readable: `release-comparison.json`.

## 5. نسخه‌ها و زنجیره ساخت موجود

| جزء | مقدار |
|---|---|
| نسخه Shell | `2.0.0` |
| Electron در lockfile | `45.6.1` |
| electron-builder | `26.18.0` |
| electron-updater | `6.8.11` |
| upstream engine SHA | `1872235d9331ad74ba7f57de49e8346a55580be6` |
| معماری بسته دسکتاپ | x64 |
| معماری بیلد engine | win32 |
| Runner پیکربندی‌شده | `windows-2025-vs2026` |
| Installer دسکتاپ | NSIS تولیدشده electron-builder |
| Update provider فعلی | GitHub Releases |

ثابت‌بودن upstream SHA و npm lockfile ثبت شد؛ بازتولیدپذیری کامل همچنان نیازمند بررسی دانلودهای SDK/CEF/data، dependencyها و build tools است. در مرحله صفر build clean دوباره اجرا نشد.

## 6. شواهد GitHub، بدون دست‌کاری انتشار

- ریلیز: https://github.com/TarikhShow/XMP/releases/tag/v2.0.0
- commit ریلیز: `52a9f708ecd6ff8942cb175d4e2bd5936bb69010`
- CI تاریخی: https://github.com/TarikhShow/XMP/actions/runs/47570122069
- نتیجه API برای CI تاریخی: `completed / success`
- assets موجود: ستاپ، blockmap و `latest.yml`
- اندازه ستاپ: 300,645,300 بایت
- وضعیت انتشار API: `draft=false`, `prerelease=false`

ریلیز با عنوان Preview عرضه شده، اما از نظر metadata GitHub prerelease نیست؛ در ادامه Beta باید اصلاح سیاست انتشار شود، نه اینکه اکنون بی‌اجازه ریلیز قبلی تغییر کند.

SHA-256 اعلام‌شده GitHub برای ستاپ:

```text
7e8f6a39ca5fa7e1130cb8516259ea81917d584ba3a5ad0b1d578f3b151d0a31
```

این digest از API ثبت شده است؛ hash محلی فایل دانلودشده نیست. metadata assets و جزئیات CI تاریخی در `github-evidence.json` ذخیره شده‌اند. هیچ URL موقت دانلودِ امضاشده، credential یا token در شواهد قرار نگرفته است.

## 7. بررسی‌های اجراشده در این مرحله

محیط بررسی: Linux، Node `v22.22.3`، npm `10.9.8`، Python `3.11.2` و Git `2.39.5`.

| بررسی | نتیجه | دامنه اعتبار |
|---|---|---|
| `npm test --prefix launcher` | PASS، 6/6 | unit test آدرس و parser با داده مصنوعی |
| `node --check` برای main/preload/core/UI/test | PASS | syntax؛ نه runtime |
| Python AST برای سه اسکریپت موجود | PASS | parse بدون اجرا، بدون تولید pycache |
| تطبیق root package و lockfile | PASS | version/dependencies/devDependencies؛ نه npm ci پاک |
| `git diff --check` قبل از staging | PASS | فقط اختلاف tracked؛ قبل از staging شامل 37 فایل untracked نیست |
| بررسی دوباره SHA-256 و mode تمام فایل‌های اولیه | PASS، 38/38 بدون تغییر | حفظ payload اولیه |
| YAML parser مستقل | NOT RUN | PyYAML در این محیط موجود نبود؛ برای baseline نصب نشد |

خروجی واقعی commands، exit codeها و محدودیت‌ها در `checks.json` ثبت شده‌اند. بررسی کامل staging نسبت به HEAD اولیه، هشدار whitespace برای LICENSE موجود با پایان خط CRLF گزارش کرد؛ فایل با سورس ریلیز برابر است و برای حفظ baseline اصلاح نشد. فاصله انتهای خط در سند تازه همین مرحله اصلاح شد. بررسی جداگانه اختلاف نسبت به parent ریلیز PASS شد؛ Git blob و mode هر 38 فایل اولیه در index نیز با inventory برابر بود. نتیجه‌ها در evidence ثبت شدند.

### اجرا نشده / تأیید نشده

- اجرای Electron و smoke test رابط در این محیط.
- بیلد تازه ویندوز یا بازتولید byte-for-byte باینری.
- اجرای GTA، engine startup، اتصال واقعی به سرور عمومی و lifecycle.
- نصب، uninstall، repair، migration و upgrade/rollback میان دو نسخه.
- fixture زنده server directory، بررسی dependency vulnerabilities فعلی و benchmark منابع.

مسیر build موتور و dependencyهای runtime در working tree اولیه حاضر نبودند. ابزارهای ویندوزی بررسی‌شده مانند MSBuild، Wine و makensis نیز در PATH این محیط یافت نشدند. موفقیت CI تاریخی جای این آزمون‌های اجرا‌نشده را نمی‌گیرد.

## 8. وضعیت محصول در این نقطه بازگشت

**قابل حفظ به‌عنوان مبنای توسعه:** سورس منتشرشده، assets، مسیر build، Shell موجود، Favorites، server parser، اتصال مستقیمِ پیاده‌شده و اتصال کتابخانه Update.

**اثبات‌نشده به‌عنوان تجربه واقعی:** بازی و اتصال عملی ویندوز، صحت همه رویدادهای update و حفظ داده در خرابی.

**هنوز پیاده نشده:** Client Coordinator، Bridge lifecycle دوطرفه، تشخیص واقعی connected/exit/crash، سلامت manifest-based، Repair و Rollback محصول، Performance profiles آزموده‌شده و جریان UI یکپارچه داخل بازی.

این snapshot یک baseline قابل شناسایی و قابل بازگشت است؛ نام‌گذاری آن به معنی «Beta سالم و تست‌شده» نیست.

## 9. خطرهای باز که در مرحله صفر عمداً تغییر نکردند

1. وضعیت بازی از موتور برنمی‌گردد؛ busy سه‌ثانیه‌ای process ownership نیست.
2. سلامت موتور فقط با وجود exe سنجیده می‌شود.
3. نصب update بازی فعال را فقط با هشدار متنی مدیریت می‌کند.
4. upstream update/repair محدود شده ولی جایگزین کامل هنوز موجود نیست.
5. مسیر legacy و desktop و معنای Stable/Beta باید هماهنگ شوند.
6. Installer legacy نیازمند بررسی حذف فایل و protocol ownership است؛ با installer دسکتاپ یکسان فرض نشود.
7. Windows QA و benchmark هنوز انجام نشده‌اند.

جزئیات در Audit موجود است؛ هیچ‌یک از این موارد در این مرحله به‌اشتباه بسته اعلام نشده است.

## 10. استفاده از نقطه بازگشت

- checkpoint با پیام مشخص بالا و SHA اعلام‌شده در تحویل قابل شناسایی است.
- پیش از هر بازیابی، تغییرات بعدی جداگانه ثبت/پشتیبان‌گیری و diff بررسی شود.
- بازیابی باید scoped و آگاهانه از فایل‌های منتخب باشد؛ blanket reset/clean انجام نشود.
- branch یا tag جدید برای این مرحله ساخته نمی‌شود؛ همه کار روی branch ثابت جلسه است.
- چون push انجام نشده، این checkpoint در همین checkout/ذخیره workspace است؛ وجود نسخه remote آن ادعا نمی‌شود.

نمونه بررسی read-only پس از دریافت SHA:

```sh
git show --stat <checkpoint-sha>
git diff <checkpoint-sha> -- launcher scripts installer .github
```

## 11. شرط عبور از مرحله صفر

- [x] تمام فایل‌های اولیه شناسایی و هش‌گذاری شدند.
- [x] اختلاف با سورس ریلیز به‌طور کامل مشخص شد.
- [x] تغییرات قبلی، از جمله Audit، حفظ شدند.
- [x] تست‌های اجراشده از آزمون‌های اجرا‌نشده جدا شدند.
- [x] مشخصات baseline و محدودیت‌های آن ثبت شدند.
- [ ] تأیید کاربر برای ورود به مرحله اول.

**مرحله بعد، فقط پس از تأیید:** قرارداد lifecycle و Bridge و اجرای کوچک‌ترین مسیر واقعی تا خروج بازی، همراه با شروع طراحی Design System و صفحات اصلی در مسیر موازی؛ بدون قابلیت‌های نمایشی و بدون گسترش محدوده Beta.
