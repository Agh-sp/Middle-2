# PROMPT 003 — ردیابی چرخه اجرای برنامه و حلقه بازی

## A. وضعیت

**Complete** — ممیزی غیرتغییردهندهٔ چرخه اجرا، setup lifecycle، threadهای logic/render و tickهای game/server انجام شد؛ هیچ کد یا تنظیمی تغییر نکرد.

این prompt طبق نقشهٔ فایل پرامپت‌ها یکی از promptهای معماری مراحل 1 تا 10 است و فقط بررسی/تصمیم است.

## B. هدف و محدوده انجام‌شده

- ردیابی از entry point تا `work(...)`.
- ردیابی setup variant و lifecycle فعال.
- ردیابی frame/game thread، render/main thread و GL/window thread.
- ردیابی fixed-step logic در test scene، client و server.
- تفکیک آنچه برای Survival مستقل قابل reuse است و آنچه match-oriented است.

## C. یافته‌های واقعی با مسیر فایل و نمادها

### Entry point و startup

- `src/main.cpp:127-131`: declaration تابع `work(...)`.
- `src/main.cpp:135` یا branchهای platform: `main/WinMain` و setup platform.
- `src/main.cpp:219-272`: working directory و appdata setup.
- `src/main.cpp:403-410`: فراخوانی `work(...)` و دریافت `work_result`.
- `src/main.cpp:449-483`: مدیریت `work_result`/relaunch.

### Top-level orchestration

- `src/work.cpp:474` (در checkout قبلی/فعلی): تعریف `work(...)`.
- `src/work.cpp:6959`: `game_thread_worker`؛ یک lambda thread worker اصلی که frame logic/setup را آماده می‌کند.
- `src/work.cpp:8669-8673`: ساخت game thread.
- `src/work.cpp:8689`: `game_main_thread_synced_op`.
- `src/work.cpp:8765-8796`: ساخت `main_loop_input` و فراخوانی frame callback.
- `src/work.cpp:9058-9060`: اجرای `run_main_loop(...)`.
- `src/application/main/gl_thread.h:312-333`: `run_main_loop` برای GL-thread یا `while (frame())`.

### setup lifecycle

- `src/application/setups/all_setups.h`: `setup_variant` یک `std::variant` شامل test scene، editor، project selector و وقتی networking فعال باشد client/server است.
- `src/application/setups/test_scene_setup.h:264-327`: `test_scene_setup::advance`، timer advance، استخراج fixed steps و فراخوانی `mode.advance`.
- `src/application/setups/server/server_setup.h:778-980`: `server_setup::advance`; tick loop، network handling، entropy، solve، callbacks و crash-recovery update.
- `src/application/setups/client/client_setup.h`: simulation receive/predict/stepping logic در one setup؛ tick interval `default_inv_tickrate = 1/60`.

### frame و setup logic

- `src/work.cpp:6587-6660`: `advance_setup`، controlهای input، callbacks solve و advance مخصوص client/server/editor/test.
- `src/work.cpp:6712`: `audiovisual_step`.
- `src/work.cpp:6732-6770`: `advance_current_setup`.
- `src/work.cpp:8138-8168`: در حلقه frame، input pass و سپس `advance_current_setup`.
- `src/work.cpp:8588-8668`: prepare/complete frame، exception handling و buffer swap.
- `src/work.cpp:8886-8994`: frame buffer trade/swap و renderer/GL loop.

### fixed-step behavior

- test scene frame delta به timer می‌رود، fixed steps استخراج می‌شوند و `mode.advance` می‌شود.
- server یک loop بر اساس `server_time <= current_time` دارد و هر tick با `get_inv_tickrate` جلو می‌رود.
- Survivor experiment فعلی در `test_scene_setup` زندگی می‌کند و از همین setup lifecycle استفاده می‌کند؛ این proof persistent world نیست.

## D. تصمیم‌های معماری و دلیل

- یک dedicated server/process Survival نباید مستقیماً در `game_thread_worker/work.cpp` نمونه Shooter قرار گیرد؛ lifecycle واقعی game loop برای product server مناسب مستقل نیست.
- reuse فقط libraryهای استخراج‌شده قابل توجیه است؛ copy/extract باید با ADR و boundary مشخص باشد.
- `setup_variant` فعلی انتزاعی است، اما server/client آن بر lifecycle match/arena مبتنی است و نباید به persistent world تبدیل شود بدون prototype جداسازی.
- fixed-step Cosmos/solver می‌تواند به‌عنوان reusable engine primitive بررسی شود، اما بدون test و extraction نباید برای Survival server فرض شود.
- برای Survival بهتر است یک target/process با tick loop مستقل داشته باشد؛ آنچه از shared engine استفاده می‌کند باید dependency explicit باشد.

## E. فایل‌های ایجادشده، ویرایش‌شده و حذف‌شده

- ایجادشده: `PROMPT_003_REPORT.md`.
- ویرایش‌شده: هیچ فایل.
- حذف‌شده: هیچ فایل.

## F. دستور Build و خروجی واقعی

هیچ Build اجرا نشد؛ این prompt فقط tracing/read-only است و طبق قوانین phase 1 تا 10 کد تغییر نمی‌کند.

## G. تست‌های خودکار و نتیجه

هیچ تست خودکار اجرا نشد؛ هیچ کد اجرایی تغییر نکرد.

## H. تست‌های دستی و نتیجه

- tracing source انجام شد.
- هیچ اجرای binary/اقدام نمایشی انجام نشد.
- pathهای thread/frame/setup از source تأیید شدند.

## I. اثر عملکردی

**Not measured** — فقط source inspection.

## J. ریسک امنیت و یکپارچگی داده

- قرار دادن persistent state داخل `test_scene_setup` می‌تواند با lifecycle test scene یا match اشتباه شود.
- server setup فعلی match-oriented است؛ persistent Survival نباید session match را جانشین world lifetime فرض کند.
- هیچ auth/persistence/reconnect guarantee در این loop trace تأیید نشد.
- هیچ secret یا credential خوانده/ثبت نشد.

## K. مشکلات باقی‌مانده و موارد ناشناخته

- هیچ dedicated independent Survival process تأیید نشد.
- دقیق‌ترین مالکیت و boundary برای shared Cosmos/solver هنوز Prototype می‌خواهد.
- source trace کامل `main_loop_iter` و callbackهای frame باید در promptهای بعدی یا prototype دقیق‌تر شود.
- وضعیت performance budgets برای game thread/server tick اندازه‌گیری نشده است.

## L. نتیجه Regression حالت Shooter

هیچ تغییر کد یا build انجام نشد؛ بنابراین regression Shooter اجرا نشد و نباید ادعا شود که حفظ شده است، فقط source untouched است.

## M. Branch و Commit/Checkpoint

- Branch: `main`.
- هیچ فایل tracked ویرایش نشد.
- تغییرات کاربر قبلی حفظ شد.
- checkpoint/commit برای prompt 003 ایجاد نشد.

## N. پیشنهاد گام بعد

تا تأیید کاربر، PROMPT 004 شروع نشود. PROMPT 004 باید Renderer/graphic audit را روی source واقعی انجام دهد و capabilityهای موجود را از missing/unknown جدا کند.

## O. شواهدی که وضعیت اعلام‌شده را ثابت می‌کنند

- entrypoint و forward declaration در `src/main.cpp`.
- setup variant و advance calls در `src/work.cpp`/setup headers.
- game thread و GL/main loop در `src/work.cpp` و `gl_thread.h`.
- server fixed-time loop در `server_setup.h`.
- هیچ source file تغییر نکرد.
