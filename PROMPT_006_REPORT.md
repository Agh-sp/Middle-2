# PROMPT 006 — ممیزی World و map representation

## A. وضعیت

**Partial** — representation فعلی arena/editor/intercosm و فرمت پروژه JSON/binary map tracing شد؛ suitability برای large persistent world تأیید نشده و chunk/region format وجود ندارد.

این مرحله فقط معماری/ممیزی است و کد تغییر نمی‌کند.

## B. هدف و محدوده انجام‌شده

- ممیزی editor project، arena build، intercosm، map project JSON و compiled binary files.
- تفکیک محتوای common و solvable در world state.
- ارزیابی اینکه existing arena format برای persistent world قابل reuse است یا باید world format جدا باشد.

## C. یافته‌های واقعی با مسیر فایل و نمادها

- `src/application/intercosm.h`: `intercosm` شامل `cosmos world` و `all_viewables_defs viewables` است؛ methods شامل load/save as bytes و test scene/editor population است.
- `src/application/intercosm_io.hpp`: serialization cosmos شامل `common_significant` و `solvable.significant`؛ re-inference در context intercosm مورد اشاره قرار گرفته است.
- `src/application/arena/intercosm_paths.h/.cpp`: فایل‌های compiled arena شامل `.viewables`, `.solv`, `.comm` هستند.
- `src/application/setups/editor/project/editor_project.h`: `editor_project` شامل meta/about/settings/playtesting/layers/node pools/resource pools است.
- `src/application/setups/editor/project/editor_project_readwrite.h/.cpp`: پروژه editor از طریق JSON read/write و binary/cache pathways مدیریت می‌شود.
- `src/application/setups/editor/project/editor_project_paths.h/.cpp`: مسیرهای arena/project و project JSON را مدیریت می‌کند؛ نام file پروژه معمولاً arena name + `.json`.
- `src/application/arena/build_arena_from_editor_project.hpp/.h`: ساخت arena از editor project با official built_content، nodes/resources و game mode rebuild.
- `src/application/arena/arena_handle.h/.hpp`: arena handle/runtime world wrapper.
- `src/application/arena/arena_paths.h/.cpp`: مسیرهای arena و map content.
- `src/application/setups/test_scene_setup.cpp`: test scene/Survival experiment map از پروژه انتخاب‌شده، build و runtime scene استفاده می‌کند.

جهت داده:

- Editor project = منبع محتوا/nodes/resources/settings.
- `build_arena_from_editor_project` = تبدیل project به runtime arena/intercosm.
- intercosm = cosmos world + viewables.
- `.comm/.solv/.viewables` = compiled artifacts مناطق مختلف world/viewables.

قابلیت‌های تأییدشده:

1. map/arena editor project JSON.
2. compiled intercosm common/solvable/viewables.
3. runtime arena handle و build pipeline.
4. official/disk map lookup و server download/chunk machinery.

محدودیت‌ها/UNKNOWNها:

- بدون proof برای large continuous world format.
- بدون region/chunk/sector persistent format واقعاً source-verified.
- بدون dynamic unload/load world regions.
- `intercosm` serialization whole-world است و برای incremental region persistence proof ندارد.
- world coordinate bounds/large coords UNKNOWN.
- persistent environmental objects و ownership باید جدا از match editor nodes مدل شوند.
- resource depletion/regeneration persistence UNKNOWN.
- map discovery/location persistence UNKNOWN.

## D. تصمیم‌های معماری و دلیل

- Existing arena/project format مناسب source of truth برای map authoring اولیه می‌تواند reusable asset باشد، اما نباید مستقیماً به persistent world database/storage تبدیل شود.
- Persistent Survival should have independent canonical world data and region ownership; editor project/intercosm ممکن است template/base map supply کنند.
- Whole-world intercosm serialization نمی‌تواند بدون prototype برای scale و partial loading/transaction فرض شود.
- region format باید شامل canonical coordinates، object/container/building/resource state و schema version باشد؛ exact chunk size هنوز UNKNOWN است.

## E. فایل‌های ایجادشده، ویرایش‌شده و حذف‌شده

- ایجادشده: `PROMPT_006_REPORT.md`.
- ویرایش‌شده: هیچ فایل.
- حذف‌شده: هیچ فایل.

## F. دستور Build و خروجی واقعی

هیچ Build اجرا نشد؛ read-only prompt.

## G. تست‌های خودکار و نتیجه

هیچ تست خودکار اجرا نشد.

## H. تست‌های دستی و نتیجه

- tracing JSON/project/readwrite و build pipeline انجام شد.
- tracing intercosm binary formats انجام شد.
- map/editor runtime دستی اجرا نشد.

## I. اثر عملکردی

**Not measured** — اندازه serialize/deserialize whole intercosm، disk I/O، memory و region load/unload اندازه‌گیری نشده است.

## J. ریسک امنیت و یکپارچگی داده

- استفادهٔ مستقیم از editor project JSON به‌عنوان canonical runtime world می‌تواند tampering/partial save/ownership gap ایجاد کند؛ server canonical state لازم است.
- binary intercosm format alone migration/backup proof ندارد.
- map resources/paths خارجی ممکن است بدون asset integrity policy قابل سوءاستفاده باشند؛ scope Survivor باید جدا شود.
- هیچ secret اضافه نشد.

## K. مشکلات باقی‌مانده و موارد ناشناخته

- world format persistent.
- region/chunk size.
- far coordinates.
- partial load/unload.
- editor vs runtime ownership.
- environment/resource node persistence.
- migration and database boundary.

## L. نتیجه Regression حالت Shooter

هیچ کد تغییری نکرد؛ regression map/editor/Shooter اجرا نشد.

## M. Branch و Commit/Checkpoint

- Branch: `main`.
- هیچ source file تغییر نکرد.
- dirty worktree کاربر حفظ شد.
- checkpoint/commit برای prompt 006 ایجاد نشد.

## N. پیشنهاد گام بعد

تا تأیید کاربر، PROMPT 007 شروع نشود. PROMPT 007 باید networking/client/server responsibilities را ممیزی کند و ماژول persistent reconnect، authoritative operations و bandwidth را از match server جدا کند.

## O. شواهدی که وضعیت اعلام‌شده را ثابت می‌کند

- `intercosm.h/.hpp`, intercosm paths و compiled arena formats.
- editor project and project read/write paths.
- build arena pipeline.
- عدم وجود region/chunk persistence در sourceهای ممیزی‌شده.
- هیچ source file تغییر نکرد.
