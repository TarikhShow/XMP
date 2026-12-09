> **Windows Beta قابل نصب ساخته شد — 2.1.0-beta.1**
> [دانلود Installer و راهنمای تست](docs/beta/WINDOWS-TEST-HANDOFF.md) · [اجرای موفق Windows](https://github.com/TarikhShow/XMP/actions/runs/47631010766)
> نصب/اجرای Shell و uninstall روی runner پاس شدند؛ بازی واقعی و ارتقا هنوز تأیید نشده‌اند. گزارش‌های قدیمی پایین snapshot تاریخی هستند، نه وضعیت فعلی ساخت.

> **Blocker Closure:** ممیزی فعلی ۰ High و ۱۰ Moderate؛ ۳۱ تست محلی PASS. ساخت و نصب ویندوز هنوز BLOCKED است. [گزارش جاری](docs/beta/WINDOWS-VALIDATION.md) — ستاپ جدید تولید نشده است.

> **وضعیت توسعه فعلی: 2.1.0-beta.1 — PARTIALLY READY**
> نسخه جدید فعلاً سورس و شواهد تست محلی دارد؛ ستاپ ویندوز آن هنوز تولید نشده است.
> نصب آپدیت به‌دلیل تأییدنشدن recovery عمداً غیرفعال است.
> گزارش تحویل: [IMPLEMENTATION-STATUS](docs/beta/IMPLEMENTATION-STATUS.md).
> مطالب v2.0.0 در ادامه، مستندات نسخه قبلی هستند و اثبات وضعیت نسخه جدید نیستند.

# XMP Desktop — v2 (پیش‌نمایش)

نسخه جدید یک لانچر دسکتاپ مستقل است، نه صرفاً تعویض تصاویر منوی موتور.
سورس در `launcher/` و مشخصات اجرایی در [XMP-V2-BRIEF](docs/XMP-V2-BRIEF.md) است.

- رابط مستقل فارسی، اتصال مستقیم، فهرست عمومی واقعی و علاقه‌مندی‌های محلی
- دانلود و نصب آپدیت با تأیید کاربر از GitHub (`electron-updater`)
- موتور فعلی همراه اینستالر بسته‌بندی می‌شود؛ منوهای داخل بازی هنوز بازطراحی نشده‌اند.
- نام موتور در بخش مجوزهای قانونی حفظ می‌شود. سرور اختصاصی XMP هنوز راه‌اندازی نشده است.
- آمار دریافتی فهرست عمومی، تضمین در دسترس بودن سرور نیست؛ پینگ ساختگی نداریم.

### توسعه و انتشار v2

```sh
cd launcher
npm ci
npm test
npm start
```

اجرای بازی در حالت توسعه نیازمند `upstream/InstallFiles` است.
ورک‌فلو **Build XMP Desktop** موتور و لانچر را می‌سازد و اینستالر، blockmap و
`latest.yml` را در ریلیز `v<package.version>` منتشر می‌کند. برای آپدیت بعدی نسخه
`launcher/package.json` و lockfile را افزایش دهید. نسخه منتشرشده بازنویسی نمی‌شود.
فایل آپدیت و خود ستاپ باید در یک ریلیز عمومی باشند؛ بسته قدیمی v1 فید آپدیت ندارد.

تست اتصال واقعی در ویندوز، سرویس زنده فهرست و آپدیت بین دو نسخه هنوز لازم است.
این محیط لینوکسی به سرویس فهرست عمومی دسترسی شبکه ندارد. اینستالر امضای تجاری ندارد.

---

## مستندات نسخه قدیمی v1 (پوسته موتور)

<div align="center">

<img src="branding/assets/xmp-logo-1024.png" width="180" alt="XMP logo">

# XMP — San Andreas

**یه لانچر پریمیوم برای Multi Theft Auto: San Andreas**
مشکی مات + طلایی شامپاینی — بدون نئون، بدون سایبرپانک، کاملاً روون.

[![Build XMP](https://github.com/TarikhShow/XMP/actions/workflows/build-xmp.yml/badge.svg)](https://github.com/TarikhShow/XMP/actions/workflows/build-xmp.yml)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)

</div>

---

## دانلود و نصب

1. از بخش **[Releases](https://github.com/TarikhShow/XMP/releases)** آخرین فایل `XMP-Setup-<version>.exe` رو دانلود کن.
2. ستاپ رو اجرا کن (پیش‌فرض: `C:\Program Files\XMP`). شورت‌کات **XMP** روی دسکتاپ و استارت‌منو ساخته می‌شه.
3. بازی **Grand Theft Auto: San Andreas نسخه 1.0 (US/EU)** لازمه — خود بازی توی پکیج نیست.
4. اولین اجرا ازت مسیر پوشه‌ی GTA San Andreas رو می‌پرسه؛ پوشه‌ای که `gta_sa.exe` توشه رو انتخاب کن.
5. اسم (Nick) بذار و بازی کن: **Quick Connect** یا **Browse Servers**.

حذف برنامه: ویندوز → Apps & features → **XMP San Andreas** (یا Start Menu → XMP → Uninstall XMP).

---

## توی این نسخه (v1) چی عوض شده؟ — فقط UI

| بخش | تغییر |
|---|---|
| لوگو و آیکن | لوگوی اختصاصی XMP (X هندسی طلایی) — آیکن exe، شورت‌کات‌ها، تسک‌بار |
| منوی اصلی | بک‌گراند پریمیوم تیره + لوگوی XMP + آیتم‌های منو با تایپوگرافی BankGothic و لهجه‌ی طلایی |
| اسکین پنجره‌ها | اسکین جدید **XMP Premium** (پیش‌فرض) — ذغالی گرم + انتخاب طلایی، جایگزین Default 2023 |
| متن‌های داخل بازی | تول‌تیپ تری، عنوان پنجره‌ی About، نام تسک‌بار و Discord Presence = XMP |
| اینستالر | ستاپ اختصاصی XMP (NSIS): هدر/ولکام پریمیوم، پوشه‌ی XMP، شورت‌کات XMP، آن‌اینستالر تمیز |
| همه‌ی زبان‌ها | متن منوی همه‌ی لوکیل‌ها (از جمله فارسی) با پالت XMP بازرنگی شدن — بدون به‌هم‌ریختن شکل حروف |

### عمداً دست‌نخورده مونده (قدم‌های بعدی)

- اسم داخلی فایل exe یعنی `Multi Theft Auto.exe` — تا آپدیتر داخلی و لینک‌های `mtasa://` سرورها مثل آپ‌استریم کار کنن. کاربر همه‌جا اسم **XMP** رو می‌بینه (شورت‌کات، اینستالر، منو).
- رجیستری و پروتکل `mtasa://` — سازگاری کامل با آپ‌استریم.
- منطق گیم‌پلی/شبکه — صفر تغییر.

**قدم‌های بعدی (به‌ترتیب):** ۱) تغییر اسم exe به `XMP.exe` + آپدیتر اختصاصی ۲) برندینگ سرور (`MTA Server.exe`) ۳) فارسی پیش‌فرض و ترجمه‌ی کامل منو ۴) صفحه‌ی ورود/لانچر CEF اختصاصی.

---

## بیلد گرفتن

بیلد روی **GitHub Actions** (ویندوز + MSVC) انجام می‌شه — سورس آپ‌استریم ([multitheftauto/mtasa-blue](https://github.com/multitheftauto/mtasa-blue)) با کامیت پین‌شده دانلود، برندینگ XMP روش اعمال، بیلد Release (win32) گرفته و ستاپ ساخته می‌شه.

- بیلد خودکار: پوش روی `main` یا تگ `v*`
- ریلیز دستی: Actions → **Build XMP** → Run workflow → تیک `release` → فایل ستاپ مستقیم می‌ره توی Releases

لوکال (اختیاری، ویندوز + Visual Studio 2026):

```powershell
pip install pillow
git clone https://github.com/multitheftauto/mtasa-blue upstream
python scripts/apply-branding.py upstream
cd upstream
utils\premake5 install_cef
utils\premake5 install_data
win-build.bat release win32
utils\premake5 compose_files
```

## ساختار ریپو

```
branding/
  assets/            # همه‌ی فایل‌های تصویری XMP (لوگو، آیکن، منو، اینستالر)
  generate-assets.py # بازتولید آست‌ها با Pillow
scripts/
  apply-branding.py  # اعمال برندینگ روی سورس آپ‌استریم (با assert روی هر تغییر)
installer/
  xmp-installer.nsi  # ستاپ NSIS اختصاصی XMP
.github/workflows/
  build-xmp.yml      # بیلد + ریلیز خودکار در گیتهاب اکشنز
```

## طراحی

- **Charcoal** `#0C0E11` — مشکی مات
- **Champagne Gold** `#C9A96A` — لهجه‌ی طلایی
- **Ivory** `#F4EFE6` — سفید گرم
- فونت: **BankGothic** (همون فونتی که GUI خود MTA استفاده می‌کنه)

## لایسنس و کردیت

XMP یک بیلد تغییر‌یافته از [Multi Theft Auto: San Andreas](https://github.com/multitheftauto/mtasa-blue) است که تحت **GPLv3** منتشر می‌شه (فایل `LICENSE`). بازی GTA: San Andreas محصول Rockstar Games است و توی این پکیج نیست. XMP وابسته به تیم MTA یا Rockstar نیست.

---

<div align="center"><i>XMP — premium, smooth, yours.</i></div>

## Private native Beta 0.15

[Phase15 installer / Windows acceptance report](docs/architecture/XMP-PHASE15-PRIVATE-BETA.md):
private unsigned Setup verified on Windows; **real gameplay remains BLOCKED**.
The owner-authorized [public Beta Setup](https://github.com/TarikhShow/XMP/releases/tag/v0.15.0-beta.1) is now available (Pre-release, not stable).
See the report for exact source, artifact provenance, SHA256,
offline Verify/Repair, prerequisite guidance and the installed owner workflow.
