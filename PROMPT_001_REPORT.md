# PROMPT 001 — ممیزی کامل مخزن و وضعیت Git

## A. وضعیت

**Complete** — فقط ممیزی معماری و Git انجام شد؛ هیچ کدی تغییر نکرد.

این prompt شامل بررسی و طراحی ممیزی است. طبق محدودیت‌های فایل پرامپت، شماره‌های 1 تا 10 فقط بررسی و تصمیم معماری هستند و باید بدون تغییر کد باقی بمانند.

## B. هدف و محدوده انجام‌شده

- ممیزی ساختار مخزن، entry point، setupهای client/server، Cosmos/solver، Entity و componentها، Renderer، شبکه، Serialization، Build، tests و persistence.
- مقایسه اسناد خروجی مرحله قبل با وضعیت واقعی فعلی مخزن.
- جداسازی آنچه واقعاً موجود است از آنچه در مستندات قبلی فرض‌شده و تأییدنشده بوده است.
- ثبت وضعیت Git و پیشنهادهای معماری/معیارهای ایمن برای promptهای بعدی.

## C. یافته‌های واقعی با مسیر فایل و نمادها

- `src/main.cpp`: entry pointهای پلتفرم، parsing خط فرمان و هدایت به `work(...)`.
- `src/work.cpp`: orchestration سطح بالا، setupها، ورودی، رندر و حلقه اصلی.
- `src/application/setups/all_setups.h`: شامل setupهای client/server و setupهای دیگر.
- `src/application/setups/client/client_setup.h/.cpp` و `src/application/setups/server/server_setup.h/.cpp`: نقش‌های فعلی client/server و lifecycle match/arena.
- `src/game/cosmos/cosmos_solvable_significant.h`: state solvable قابل حفظ، شامل entity pools، clock، نام‌ها و global state.
- `src/game/cosmos/solvers/standard_solver.h/.cpp`: `standard_solver` و fixed-step solver.
- `src/game/cosmos/cosmos.h`, `cosmos_solvable.h/.cpp`, `cosmos_common_significant.h/.cpp`: ساختار cosmos و تفکیک common/solvable.
- `src/application/network/server_adapter.h/.cpp` و `client_adapter.h/.cpp`: adapterهای yojimbo/netcode.
- `src/application/network/network_adapters.h`, `game_channel_type.h`: قراردادهای مشترک شبکه.
- `src/augs/graphics/renderer.h/.cpp`, `renderer_backend.h/.cpp`: زیرساخت command-buffer 2D و backend رندر.
- `src/application/intercosm.h`, `src/application/intercosm_io.hpp`: world/common/significant intercosm و serialization.
- `src/application/setups/server/crash_recovery/server_crash_recovery.h/.cpp`, `server_recovery_serialize.cpp/.h`: crash recovery فایل‌محور و match-oriented.
- `CMakeLists.txt`: یک target اصلی `Hypersomnia` و switchهای headless/network؛ ساخت سرور مستقل Survival در آن تأیید نشده.
- `README_SERVER.md`, `docker-compose.yaml`, `Dockerfile`: deployment dedicated server فعلی/پروژه.
- دیتابیس C++ پایدار برای game engine در `CMakeLists.txt` یا `src/application` تأیید نشد.

پروژهٔ فعلی شامل یک نمونهٔ Survival در `test_scene_setup` است، نه یک mode persistent multiplayer مستقل:

- `src/application/setups/test_scene_setup.h`: enumهای `test_scene_type::SURVIVAL_MODE`, `survival_resource_type` و `survival_build_mode`.
- `src/application/setups/test_scene_setup.h`: stateهای local آزمایش `survival_inventory_open`, `survival_door_ids`, `survival_wood_wall_ids`, و انتخاب build.
- `src/application/setups/test_scene_setup.cpp`: `generate_survival_island`, `process_pending_wall_build`, جمع‌آوری resource و ساخت به‌عنوان منطق test scene.
- `src/game/components/sentience_component.h`: فیلدهای `survival_wood`, `survival_stone`, `survival_axes`, `survival_hammers` و `equipped_survival_tool`.
- `src/game/components/resource_node_component.h`: component آزمایشی `components::resource_node` فقط با `hit_points`.
- `src/game/stateless_systems/item_system.cpp`: انتقال resource collectible به sentience.
- `src/game/organization/`: ثبت entity/componentهای مرتبط با Survival experiment.

بر اساس source فعلی، implementation remote شناخته‌شدهٔ Survival یک سیستم persistent آنلاین، مستقل، دیتابیسی و dedicated نیست. هیچ شواهدی برای player/world persistence، سرور مستقل، region/chunk، DB transaction، reconnect persistent، group permission یا backup/recovery از آن مشاهده نشد.

## D. تصمیم‌های معماری و دلیل

- Surival نباید با تبدیل یا گسترش مستقیم `server_setup`, match lifecycle یا `test_scene_setup` به product mode ساخته شود.
- گزینه پایهٔ مناسب برای future implementation، یک dedicated server/process مستقل با reuse محدود از libraryهاست؛ تصمیم نهایی فقط پس از prototypeهای مستقل و testهای واقعی تایید می‌شود.
- reuse مشترک باید برای مواردی که واقعاً مستقل و قابل استخراج هستند محدود شود؛ هر shared dependency باید با ثبت ADR، Shooter regression و rollback gate اضافه شود.
- persistent state باید از significant در Cosmos جدا و تحت authority سرور نگهداری شود؛ inventory/container/building/world mutationها نباید از این implementation آزمایشی مستقیماً فرض authoritative شوند.
- database engine و schema فعلاً UNKNOWN است؛ عدم وجود C++ DB dependency فعلی نیازمند prototype و تصمیم deployment است.
- chunk/region size فعلاً UNKNOWN است و نباید عددی صرفاً از شهرت یا فرض انتخاب شود.

## E. فایل‌های ایجادشده، ویرایش‌شده و حذف‌شده

- ایجادشده: `PROMPT_001_REPORT.md`.
- ویرایش‌شده: هیچ فایل سورس/مستند موجود.
- حذف‌شده: هیچ چیز.

اسناد Master 00 قبلی که باید با ممیزی فعلی مقایسه شوند:

- `EXISTING_ARCHITECTURE.md`
- `SURVIVAL_FEASIBILITY_REPORT.md`
- `SHOOTER_ISOLATION_PLAN.md`
- `SURVIVAL_SYSTEM_DESIGN.md`
- `PERSISTENT_WORLD_DESIGN.md`
- `DEDICATED_SERVER_DESIGN.md`
- `DATABASE_DESIGN.md`
- `WORLD_PARTITIONING_DESIGN.md`
- `NETWORKING_DESIGN.md`
- `PERFORMANCE_BUDGET.md`
- `DEVELOPMENT_DEPENDENCY_GRAPH.md`
- `IMPLEMENTATION_ROADMAP.md`
- `TECHNICAL_RISK_REGISTER.md`

## F. دستور Build و خروجی واقعی

هیچ Build اجرا نشد، چون این prompt فقط ممیزی است و طبق محدودیت promptهای 1 تا 10 code تغییر نمی‌دهد.

## G. تست‌های خودکار و نتیجه

هیچ تست خودکار اجرا نشد؛ این prompt بررسی source/Git است و تغییر اجرایی ندارد.

## H. تست‌های دستی و نتیجه

- بررسی وضعیت Git: انجام‌شده.
- بررسی remote/main و commit فعلی: انجام‌شده.
- بررسی اسناد قبلی و source مرتبط: انجام‌شده.
- اجرای بازی یا تست دستی: انجام نشد، خارج از محدوده این prompt.

## I. اثر عملکردی

**Not measured** — هیچ کد یا runtime تغییر نکرد.

## J. ریسک امنیت و یکپارچگی داده

- ریسک بالا: implementation فعلی در `test_scene_setup` و componentهای sentience ممکن است به‌اشتباه یک سیستم persistent معرفی شود.
- ریسک بالا: عدم DB، transaction، idempotency، authoritative profile/world ownership و server validation در سرور مستقل وجود ندارد یا تأیید نشده است.
- ریسک متوسط/بالا: تغییرات عمده remote نشان می‌دهد sourceهای قبلی یا مستندات Master 00 باید نسبت به checkout فعلی دوباره اعتبارسنجی شوند.
- هیچ credential یا secret خوانده یا ثبت نشده است.

## K. مشکلات باقی‌مانده و موارد ناشناخته

- آیا مدخل واقعی production Survival در repository وجود دارد؟ فعلاً فقط test scene experiment تأیید شد.
- آیا dedicated independent server target وجود دارد؟ با معماری فعلی تأیید نشد.
- database technology/dependency؟ UNKNOWN.
- world format، region/chunk، partitions و activation؟ UNKNOWN.
- reconnect/resume persistent؟ UNKNOWN.
- migration/backup/recovery واقعی؟ UNKNOWN.
- اشباع entity و network budget؟ Not measured.

## L. نتیجه Regression حالت Shooter

هیچ کدی تغییر نکرد؛ regression محلی اجرا نشد. بنابراین هیچ نتیجه‌ای برای پایداری واقعی Shooter حاصل نشده است.

## M. Branch و Commit/Checkpoint

- Branch فعلی: `main`.
- Commit فعلی هنگام ممیزی: `780af23 Merge remote-tracking branch 'origin/main'`.
- `origin/main` هم روی همان commit تأیید شد.
- مستندها و تغییرات قبلی بدون تداخل بررسی شدند.
- وضعیت کاربر شامل تغییرات tracked/untracked قبلی است؛ هیچ یک پاک یا بازنویسی نشد.
- برای این prompt checkpoint/commit جدید ایجاد نشد؛ فقط report اضافه شد.

## N. پیشنهاد گام بعد

منتظر تایید کاربر بمان و PROMPT 002 را شروع نکن. اگر تأیید شد، PROMPT 002 باید «بررسی سیستم ساخت و وابستگی‌ها» را روی checkout فعلی انجام دهد و قبل از هر تغییر معماری، CMake و dirty worktree را با جزئیات بیشتری ممیزی کند.

## O. شواهدی که وضعیت اعلام‌شده را ثابت می‌کنند

- وضعیت Git محلی و remote هم‌سطح و روی `780af23`.
- وجود نمادها و فایل‌های Survival experiment در مسیرهای ذکرشده.
- عدم وجود DB dependency قابل تأیید در CMake/source اصلی.
- عدم وجود process/server مستقل Survival در ممیزی فعلی.
- عدم تغییر source در این prompt.
