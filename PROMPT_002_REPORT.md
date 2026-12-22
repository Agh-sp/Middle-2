# PROMPT 002 — بررسی سیستم ساخت و وابستگی‌ها

## A. وضعیت

**Partial** — ممیزی CMake/dependency و تلاش‌های build انجام شد. یک clean Windows configure با Visual Studio/LLVM/OpenSSL تنظیم شد، اما verification build کامل به دلیل خطاهای CMake در release flagها و environment-dependent dependencies ناموفق باقی ماند.

این مرحله طبق محدودیت promptهای 1 تا 10 فقط بررسی معماری است و بدون تغییر کد انجام شد.

## B. هدف و محدوده انجام‌شده

- بررسی CMake targets، switches، source groups، وابستگی‌های خارجی، شرایط headless/network و مسیر build فعلی.
- مقایسه سندهای قبلی با checkout فعلی.
- بررسی dirty worktree و تأثیر احتمالی تغییرات کاربر بر build.
- تلاش build در configuration موجود و ثبت خروجی واقعی.

## C. یافته‌های واقعی با مسیر فایل و نمادها

- `CMakeLists.txt:2115-2171`: یک executable اصلی `Hypersomnia` ساخته می‌شود؛ برای MSVC با `WIN32` یا console، برای سایر پلتفرم‌ها حالت عادی.
- `CMakeLists.txt:2145-2151`: source list اصلی از `HYPERSOMNIA_CPPS`, `HYPERSOMNIA_TRIVIAL_3RDPARTY_CPPS` و `HYPERSOMNIA_BOX2D_CPPS` ساخته می‌شود.
- `CMakeLists.txt:150-270`: گزینه‌های build شامل `HEADLESS`, `HYPERSOMNIA_BARE`, `BUILD_OPENAL`, `BUILD_OPENGL`, `BUILD_NETWORKING`, `BUILD_MASTERSERVER`, `BUILD_NATIVE_SOCKETS`, `BUILD_WEBRTC`, `BUILD_OPENSSL`, `BUILD_WINDOW_FRAMEWORK`, `BUILD_UNIT_TESTS`, `BUILD_TEST_SCENES`, و گزینه‌های `USE_SYSTEM_*`.
- `CMakeLists.txt:563-584`: وقتی `BUILD_NETWORKING` فعال باشد، `server_setup.cpp` و adapterهای شبکه به build اضافه می‌شوند؛ crash recovery فقط در `HEADLESS` به source list اضافه می‌شود.
- `CMakeLists.txt:586-604`: در `HAS_HEAD`, client setup و GUIهای client به build اضافه می‌شوند.
- `CMakeLists.txt:1888`: `streflop` به‌عنوان subdirectory ساخته می‌شود.
- `CMakeLists.txt:1954-1982`: وابستگی‌های اختیاری/سیستمی شامل BLAKE3 و Freetype بررسی می‌شوند.
- `CMakeLists.txt:2286-2315`: OpenSSL و OpenGL وابستگی‌های لینک/پیدا‌شده هستند.
- `CMakeLists.txt:2409-2413`: LibDataChannel به‌عنوان system package یا vendored 3rdparty بررسی می‌شود.
- `CMakeLists.txt:2528-2544`: libsodium جست‌وجو و به target لینک می‌شود.
- `CMakeLists.txt:2544`: `Hypersomnia` به libraryهای تجمیع‌شده `${HYPERSOMNIA_LIBS}` لینک می‌شود.
- `CMakeLists.txt:1132-1198`: generatorهای Introspector/version به‌عنوان ابزارهای build یا در web pre-build مدیریت می‌شوند.
- `BUILDING.md`: پروژه برای build عمدتاً به Clang/MSVC، CMake، Ninja، LLVM و وابستگی‌های پلتفرم متکی است.
- `Dockerfile` و `docker-compose.yaml`: سرویس dedicated server فعلی و mount volume را ارائه می‌کنند، اما یک target independent Survival C++ تأیید نشده.
- هیچ target executable مستقل `SurvivalServer` یا DB-native target در ساخت فعلی پیدا نشد.
- هیچ database C++ dependency مثل SQLite/PostgreSQL driver در CMake اصلی تأیید نشد.

## D. تصمیم‌های معماری و دلیل

- حفظ یک target اصلی `Hypersomnia` در ابتدا کم‌ریسک‌ترین گزینه برای حفاظت Shooter است؛ اضافه کردن server مستقل باید به‌عنوان target/process جدا و با dependencies صریح طراحی شود، نه با toggleهای پنهان در `server_setup`.
- `HEADLESS` فعلی یک variant of the same executable است و proof برای process/ownership independent نیست.
- قبل از انتخاب DB/library، یک prototype جدا و بدون injection غیرضروری به target Shooter باید اجرا شود.
- وابستگی‌های common فقط بعد از استخراج صریح و ADR نباید به Shooting/Survival coupling خودکار اضافه شوند.
- dirty tracked changes در CMake و streflop نباید توسط ممیزی بازنویسی شوند؛ برای verification باید از آن‌ها آگاهانه و بدون پاک کردن استفاده شود.

## E. فایل‌های ایجادشده، ویرایش‌شده و حذف‌شده

- ایجادشده: `PROMPT_002_REPORT.md`.
- ویرایش‌شده: هیچ فایل.
- حذف‌شده: هیچ فایل.

## F. دستور Build و خروجی واقعی

تلاش انجام‌شده:

```powershell
$env:Path='C:\Program Files\LLVM\bin;' + $env:Path
cmake --build build/win64-clang --target Hypersomnia -j 1
```

خروجی واقعی:

```text
CMake Error: The current CMakeCache.txt directory F:/AZGAME/Hypersomnia-master/build/win64-clang/CMakeCache.txt
is different than the directory c:/Users/Aftab shargh/OneDrive/Desktop/Azgame/Hypersomnia-master/build/win64-clang
where CMakeCache.txt was created.

ninja: error: loading 'build.ninja': The system cannot file the file specified.
```

نتیجه: Build verification اجرا نشد؛ cache build موجود به مسیر قبلی دیگران اشاره می‌کند و برای checkout فعلی stale است.

یک clean configure جدید نیز انجام شد:

```text
Visual Studio 18 vcvars64
C:/Program Files/LLVM/bin/clang-cl.exe
C:/Program Files/LLVM/bin/lld-link.exe
C:/Program Files/OpenSSL-Win64
CMake 4.4 / Ninja
```

Configure dependency discovery تا OpenGL/GLFW/OpenSSL/Networking ادامه یافت، اما متوقف شد و هیچ ninja build target نهایی ساخته نشد.
خطاهای گزارش‌شده در CMake 4.4:

```text
CMakeLists.txt:1442: string sub-command REPLACE requires at least four arguments.
CMakeLists.txt:1481: string sub-command REPLACE requires at least four arguments.
CMakeLists.txt:1482: string sub-command REPLACE requires at least four arguments.
```

این خطاها در متغیرهای release flagهای خالی در configuration فعلی مشاهده شدند و هیچ تغییر CMake برای رفع آن‌ها در scope معماری این prompt انجام نشد.

## G. تست‌های خودکار و نتیجه

- هیچ تست اجرا نشد؛ این مرحله code تغییر نمی‌دهد و build موجود قابل invocation نبود.
- CMake/unit-test optionها شناسایی شدند، اما یک portable/قابل‌اعتماد test command از checkout فعلی تأیید نشد.

## H. تست‌های دستی و نتیجه

- بررسی `CMakeLists.txt`, `BUILDING.md`, Docker/deployment و وضعیت Git: انجام‌شده.
- بررسی toolchain: `cmake.exe` و `ninja.exe` پیدا شدند؛ `clang-cl.exe` در `C:\Program Files\LLVM\bin` وجود دارد؛ Visual Studio 2022 script/toolchain در مسیرهای استاندارد بررسی‌شده پیدا نشد.
- Build directory قدیمی: ناموفق و علت مشخص ثبت شد.

## I. اثر عملکردی

**Not measured** — هیچ کد یا configuration repository تغییر نکرد و build قابل‌اعتماد انجام نشد.

## J. ریسک امنیت و یکپارچگی داده

- استفاده از stale CMake cache می‌تواند configuration اشتباه یا binary اشتباه بسازد.
- dirty CMake و streflop changes می‌توانند build را تحت تأثیر قرار دهند؛ نباید آن‌ها به‌عنوان baseline تمیز تفسیر شوند.
- افزودن DB/library باید supply-chain، licensing، ABI/platform و backup behavior را قبل از integration ارزیابی کند.
- هیچ secret/credential جدیدی اضافه نشد.

## K. مشکلات باقی‌مانده و موارد ناشناخته

- toolchain کامل Windows (Visual Studio SDK/headers/libraries) در محیط فعلی تأیید نشده است.
- build directories فعلی از مسیرهای قبلی هستند و باید در checkout جدید با محیط معتبر reconfigure شوند.
- exact CI/test workflow برای checkout فعلی باید جداگانه بررسی شود.
- database dependency و target independent Survival وجود ندارد یا UNKNOWN است.
- وابستگی‌های third-party و نسخه‌های دقیق در حالت system/vendored باید هنگام implementation تثبیت شوند.

## L. نتیجه Regression حالت Shooter

هیچ regression test اجرا نشد چون build قابل invocation نبود؛ هیچ کدی تغییر نکرد. اثر هیچ‌یک از تغییرات architecture پیشنهادی بر Shooter هنوز آزمایش نشده است.

## M. Branch و Commit/Checkpoint

- Branch: `main`.
- remote/local: هم‌سطح در بررسی قبلی.
- تغییرات tracked قبلی:
  - `CMakeLists.txt`
  - `src/3rdparty/streflop/CMakeLists.txt`
  - `src/3rdparty/streflop/FPUSettings.h`
- تغییرات untracked قبلی حفظ شدند.
- هیچ‌یک از تغییرات کاربر پاک یا بازنویسی نشد.
- `PROMPT_001_REPORT.md` و `PROMPT_002_REPORT.md` در وضعیت untracked هستند مگر اینکه کاربر آن‌ها را stage/commit کند.
- checkpoint/commit برای این prompt ایجاد نشد.

## N. پیشنهاد گام بعد

تا تأیید کاربر، PROMPT 003 شروع نشود. اگر ادامه دهد، ابتدا فقط اگر محیط ساخت قابل تأمین باشد یک clean build configuration خارج از worktree/source یا در مسیر جدید بررسی شود؛ در غیر این صورت محدودیت toolchain صریحاً Blocked بماند.

## O. شواهدی که وضعیت اعلام‌شده را ثابت می‌کنند

- switches و target اصلی مستقیماً در `CMakeLists.txt` تأیید شدند.
- sourceهای networking و headless در CMake trace شدند.
- build attempt خروجی واقعی stale cache را نشان داد.
- dirty changes tracked مستقیماً با `git diff` بررسی شدند.
- هیچ source file در این prompt تغییر نکرد.
