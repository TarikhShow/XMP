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
