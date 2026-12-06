> **تحویل جدید Windows Beta:** Installer واقعی از commit `5e631b1` ساخته شد و [اجرای 47631010766](https://github.com/TarikhShow/XMP/actions/runs/47631010766) موفق است. کامپایل native، نصب، اجرای Shell/IPC و uninstall smoke PASS شدند؛ gameplay و upgrade/rollback هنوز تأیید نشده‌اند. **[دانلود و راهنمای نصب](WINDOWS-TEST-HANDOFF.md)**. گزارش قدیمی زیر برای سابقه حفظ شده و موارد BLOCKED آن را نباید وضعیت فعلی ساخت تلقی کرد.

> **Current pre-push review:** [PUSH-AUTHORIZATION](PUSH-AUTHORIZATION.md). Local merge `d427637` now preserves origin `52a9f70` as ancestry without changing the reviewed Beta tree; missing historical f6b038b/baseline objects remain unverified. All workflows are manual-only. No push/dispatch performed. Earlier mission results below are preserved as historical evidence.

> **به‌روزرسانی مأموریت Blocker Closure — 2026-12-05**
>
> وضعیت همچنان **PARTIALLY READY** است. گزارش جدید: [WINDOWS-VALIDATION](WINDOWS-VALIDATION.md).
> ممیزی فعلی: **۰ High، ۱۰ Moderate**؛ findingهای tar و minimatch رفع شدند. [بررسی هر ۱۲ مورد](DEPENDENCY-REVIEW.md).
> تست‌های فعلی: **۳۱/۳۱ PASS**؛ Windows build، اجرای بازی، اتصال سرور و نصب/uninstall همچنان BLOCKED هستند.
> Workflowهای محلی artifact-only شده‌اند؛ preflight ابزارها، تست emitter native و smoke نصب/uninstall آماده اما اجرا نشده‌اند.
> حذف بازگشتی پوشه نصب با inventory فایل‌های owned جایگزین شده؛ تولید macro تست شده، runtime ویندوز هنوز نه.
> **اصلاح provenance:** commit قدیمی f6b038b در Git این checkout موجود نبود؛ HEAD ورود 6eb46c4 بود و فایل‌ها untracked بودند. فایل‌های تحویلی بدون حذف در 560a23c حفظ شدند. checkpointهای تاریخی پایین، ancestor تأییدشده این checkout نیستند.
> Artifact جدید سورس با checksum از checkpoint نهایی تولید می‌شود؛ ستاپ ویندوز نیست. هیچ push/tag/release انجام نشده است.

## گزارش snapshot قبلی (حفظ‌شده برای سابقه؛ وضعیت جاری در لینک بالا)

# XMP Beta — گزارش تحویل توسعه محلی

**نسخه سورس:** `2.1.0-beta.1`
**وضعیت نهایی:** **PARTIALLY READY**؛ نه BETA READY و نه Release Candidate اجراییِ تأییدشده.
**تاریخ:** 2026-12-05

## خلاصه

از baseline تأییدشده `344ed03a2601e3fc69ffd421efe0e5856d0ef8a4` توسعه واقعی انجام شد. Shell فعلی حفظ شد؛ پروژه موازی و Backend ساخته نشد. کد Client Coordinator، Bridge telemetry، ذخیره اتمیک، Provider، اعتبارسنجی/ترمیم، UI جدید و تنظیمات عملکرد اکنون موجود و تا حد ممکن محلی تست شده‌اند.

**محدودیت تعیین‌کننده:** محیط Linux است و MSVC/ویندوز/GTA و موتور buildشده جدید در دسترس نیستند. دستور ساخت جدید در preflight با exit code 2 متوقف شد. بدون push مجاز، Workflow اصلاح‌شده را نمی‌توان روی GitHub اجرا کرد. بنابراین ستاپ جدید تولید نشده، اتصال واقعی بازی اثبات نشده و QA نصب/ارتقا قابل انجام نبوده است. CI تاریخی v2.0.0 به‌عنوان تست این نسخه استفاده نشده است.

## قابلیت‌ها و سطح اثبات

| بخش | کار انجام‌شده | وضعیت اثبات |
|---|---|---|
| Lifecycle | session ID، تمایز spawn/ready/connecting/loading/connected/exit، silence lease، قفل اجرای تکراری | PASS در unit و process/socket integration با موتور تستی؛ موتور ویندوز BLOCKED |
| Bridge | قرارداد v1، token تصادفی per-launch، PID/source/epoch/sequence، سقف frame، hookهای pinned موتور | socket واقعی Linux و قرارداد patch PASS؛ native compile/Windows pipe BLOCKED |
| Server Provider | جداشدن دریافت از UI، timeout/cancel/single-flight، freshness و stale status | تست fixture/provider PASS؛ سرویس زنده و اتصال عمومی BLOCKED |
| Favorites/Settings | queue، atomic rename، fsync فایل، backup، حفظ config خراب/نسخه آینده | تست فایل‌سیستم واقعی PASS |
| History/Quick Launch | ذخیره فقط پس از event معتبر Connected؛ پایان segment؛ Quick Launch از history واقعی | قرارداد/سرویس تست شده؛ جلسه واقعی بازی اثبات نشده |
| UI | Dashboard، سرورها/جزئیات، بازی/نصب، عملکرد، آپدیت، diagnostics، notifications، تنظیمات/مجوزها | browser smoke با IPC تستی PASS؛ Electron runtime و Windows scaling NOT RUN |
| زبان/ظاهر | فارسی RTL و انگلیسی LTR، dark/light، accent، حالت‌های خالی/خطا، حفظ برندینگ فعلی داخل بازی | smoke واقعی Renderer PASS؛ بازطراحی کامل UI داخل بازی انجام نشده |
| Performance | پروفایل‌ها و override، حذف polling عمومی، sampling فقط صفحه diagnostics، کیفیت تصاویر متفاوت | رفتار UI تست شده؛ فقط microbenchmark سرویس Linux؛ دستگاه ضعیف/بازی NOT RUN |
| Validation/Repair | manifest SHA-256، جلوگیری از traversal/ADS/symlink/case collision، repair آفلاین با منبع همسان و backup | تست filesystem PASS؛ نصب واقعی ویندوز BLOCKED |
| Updates | حفظ check/download، درصد و سرعت واقعی رویداد کتابخانه، انتخاب Beta/Stable، جلوگیری از دانلود هنگام بازی | composition/کد بررسی شد؛ دانلود دو نسخه واقعی و hash library E2E NOT RUN |
| نصب آپدیت/Rollback | گیت ایمنی؛ install در preload/UI ارائه نمی‌شود | عمداً unavailable؛ rollback کامل پیاده نشده |
| Installer | NSIS موجود حفظ، branding/license/resources/manifest و preflight جدید، CI artifact-only | بسته‌بندی جدید BLOCKED؛ رفتار uninstall/repair ویندوز اثبات نشده |
| Diagnostics | بررسی manifest، GTA diagnostic path، وضعیت Bridge، directory failure، فضای دیسک و export گزینشی | wiring/composition بخشی تست شده؛ native file dialogs/Windows probes NOT RUN |

### مرز مهم GTA و موتور

انتخاب پوشه GTA در UI جدید **برای عیب‌یابی** است؛ مسیر مؤثر اجرای موتور هنوز از فرایند معتبر first-run خود موتور انتخاب می‌شود. این موضوع در UI توضیح داده شده و به‌عنوان یکپارچه‌سازی کامل مسیر بازی معرفی نمی‌شود. سازگاری GTA و سرورها تا شواهد معتبر `Unknown` است.

### مرز مهم Repair

ترمیم واقعی فایل‌های تحت manifest از یک پوشه آفلاین معتبر انجام می‌شود؛ hash منبع قبل از تغییر مقصد بررسی و فایل خراب قبلی backup می‌شود. این ویژگی نه rollback کامل Installer است، نه دانلود عمومی repair و نه بازیابی از خرابی دیسک/قطع برق اثبات‌شده.

## معماری و فایل‌های مهم

- `launcher/services/client.cjs`: مالک lifecycle و launch exclusivity.
- `launcher/services/bridge.cjs`: local socket/Windows named-pipe transport و اعتبارسنجی frame.
- `engine/XmpBridge.h` و `scripts/apply-bridge.py`: telemetry موتور بدون تغییر gameplay/server resources.
- `launcher/services/settings.cjs`: ذخیره پایدار و پروفایل‌های عملکرد.
- `launcher/services/servers.cjs`: Provider فعلی و orchestration مستقل.
- `launcher/services/install.cjs`: manifest/hash/validation/repair محدود.
- `launcher/services/processes.cjs`: probe ویندوز برای بازیابی قفل جلسه با تأیید کاربر؛ native test pending.
- `launcher/main.cjs`, `preload.cjs`: composition، API محدود، push state و هماهنگی ایمنی.
- `launcher/ui/`: Design System، i18n و صفحات متصل به API.
- `scripts/check-build.cjs`, `engine-manifest.py`, `package-source.py`: آماده‌سازی build و handoff.
- `.github/workflows/build-desktop.yml`: manual artifact-only، read permission، بدون release/tag/push.

## تست و شواهد

- **28/28 تست Node، سه اجرای متوالی موفق**؛ صفر fail، cancel و skip در اجراهای نهایی.
- smoke مرورگر: 12 دسته بررسی شامل RTL/LTR، 7 صفحه، metadata نامطمئن، تم/پروفایل و عرض 800px؛ بدون page error.
- قرارداد patch روی سه فایل واقعی از upstream SHA pinned اعمال شد؛ تکرار patch و drift پیش از mutation رد شدند.
- syntax Python/JavaScript، root lock metadata و YAML سه Workflow بررسی شدند.
- ممیزی نهایی lockfile: **۱۲ finding (۱۱ متوسط، ۱ بالا)** در زنجیره ابزار بسته‌بندی؛ رفع نشده و مانع انتشار است. گزارش `evidence/npm-audit.json` موجود است.
- manifest generator با payload صریحاً مصنوعی و حذف mutable config بررسی شد.
- خطاهای اولیه توسعه (escape مسیر pipe، dataset reduced-motion و وابستگی تست headless) ثبت و اصلاح شدند؛ تست شکست‌خورده نهایی پنهان نشده است.

شواهد: [TEST-RESULTS](TEST-RESULTS.md)، فایل‌های TAP، [UI smoke](evidence/ui-smoke.json)، [benchmark](evidence/service-benchmark.json)، [build preflight](evidence/build-preflight.txt).

تصاویر زیر حاصل Renderer با داده IPC تستی هستند؛ screenshot اجرای بازی یا حساب/سرور واقعی نیستند:

- [فارسی](evidence/ui-fa.png)
- [English](evidence/ui-en.png)

## اندازه‌گیری محدود Performance

برای 1000 بار parse فهرست synthetic هزارسروری: حدود 384.79ms wall و 394.08ms user CPU؛ RSS همان process تست از 45,408,256 به 68,435,968 بایت رسید. این مقادیر benchmark کوتاه Node هستند، نه مصرف idle کل XMP یا میزان بهبود نسبت به baseline. GC کنترل نشده و RSS بعد از تست، peak یا حافظه یکتای محصول نیست.

Lite تصویر hero را اصلاً بارگذاری نمی‌کند؛ Balanced فایل 19,731 بایتی و High فایل 44,280 بایتی دارد. logo کوچک مشترک باقی می‌ماند. اندازه تصویر معادل RAM مصرفی آن نیست. FPS یا کارایی سخت‌افزار ضعیف تضمین نشده است.

## Artifact و build

- دستور امتحان‌شده: `npm run dist --prefix launcher`.
- نتیجه: **BLOCKED** در preflight؛ MSVC/Windows، engine payload و manifest جدید موجود نیستند.
- Windows installer جدید: **تولید نشده**.
- handoff محلی: `artifacts/XMP-2.1.0-beta.1-source.zip` به‌همراه `.zip.sha256` و `handoff.json` توسط `scripts/package-source.py` پس از checkpoint نهایی تولید می‌شود.
- این archive **سورس است، نه installer یا برنامه قابل اجرای Beta**. metadata کنار آن commit دقیق و checksum را ثبت می‌کند.

## checkpointها

| Commit | محتوای واقعی |
|---|---|
| `344ed03` | baseline تأییدشده |
| `b242477` | Coordinator، transport و hook اولیه موتور |
| `4b5dca2` | composition سرویس‌ها، persistence و verified offline repair |
| `2d389c0` | UI دو زبانه، Design System، پروفایل‌ها و smoke اولیه |
| `ebb46a5` | recovery probe، build artifact-only، ایمنی update و regression |
| `a88e8b9` | شواهد تکرار تست‌ها، حفظ schema آینده، source handoff |

Commit نهایی مستندات با پیام `docs: record XMP beta implementation and validation limits` ساخته می‌شود؛ SHA دقیق در handoff و گزارش نهایی ارائه می‌شود. همه commitها فقط روی branch جاری و محلی‌اند؛ هیچ push/tag/Release انجام نشده است.

## مانع‌ها و اقدام لازم برای رفع

1. **Native Bridge build/runtime:** نیازمند Windows MSVC runner و engine/data واقعی. تست‌های Node جایگزین آن نیستند.
2. **CI با سورس فعلی:** نیازمند مجوز بارگذاری تغییرات یا انتقال سورس به Windows runner تحت کنترل است. Workflow موجود روی GitHub هنوز نسخه قبلی است و نباید برای این کار به‌صورت کور dispatch شود.
3. **دو سرور عمومی:** پس از دسترسی ویندوز، فقط اتصال عادی و ثبت نتیجه؛ در این محیط انجام نشده.
4. **نصب/ارتقا/Uninstall:** نیازمند VM تمیز، نسخه قبلی و fault matrix است. install update عمداً تا آن زمان در دسترس نیست.
5. **Rollback:** پیاده‌سازی/تست تراکنش کامل هنوز باز است؛ backup repair جای آن نیست.
6. **Low-end:** نیازمند دستگاه مرجع واقعی و benchmark Electron + engine.

### قضاوت تحویل

**PARTIALLY READY** انتخاب شده چون کد و UX به‌طور معنادار جلو رفته و تست محلی دارد، اما هسته حیاتیِ «موتور native جدید + اتصال واقعی + ستاپ نصب‌شده» هنوز اثبات نشده است. عنوان RELEASE CANDIDATE اجرایی یا BETA READY برای این snapshot دقیق نیست.
