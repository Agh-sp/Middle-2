# PROMPT 021 — ساخت Bootstrap مستقل Survival

## A. وضعیت

**Partial** — bootstrap مستقل به‌صورت executable و CMake جدا پیاده شد و standalone build/test موفق بود؛ integration کامل root build و regression Shooter به علت configuration/toolchain و gates معماری قبلی هنوز تأیید نشده است.

## B. هدف و محدوده انجام‌شده

- ایجاد process مستقل برای bootstrap Survival بدون وابستگی به match setup یا Shooter runtime.
- شروع، tick آزمایشی، توقف نرمال و خروجی command-line قابل تست.
- جداسازی build با option پیش‌فرض خاموش در root CMake.

## C. یافته‌های واقعی

- `survival/main.cpp`: executable مستقل `Middle2SurvivalBootstrap` ایجاد شد.
- `survival/CMakeLists.txt`: standalone CMake و CTest target برای `--once`.
- `CMakeLists.txt`: option `BUILD_SURVIVAL_BOOTSTRAP` و add_subdirectory Survival در root؛ مقدار پیش‌فرض OFF.

## D. تصمیم‌های معماری

- Bootstrap مستقل نیست از `Hypersomnia` executable و از `server_setup/client_setup/test_scene_setup` لینک نمی‌شود.
- فعلاً فقط process lifecycle را اثبات می‌کند؛ database/network/world logic اضافه نشده است.
- Promptهای ۱۱ تا ۲۰ به‌عنوان gate معماری هنوز اجرا نشده‌اند، بنابراین این bootstrap یک prototype محدود است نه تایید architecture نهایی.

## E. فایل‌های تغییرکرده

- ایجاد شده: `survival/main.cpp`
- ایجاد شده: `survival/CMakeLists.txt`
- ویرایش: root `CMakeLists.txt`
- ایجاد شده: این گزارش

## F. دستور و نتیجه Build

```powershell
cmake -S survival -B build/survival-prompt-021 -G Ninja -DCMAKE_CXX_COMPILER="C:/Program Files/LLVM/bin/clang++.exe" -DCMAKE_RC_COMPILER="C:/Program Files/LLVM/bin/llvm-rc.exe"
cmake --build build/survival-prompt-021
ctest --test-dir build/survival-prompt-021 --output-on-failure
```

نتیجه: configure/build موفق و CTest ۱ از ۱ موفق.

## G. تست‌های خودکار

- `Middle2SurvivalBootstrapOnce`: Passed.
- smoke اجرای `--once`: exit 0.
- unknown argument: exit 2.

## H. تست دستی

- اجرای `--once`: خروجی start/tick/stopping تایید شد.
- اجرای invalid argument: exit 2 و usage/output خطا تایید شد.
- توقف زنده‌ای که gracefulness سیگنال را تایید کند در این محیط ابزار اجرا نشد.

## I. عملکرد

**Not measured** — فقط startup/tick smoke.

## J. ریسک

- این process هنوز world/server/DB ندارد.
- root integration با dirty/stale build configuration پروژه تأیید نشده.
- SIGTERM/SIGINT در Windows باید با process launch واقعی تست شود.

## K. موارد باقی‌مانده

- root Hypersomnia build integration.
- Shooter regression.
- health/readiness و dedicated server lifecycle در promptهای بعدی.

## L. نتیجه Regression Shooter

خروجی root build/run اجرا نشد؛ option جدید پیش‌فرض OFF است اما integration compile-level تأیید نشده.

## M. Branch

- Branch: `survival/prompt-021-bootstrap`
- تغییرات pre-existing حفظ شدند.

## N. گام بعد

PROMPT 022 یا اصلاح/تکمیل prompt 021 پس از تأیید. این prompt تا تأیید root build و gateها Complete محسوب نمی‌شود.
