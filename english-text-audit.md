# ممیزی متن‌های انگلیسی در سورس

این گزارش از جست‌وجوی خودکار رشته‌های متنی در `src/` ساخته شده است. خروجی اولیه ۲۷٬۸۴۹ خط داشت؛ بیشترشان includeها، نام‌های داخلی، کلیدهای ImGui، لاگ‌ها، تست‌ها، کامنت‌ها و قالب‌های فنی‌اند و نباید ترجمه شوند. بنابراین فقط رشته‌های نزدیک به APIهای نمایشی و رابط کاربری به‌عنوان «نامزد بررسی» استخراج شده‌اند؛ این فهرست حکم قطعیِ ترجمه‌پذیری نیست.

## نامزدهای قابل‌مشاهدهٔ محتمل

### مرور سرورها
- `src/application/gui/browse_servers_gui.cpp:3126` — توضیح ناشناخته بودن نشانی عمومی سرور تا دریافت از میزبان فهرست سرورها.
- `:3145` — `(hidden)`
- `:3658` — `Server is unlisted. No more data to display.`

موارد `SteJoin`, `BroJoin`, `HiddenExtIp`, `HiddenIntIp`, `ExtIp`, `IntIp`, `WebId`, `ServerKey` در همان فایل به‌احتمال زیاد نام فیلد/شناسهٔ فنی‌اند؛ بررسی شود آیا اصلاً به بازیکن نمایش داده می‌شوند.

### انتخاب میدان و فهرست نقشه‌ها
- `src/application/gui/arena_chooser.h:360` — `(No matching arenas)`
- `src/application/gui/map_catalogue_gui.cpp:157` — `Name`
- `:158` — `Last modified`
- `:425` — `Queued.`
- `:428` — `Downloading...`
- `:606` — `Provider`
- `:636` — `Failed to download the catalogue.`
- `:749` — `By:`

چند رشتهٔ کاتالوگ که قبلاً به `localization::tr` متصل شده‌اند در خروجی خام نیز دیده می‌شوند، اما مقدار فارسی‌شان در `hypersomnia/content/locales/fa.json` موجود است و نامزدِ ترجمهٔ دوباره نیستند.

### گزارش تغییرات و ویدئوهای توسعه
- `src/application/gui/dev_journal_gui.cpp:127` — `Watch on YouTube`
- `:204` — `NEW DEV JOURNAL!`
- `src/application/gui/changelog_gui.cpp:738` — `(NEW!)`
- `src/application/gui/changelog_entry.cpp:157` — `Changelog.` (نیازمند تشخیص اینکه متن نمایشی است یا برچسب داخلی)

### کاتالوگ بازی / تنظیمات / رابط
- `src/application/setups/project_selector/project_selector_setup.cpp:615` — `(No project selected)`
- `:641` — `CLONE FROM SELECTED`
- `:645` — `CREATE FROM SELECTED`
- `:693` — `Cloning from %x`
- `src/application/setups/server/server_setup.cpp:6846` — `Go back`
- `src/application/setups/server/tournament_stage.h:24` — `The tournament has finished.`
- `src/application/setups/editor/playtest_recording/editor_playtest_recordings.hpp:321` — `Resume`
- `:342` — `Desynced at %x - the game changed since the recording.`
- `:363` — `Copy moment link`
- `:378` — توضیح کپی نقشه/ضبط/لحظه برای اشتراک‌گذاری
- `:383` — `Reveal in explorer`
- `src/application/setups/editor/gui/editor_toolbar_gui.cpp:435` — توضیح حالت اجرای Playtest
- `src/application/setups/editor/gui/property_editor/non_standard_shape_widget.h:66` — راهنمای اندازه/زوم/کلیدهای CTRL و Shift و Alt
- `:264` — `The shape has default vertices.`

### سایر متن‌هایی که باید بافت‌شان بررسی شود
- `src/application/gui/browse_servers_gui.cpp:3126,3145,3658` (بالا)
- `src/application/gui/changelog_entry.cpp:157` (بالا)
- `src/application/gui/map_catalogue_gui.cpp:425,428,606,636,749` (بالا)
- `src/application/setups/editor/gui/property_editor/non_standard_shape_widget.h:66,264` (بالا)

## مواردی که عمداً جزو ترجمهٔ رابط بازی محسوب نمی‌شوند
- رشته‌های log/خطای توسعه، مسیر فایل، URL، نام‌های فنی (HTTP, WebId, ServerKey, NAT, RCON, Steam, YouTube)، format specifierها و شناسه‌های `##`/`###` در ImGui.
- نام اشخاص و نام‌های تجاری/عنوان‌های رسمی.
- کامنت‌ها، تست‌ها، نمونه‌های Markdown و کدهای third-party مانند `src/augs/misc/imgui/addons/imguitabwindow/`؛ مگر اگر ابزار توسعهٔ داخل بازی واقعاً در محدودهٔ ترجمه باشد.

## محدودیت
جست‌وجو بر اساس الگوست؛ نمی‌تواند به‌طور مطمئن تشخیص دهد رشته به بازیکن نشان داده می‌شود یا فقط برای شناسه/لاگ/اندازه‌گیری UI است، و احتمال جاافتادن متن‌های ساخته‌شده از چند قطعه نیز وجود دارد. این فهرست برای بازبینی دستی است، نه ادعای پوشش کامل همهٔ متن‌های انگلیسی پروژه.
