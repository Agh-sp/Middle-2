# PROMPT 004 — ممیزی Renderer و قابلیت‌های گرافیکی

## A. وضعیت

**Partial** — معماری رندر، lighting، particle، texture atlas، FBO و streaming پایه ممیزی شد؛ capabilityهای Weather/day-night، world streaming در مقیاس بزرگ و بودجهٔ سخت‌افزاری تأیید یا اندازه‌گیری نشدند.

این prompt فقط ممیزی معماری است و طبق محدودیت promptهای 1 تا 10 کد تغییر نمی‌دهد.

## B. هدف و محدوده انجام‌شده

- ممیزی Renderer و backend، texture atlas، FBO، lighting/shadows، particles و resource streaming.
- تفکیک قابلیت‌های موجود، missing و UNKNOWN برای استفادهٔ احتمالی Survival.
- بررسی سازگاری با هویت 2D top-down فعلی و نبود placeholder/اثر فرضی.

## C. یافته‌های واقعی با مسیر فایل و نمادها

- `src/augs/graphics/renderer.h`: کلاس `augs::renderer` command-buffers مثلث/خط/special، `render_command_buffer` و dedicated buffers دارد.
- `src/augs/graphics/renderer_backend.h`: `augs::graphics::renderer_backend` backend رندر، blending, stencil, scissor، viewport، FBO/texture draw و screenshot support دارد.
- `src/augs/graphics/fbo.h`: `augs::graphics::fbo` با texture، stencil option و size دارد.
- `src/view/rendering_scripts/illuminated_rendering.h`: ورودی مشترک lighting pipeline شامل camera, FOW, atlas, renderer, frame profiler, FBO/shader, visible entities, particles و light requests است.
- `src/game/components/light_component.h`: مدل point/legacy light، attenuation/flicker و light component موجود است.
- `src/game/cosmos/cosmos_light_settings.h`: ambient color، physical/legacy lights، brighten و sun/point-light shadow settings وجود دارد.
- `src/view/viewables/streaming/viewables_streaming.h`: async/future-based texture atlas/viewables loading، PBO fallback و finalization وجود دارد.
- `src/augs/texture_atlas/atlas_entry.h`: UV/packing metadata برای atlas entries موجود است.
- `src/game/stateless_systems/particles_existence_system.cpp/.h`: particle existence simulation موجود است.
- `src/game/components/continuous_particles.h`: continuous particle components موجود است.
- `src/view/audiovisual_state/audiovisual_state.cpp` و سیستم‌های `src/view/audiovisual_state/systems/`: audiovisual sampling/systems وجود دارد.

قابلیت‌های تأییدشده:

1. Renderer command-buffer 2D.
2. OpenGL backend abstraction و blending/stencil/scissor.
3. Texture atlases و async atlas/viewables streaming.
4. FBO.
5. Point lights، legacy/physical attenuation، ambient lighting و environment/point-light shadows.
6. Particle/continuous particle systems.
7. 2D animation/viewable assets در infrastructure پروژه.

قابلیت‌های عدم‌تأیید یا missing:

- Weather system سطح پروژه در جست‌وجوی هدفمند sourceهای `src/view` و `src/game` تأیید نشد.
- day/night world service در جست‌وجوی هدفمند تأیید نشد؛ sun shadow settings lighting وجود دارد اما چرخهٔ کامل day/night یک capability واحد نیست.
- world/region streaming برای دنیای Survival بزرگ در `viewables_streaming` تأیید نشد؛ این سیستم viewable/atlas loading است، نه proof برای chunk/world partition rendering.
- low/high-end hardware benchmarks موجود نیستند.
- کانتنت/animation budget حرفه‌ای Survival و asset pipeline با مجوز تأیید نشده است.
- کیفیت/هویت بصری حرفه‌ای باید با hard performance gates و asset review بعدی آزموده شود.

## D. تصمیم‌های معماری و دلیل

- Renderer فعلی می‌تواند پایهٔ top-down 2D Survival باشد؛ اما نباید ادعا شود که تمام نیازهای جهان ماندگار را دارد.
- reuse باید بر پایهٔ 2D render primitives، atlas، lighting و particles باشد؛ Survival باید یک prototype streaming جدا داشته باشد تا اثر آن روی world scale و Shooter مشخص شود.
- lighting/shadow capabilities فعلی باید قبل از توسعه محتوا سنجیده شوند؛ وجود settings پایانی را اثبات نمی‌کند که weather یا day/night با world clock هماهنگ است.
- هر shared renderer change باید Shooter regression gate داشته باشد؛ Survival-specific path باید تا حد امکان جدا باشد.

## E. فایل‌های ایجادشده، ویرایش‌شده و حذف‌شده

- ایجادشده: `PROMPT_004_REPORT.md`.
- ویرایش‌شده: هیچ فایل.
- حذف‌شده: هیچ فایل.

## F. دستور Build و خروجی واقعی

هیچ Build اجرا نشد؛ prompt فقط ممیزی است و کد تغییر نمی‌کند.

## G. تست‌های خودکار و نتیجه

هیچ تست خودکار اجرا نشد؛ این prompt source-only است.

## H. تست‌های دستی و نتیجه

- ممیزی source Renderer/backend: انجام‌شده.
- بررسی lighting/shadow: انجام‌شده.
- بررسی particle/atlas/FBO: انجام‌شده.
- اجرای بازی یا benchmark گرافیکی: انجام نشد؛ environment build verification قبلاً نیز Blocked بود.

## I. اثر عملکردی

**Not measured** — هیچ برنامهٔ نمایشی اجرا نشد؛ triangle/draw-call، GPU frame time، RAM، texture memory و FPS اندازه‌گیری نشدند.

## J. ریسک امنیت و یکپارچگی داده

- ریسک visual: assetهای بدون مجوز وارد نشوند.
- ریسک performance: atlas/world streaming برای entity count بزرگ نامعلوم است.
- ریسک integration: Renderer shared changes می‌تواند Shooter را تحت تأثیر قرار دهد.
- هیچ secret یا داده شخصی اضافه/ثبت نشد.

## K. مشکلات باقی‌مانده و موارد ناشناخته

- weather system، day/night system و canonical Survival clock.
- large-world region streaming/render culling.
- کیفیت animation/2D environment و asset pipeline production.
- LOD/stream unloading policy.
- budgets واقعی برای RAM/GPU/draw calls/entity count.
- compatibility lower-end hardware.
- Renderer limits برای world-sizeهای مختلف.

## L. نتیجه Regression حالت Shooter

هیچ کد یا asset تغییری انجام نشد؛ بنابراین نتیجهٔ واقعی regression Shooter توسط این prompt مشخص نشد.

## M. Branch و Commit/Checkpoint

- Branch: `main`.
- هیچ source file یا asset تغییر نکرد.
- تغییرات کاربر قبلی حفظ شد.
- checkpoint/commit برای prompt 004 ایجاد نشد.

## N. پیشنهاد گام بعد

تا تأیید کاربر، PROMPT 005 شروع نشود. PROMT 005 باید Entity/فیزیک/برخورد را ممیزی کند و ثابت کند کدام component/entity/collision primitives برای prototype Survival قابل reuse هستند و کدام match-oriented هستند.

## O. شواهدی که وضعیت اعلام‌شده را ثابت می‌کنند

- شواهد مستقیم در کلاس‌های Renderer/backend/FBO/atlas/viewables streaming.
- شواهد lighting/shadow در light component و cosmos light settings.
- شواهد particle در stateless systems و continuous particle components.
- نبود file-level weather/day-night match در targeted searches؛ این عدم حضور به‌عنوان UNKNOWN، نه capability موجود گزارش شده است.
- هیچ source file یا asset تغییر نکرد.
