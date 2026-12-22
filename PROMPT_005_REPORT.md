# PROMPT 005 — ممیزی Entity، فیزیک و برخورد

## A. وضعیت

**Partial** — معماری entity، pools، allocation access، physics cache، Box2D stepping و collision messages ممیزی شد؛ مقدار entity scale، partitioning، far-world behavior و شرایط collision واقعی برای Survival هنوز prototype/benchmark می‌خواهد.

این prompt فقط ممیزی است و کد یا تنظیمی تغییر نمی‌کند.

## B. هدف و محدوده انجام‌شده

- ممیزی entity management، pools و allocation safety.
- ممیزی rigid body، fixtures/colliders، physics world cache و stepping.
- ممیزی collision message/queries و سیستم‌های movement.
- تفکیک primitiveهای بالقوه قابل reuse از قوانین و contentهای match-oriented.

## C. یافته‌های واقعی با مسیر فایل و نمادها

- `src/game/cosmos/entity_pools.h`: `all_entity_pools` از per-type entity pools ساخته می‌شود؛ static/dynamic allocation با `statically_allocate_entities` انتخاب می‌شود.
- `src/game/cosmos/allocate_new_entity_access.h`: allocation access محدود و design rationale برای جلوگیری از handle/pointer invalidation دارد؛ فقط friendهای مشخص حق ایجاد entity دارند.
- `src/game/cosmos/entity_handle.h`: `basic_entity_handle` component mixins شامل `physics_mixin`, `inventory_mixin`, relations و spatial properties دارد.
- `src/game/cosmos/entity_solvable.h` و pool structures: entity state به‌صورت significant/inferred architecture نگهداری می‌شود؛ جزئیات exact در source بررسی شد.
- `src/game/stateless_systems/physics_system.h`: کلاس `physics_system` دو مسؤولیت دارد: `step_and_set_new_transforms` و `post_and_clear_accumulated_collision_messages`.
- `src/game/stateless_systems/physics_system.cpp`: Box2D `b2world->Step`, velocity iterations=8 و position iterations=3 اجرا می‌شود؛ collision messages بعد از step posted و cleared می‌شوند.
- `src/game/inferred_caches/physics_world_cache.h/.cpp/.hpp`: `b2World` در heap allocated است، raycast/AABB و collision cache/query infrastructure دارد.
- `src/game/components/rigid_body_component.h`: components::rigid_body شامل Box2D transforms، velocity/angular velocity و special_physics است.
- `src/game/components/fixtures_component.h`: fixtures/collider data موجود است.
- `src/game/messages/collision_message.h`: collision messages در architecture وجود دارند.
- `src/game/detail/physics/`, `src/game/detail/entity_handle_mixins/physics_mixin.h`: queries, physics scripts, collider connections و handle physics APIها موجودند.
- `src/game/stateless_systems/movement_system.cpp/.h`, `src/game/components/movement_component.h`: movement/intent و rigid body motion systems موجودند.
- `src/game/detail/missile/missile_collision.h`: collision behavior برای missile موجود است و match-oriented mechanics می‌تواند Survival را تحت تأثیر قرار دهد.
- `CMakeLists.txt:1888` و Box2D source groupها: Box2D بخشی از build project است.

قابلیت‌های تأییدشده:

1. Entity type/pool architecture.
2. Allocation access و queued-safe entity creation concepts.
3. Box2D 2D physics world.
4. Rigid body/fixtures/collider infrastructure.
5. Raycast/AABB query infrastructure.
6. Collision message post/clear.
7. Movement and spatial properties.

محدودیت‌ها/UNKNOWNها:

- scale مناسب برای persistent large world: UNKNOWN.
- far-coordinate stability و precision: prototype لازم است.
- region/chunk activation برای physics world: تأیید نشد.
- unload/removal از b2World و entity pool در مقیاس world regions: جزئیات ساختاری نیازمند prototype است.
- چه entityها باید در offline/active/inactive باشند: UNKNOWN.
- collision cost در entity count واقعی و hardware: Not measured.
- deterministic survival server با distributed simulation: UNKNOWN.

## D. تصمیم‌های معماری و دلیل

- Box2D-based physics primitive و inferred physics cache می‌تواند برای prototype مستقل بررسی شود، اما reuse مستقیم Cosmos Shooter-side قبل از extraction و deterministic server design نباید فرض شود.
- `allocate_new_entity_access` behavior allocation invalidation را جدی می‌گیرد؛ هر سرور Survival باید یک allocation policy جدا با region-aware safety داشته باشد.
- حرکت/rigidbodyها تنها در active regions/nearby players simulate شوند؛ persistent/offline entities نباید همه در world physics نگه داشته شوند.
- collision و hit/damage final authority باید مستقل از cosmetic client code باشد؛ implementation فعلی match-oriented را نباید مستقیماً به Survival authority تبدیل کرد.
- spatial partitioning و active-region policy پیش‌نیاز load/unload physics هستند.

## E. فایل‌های ایجادشده، ویرایش‌شده و حذف‌شده

- ایجادشده: `PROMPT_005_REPORT.md`.
- ویرایش‌شده: هیچ فایل.
- حذف‌شده: هیچ فایل.

## F. دستور Build و خروجی واقعی

هیچ Build اجرا نشد؛ این prompt read-only است.

## G. تست‌های خودکار و نتیجه

هیچ تست خودکار برای این ممیزی اجرا نشد.

## H. تست‌های دستی و نتیجه

- ممیزی source entity/pool/allocation: انجام‌شده.
- ممیزی rigid body/fixtures/physics cache: انجام‌شده.
- ممیزی stepping/collision message/queries: انجام‌شده.
- تست اجرای physics یا benchmark: انجام نشد.

## I. اثر عملکردی

**Not measured** — هزینه Box2D step، raycast/AABB، memory، entity count و active world region اندازه‌گیری نشده است.

## J. ریسک امنیت و یکپارچگی داده

- احتمال invalidation handle/pointer هنگام allocation؛ architecture فعلی برای آن safeguards دارد اما Survival باید policy مستقل و safe داشته باشد.
- collision یا placement client-authoritative بودن، باید server validation شود.
- persistent building/resource ownership نباید فقط از entity pointer یا local test scene state مشتق شود.
- هیچ secret یا credential اضافه نشد.

## K. مشکلات باقی‌مانده و موارد ناشناخته

- world region/coordinate representation.
- physics activation/unload policy.
- determinism و floating-point behavior.
- world-size safety.
- انتقال entity در مرز region.
- exact collision filters برای Survival.
- entity count and capacity.

## L. نتیجه Regression حالت Shooter

هیچ کدی تغییر نکرد؛ بنابراین هیچ regression Shooter اجرایی اجرا نشد.

## M. Branch و Commit/Checkpoint

- Branch: `main`.
- هیچ source file تغییر نکرد.
- تغییرات کاربر قبلی حفظ شد.
- checkpoint/commit برای prompt 005 ایجاد نشد.

## N. پیشنهاد گام بعد

تا تأیید کاربر، PROMPT 006 شروع نشود. PROMPT 006 باید world و map representation را ممیزی کند؛ notamment arena/intercosm/map formats و suitability برای large persistent world.

## O. شواهدی که وضعیت اعلام‌شده را ثابت می‌کنند

- entity pool/allocation/handle sourceها.
- Box2D world, rigid body, fixtures و physics system sourceها.
- collision messages و queries sourceها.
- عدم وجود prototype region physics یا benchmarks در checkout فعلی.
- هیچ source file تغییر نکرد.
