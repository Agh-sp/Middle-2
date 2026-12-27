# راهنمای بیلد، انتشار و استقرار Middle East Defense 2

این سند نقطهٔ شروع مشترک برای توسعه‌دهندگان و دستیارهای کدنویسی است. دستورهای Windows برای سیستم توسعه‌دهنده‌اند؛ دستورهای Docker/Nginx/firewall فقط روی Ubuntu VPS اجرا می‌شوند. قبل از اجرای دستورهای زیر وضعیت Git و سرویس‌های VPS را بررسی کنید.

> **وضعیت اعتبار:** دستورهای بیلد Windows با ساختار repository هماهنگ شده‌اند. مسیر Nginx و طرح پورت‌ها با فایل‌های `deploy/nginx-middleeastdefense2.conf` و `docker-compose.yaml` هم‌راستا هستند. با این حال، Dockerfile محلی برای ساخت headless و build واقعی لانچر/سرور باید روی محیط هدف تست شوند؛ تا زمان تست موفق، اجرای production را قطعی فرض نکنید. ایمیج upstream `ghcr.io/teamhypersomnia/hypersomnia-server:latest` شامل تغییرات اختصاصی این fork، از جمله `only_official_servers`، تضمین‌شده نیست.

## 1. قوانین و درس‌آموخته‌ها

- در clone تازه، ساب‌ماژول‌ها را با `git submodule update --init --recursive` دریافت کنید. این مورد برای CMake و ابزار Introspector مهم است.
- Build کلاینت Windows و `dotnet publish` را در Windows اجرا کنید؛ دستورات Docker، Nginx و firewall فقط روی VPS.
- روی branch ادغام‌شده یا بسته‌شده تغییر ندهید. از شاخهٔ فعال جدید استفاده کنید و قبل از جابه‌جایی، `git status --short` را بررسی کنید.
- فایل `src/application/masterserver/masterserver_settings.h` توسط Introspector پردازش می‌شود. برای جلوگیری از تفسیر اشتباه، کنار فیلدهای introspected کامنت متادیتای ناشناخته اضافه نکنید. اگر Introspector خطای header داد، ابتدا کامنت تازهٔ همان struct را بردارید و build را دوباره اجرا کنید.
- در استقرار عمومی، فقط کلید **عمومی** سرور در `official_servers_dir` قرار می‌گیرد. فایل private key هرگز نباید در Git، Release، وب‌سایت یا پیام‌ها قرار گیرد.
- portهای مورد استفاده در نمونه: TCP داخلی Masterserver HTTP `8420` و fallback `8410`؛ TCP داخلی signaling `8000`؛ UDP Masterserver command `8430-8433`؛ UDP بازی `27015`؛ WebRTC UDP `9000-9050`. قبل از اجرا با `ss -tulpn` بررسی کنید که تداخلی نباشد.
- پورت‌های 80/443 و Nginx فعلی دست‌نخورده می‌مانند. API/download/signaling از مسیرهای اختصاصی `/middleeastdefense2/...` استفاده می‌کنند تا با `/`, `/w0/`, `/w1/` تداخل نکنند.

## 2. Build بازی Windows

در CMD ویندوز، از پوشهٔ repository:

```cmd
cd /d F:\AZGAME\Middle-2-test
git status --short
git submodule update --init --recursive
cmake --build build\win64-clang --parallel 4
```

خروجی اصلی در build فعلی `build\win64-clang\middleeastdefense2.exe` است. اگر CMake خروجی دیگری اعلام کرد، از همان مسیر build استفاده کنید؛ فایل اجرایی را به `hypersomnia\middleeastdefense2.exe` کپی کنید تا کنار محتوای بازی بسته‌بندی شود:

```cmd
copy /Y build\win64-clang\middleeastdefense2.exe hypersomnia\middleeastdefense2.exe
```

برای اجرای بازی از پوشه‌ای که `default_config.json` و `content` دارد استفاده کنید؛ اجرای exe از پوشهٔ اشتباه ممکن است باعث پیدا نشدن فایل‌های config/content شود.

## 3. ساخت لانچر و بستهٔ بازی

نیاز به .NET 8 SDK روی Windows دارید. پروژه در `launcher/Launcher.csproj` است. لانچر نسخه را از `version.json`، بازی را از `game.zip` می‌گیرد، SHA-256 را بررسی می‌کند، استخراج می‌کند و `middleeastdefense2.exe` را اجرا می‌کند.

```powershell
cd F:\AZGAME\Middle-2-test
dotnet --info
dotnet publish launcher\Launcher.csproj -c Release -r win-x64 --self-contained true -o publish\launcher
```

بستهٔ `game.zip` باید executable و همهٔ فایل‌های runtime/content لازم را داشته باشد. نمونهٔ بسته‌بندی (محتویات `hypersomnia` را بررسی کنید تا build یا cache محلی ناخواسته در archive نرود):

```powershell
New-Item -ItemType Directory -Force publish | Out-Null
Compress-Archive -Path 'hypersomnia\*' -DestinationPath 'publish\game.zip' -Force
$h = (Get-FileHash 'publish\game.zip' -Algorithm SHA256).Hash.ToLower()
@{ version = (Get-Date -Format 'yyyy.MM.dd.HHmm'); sha256 = $h; gameZip = 'game.zip' } |
  ConvertTo-Json | Set-Content 'publish\version.json' -Encoding UTF8
Copy-Item 'publish\launcher\Launcher.exe' 'publish\Launcher.exe' -Force
```

پیش از انتشار روی VM/Windows تمیز تست کنید: دانلود، هش نامعتبر، extract، به‌روزرسانی از نسخهٔ قدیمی و اجرای بازی. اگر SDK/runtime یا خطای publish ظاهر شد، آن را در CI اصلاح کنید؛ صرف وجود `.csproj` به‌تنهایی اثبات build موفق نیست.

## 4. انتشار GitHub و انتقال assets

Workflow ویندوز در `.github/workflows/Windows_build.yml` برای push به `main` پیکربندی شده تا `game.zip`, `Launcher.exe`, `version.json` را در Release tag ثابت `latest` بارگذاری کند. ابتدا در GitHub Actions موفقیت کامل job و وجود سه asset را تأیید کنید.

روی VPS پوشه را بسازید و assets را از Release عمومی دریافت کنید:

```bash
sudo install -d -m 0755 /srv/middleeastdefense2/downloads
sudo chown -R "$USER":"$USER" /srv/middleeastdefense2
for f in game.zip Launcher.exe version.json; do
  curl --fail --location --retry 3 \
    "https://github.com/Agh-sp/Middle-2/releases/download/latest/$f" \
    --output "/srv/middleeastdefense2/downloads/$f"
done
sudo chmod 0644 /srv/middleeastdefense2/downloads/{game.zip,Launcher.exe,version.json}
```

**نکته:** URL بالا زمانی کار می‌کند که tag/release `latest` و assets واقعاً در GitHub موجود باشند. قبل از بارگذاری روی VPS با `curl -I` یا صفحهٔ Releases بررسی کنید.

## 5. Nginx

نمونهٔ locationهای کامل در `deploy/nginx-middleeastdefense2.conf` است. بلوک‌ها باید **داخل server block HTTPS موجود** دامنه `middleeastdefense.ir` قرار گیرند؛ locationهای موجود `/`, `/w0/`, `/w1/` و تنظیم‌های Certbot را حذف یا جایگزین نکنید. مسیرهای مورد انتظار:

- `/middleeastdefense2/downloads/` → alias به `/srv/middleeastdefense2/downloads/`
- `/middleeastdefense2/api/server_list_json` → `127.0.0.1:8420` با حذف prefix API
- `/middleeastdefense2/signaling` → WebSocket به `127.0.0.1:8000`

روش امن و دستی:

```bash
sudo ss -tulpn
sudo nginx -t
sudo cp -a /etc/nginx/sites-enabled/middleeastdefense.ir \
  "/etc/nginx/sites-enabled/middleeastdefense.ir.bak.$(date +%Y%m%d-%H%M%S)"
sudoedit /etc/nginx/sites-enabled/middleeastdefense.ir
sudo nginx -t && sudo systemctl reload nginx
```

افزودن snippet با script خودکار باید فقط پس از backup، و با assert/بازبینی diff انجام شود. اگر `nginx -t` fail شد reload نکنید؛ backup را بازیابی و دوباره validate کنید.

تست endpointها (endpoint صحیح فهرست JSON این است، نه ریشهٔ دامنه):

```bash
curl -I https://middleeastdefense.ir/middleeastdefense2/downloads/Launcher.exe
curl -fsS https://middleeastdefense.ir/middleeastdefense2/api/server_list_json
```

پاسخ فهرست می‌تواند قبل از heartbeat معتبر، آرایهٔ خالی باشد. تست HTTP به‌تنهایی WebSocket را تأیید نمی‌کند.

## 6. Docker، Masterserver و Dedicated Server

Compose نمونه در `docker-compose.yaml` است. آن به image `ghcr.io/teamhypersomnia/hypersomnia-server:latest` اشاره می‌کند؛ **این image لزوماً patch این repository را ندارد**. برای enforce کردن `only_official_servers` لازم است image از کد همین repository ساخته و در Compose استفاده شود. فایل build پیشنهادی `Dockerfile.local` که در یادداشت‌های deployment مطرح شده باید پیش از production با CMake presets/options و نام executable واقعی همین repository تصحیح و تست شود. `HEADLESS=1`, dependency list, output paths و runtime libraries نباید بدون تأیید build log فرض شوند. همچنین `COPY /src/build/*` ممکن است executable و dependencyهای لازم را درست انتخاب نکند.

پس از داشتن image معتبر حاوی patch:

1. روی VPS پورت‌ها را بررسی کنید:

   ```bash
   sudo ss -tulpn
   sudo docker compose version
   sudo nginx -t
   ```

2. repository و submodules را به‌روز کنید. از checkout/merge کورکورانه روی working tree دارای تغییرات محلی خودداری کنید:

   ```bash
   cd /opt/Middle-2
   git status --short
   git fetch origin
   git switch main
   git pull --ff-only origin main
   git submodule update --init --recursive
   ```

3. دایرکتوری‌ها و کلید عمومی را بسازید. private key در volume دائمی Dedicated Server ساخته می‌شود:

   ```bash
   mkdir -p vps/dedicated-user vps/masterserver-user/conf.d vps/official_servers
   chmod 700 vps/dedicated-user
   docker compose run --rm dedicated-server --print-server-key | tee /tmp/md2-public-key.txt
   PUBKEY=$(grep -E '^[0-9a-fA-F]{64}$' /tmp/md2-public-key.txt | tail -n1)
   test "${#PUBKEY}" -eq 64 || { echo 'Public key was not captured'; exit 1; }
   printf '%s\n' "$PUBKEY" > vps/official_servers/middleeastdefense2
   chmod 0644 vps/official_servers/middleeastdefense2
   ```

   اگر key استخراج نشد، متوقف شوید و logs/path اجرای executable را بررسی کنید. private key را چاپ/منتشر نکنید.

4. فقط پس از ساخت image اختصاصی، `docker compose build` و تنظیم image را اجرا کنید. سپس بررسی کنید که تنظیمات `deploy/masterserver.json` و `deploy/server-network.json` در `conf.d` واقعاً بارگذاری شده‌اند:

   ```bash
   docker compose config
   docker compose up -d
   docker compose ps
   docker compose logs --tail=100 masterserver dedicated-server
   ```

### Dockerfile.local پیشنهادی نیازمند اعتبارسنجی

یک multi-stage Dockerfile خام از Ubuntu و نصب چند package کافی بودن dependencies این پروژه را تضمین نمی‌کند. از workflow headless موجود (`.github/workflows/LinuxHeadless_build.yml` و `cmake/linux_actions/`) به‌عنوان منبع سازگار برای options/dependencies استفاده کنید. پیش از تغییر production Compose، این موارد باید در Docker build اثبات شوند:

- CMake configure با `HEADLESS=1` و options پشتیبانی‌شدهٔ همین repo موفق است.
- executable واقعی و تمام runtime assets/content کپی می‌شوند.
- اجرای container با `--masterserver` و اجرای Dedicated Server هر دو موفق است.
- تغییر `only_official_servers` در فهرست binary و JSON واقعاً اثر دارد.
- private key در volume پایدار ساخته می‌شود و پس از recreate کانتینر باقی می‌ماند.

## 7. Firewall و وضعیت

پیش از فعال کردن UFW روی SSH، پورت 22 را مجاز کنید. وب 80/443 موجود را حفظ کنید:

```bash
sudo ufw allow 22/tcp
sudo ufw allow 80,443/tcp
sudo ufw allow 8430:8433/udp
sudo ufw allow 27015/udp
sudo ufw allow 9000:9050/udp
sudo ufw status
```

TCPهای 8000, 8410, 8420 در Compose فقط روی loopback publish شده‌اند؛ برای آن‌ها inbound عمومی باز نکنید. در صورت استفاده از firewall ارائه‌دهندهٔ VPS، UDPهای لازم را آنجا نیز مجاز کنید.

```bash
docker compose ps
sudo ss -tulpn | grep -E ':(8000|8410|8420|8430|8431|8432|8433|27015|9000)\\b'
curl -fsS https://middleeastdefense.ir/middleeastdefense2/api/server_list_json
```

## 8. خطاهای رایج و بازیابی

- **Introspector-generator failed processing header:** کامنت تازهٔ بالای فیلدهای `GEN INTROSPECTOR` را حذف کنید؛ سپس دوباره `cmake --build build\win64-clang --parallel 4` اجرا کنید.
- **`git fetch origin <branch>`: couldn't find remote ref:** نام branch ممکن است بسته/حذف شده باشد. `git fetch --all --prune`, `git branch -r` و GitHub branch/PR را بررسی کنید. merge کردن `FETCH_HEAD` پس از fetch ناموفق، راه‌حل نیست.
- **Nginx 404 روی فایل‌ها:** مسیر alias باید با slash پایانی هماهنگ باشد و فایل‌ها در `/srv/middleeastdefense2/downloads/` باشند؛ بعد از ویرایش `nginx -t`.
- **API خالی/خطای proxy:** ابتدا `docker compose ps`, logs و listener محلی `127.0.0.1:8420` را بررسی کنید؛ سپس آدرس دقیق `/middleeastdefense2/api/server_list_json` را تست کنید، نه `/`.
- **سرور در فهرست نیست:** بررسی کنید Dedicated Server به `middleeastdefense.ir:8430` heartbeat می‌فرستد، UDP 8430-8433 باز است و public key در registry با همان key سرور تطبیق دارد. `only_official_servers=true` هر کلید ثبت‌نشده را از فهرست حذف می‌کند.
- **signaling/WebRTC ناموفق:** مسیر WebSocket `/middleeastdefense2/signaling`، TLS Nginx، upstream TCP 8000 و UDP بازهٔ WebRTC را جداگانه بررسی کنید.
- **Compose image upstream است:** وجود سرویس Up به معنای اجرای کد سفارشی نیست؛ image tag/digest و پشتیبانی `only_official_servers` را تأیید کنید.
- **Rollback Nginx:** فایل backup را به مسیر اصلی برگردانید، `sudo nginx -t` و سپس reload انجام دهید.

## 9. انتشار نسخه‌های بعدی

در workflow فعلی، هدف انتشار Release ثابت `latest` است. پس از هر push روی `main`، Actions را بررسی و وجود سه asset را تأیید کنید. برای استقرار روی VPS assets را دوباره از GitHub Release دانلود کنید؛ از آپلود دستی ناقص یا `version.json` دارای SHA قدیمی خودداری کنید. بعد از تغییر کد server، تنها پس از ساخت و تست image سفارشی، image را rebuild و سرویس‌ها را با `docker compose up -d` جایگزین کنید.

## 10. مرجع مشخصات VPS و قواعد دائمی

مقادیر زیر بر اساس اطلاعات اپراتور ثبت شده‌اند؛ پیش از هر تغییر production، پورت‌ها و فایل فعال را دوباره بررسی کنید:

- OS اعلام‌شده: Ubuntu؛ IP اعلام‌شده: `188.212.97.74`؛ دامنه: `middleeastdefense.ir` با Nginx و Certbot.
- سایت فعلی از TCPهای `80/443` استفاده می‌کند و اپراتور از سرویس‌های دیگر روی `3000`, `3001`, `3002`, `8765` خبر داده است. این مسیرها و سرویس‌ها نباید تغییر کنند.
- محل assets روی VPS: `/srv/middleeastdefense2/downloads/`; آدرس عمومی مستقیم نمونه: `https://middleeastdefense.ir/middleeastdefense2/downloads/Launcher.exe` (همین الگو برای `game.zip` و `version.json`).
- **فهرست سرورها root دامنه نیست.** کانفیگ فعلی کلاینت endpoint دقیق `https://middleeastdefense.ir/middleeastdefense2/api/server_list_json` را مصرف می‌کند؛ Nginx این prefix را به HTTP listener پورت `8420` می‌فرستد. استفاده از `https://middleeastdefense.ir/` برای تست API غلط است، چون `/` متعلق به سایت اصلی است.
- WebSocket signalling: `wss://middleeastdefense.ir/middleeastdefense2/signaling` → upstream TCP loopback `8000`.
- پورت‌های مختص بازی: UDP `27015`, UDP `8430-8433` و UDP `9000-9050`. TCP Masterserver `8410/8420` و signalling `8000` فقط loopback/Nginx هستند. هیچ rule برای بازکردن عمومی TCPهای داخلی اضافه نکنید.
- `official_servers_dir` فقط کلید public را می‌خواند؛ کلید خصوصی با نام `server.key` در `KEYS_DIR` ذخیره می‌شود (نه لزوماً `vps/dedicated-user/.keys/`). مسیر دقیق را از config و `all_paths.h`/log همان build تأیید کنید. public key که `--print-server-key` چاپ می‌کند، 64 hex کاراکتر است و فایل رجیستری باید همان را داشته باشد.
- مالکیت volume را با UID/GID واقعی image اجراشونده تعیین کنید؛ `999:999` را بدون بررسی `docker run ... id` یا metadata image، قانون قطعی فرض نکنید.
- Docker image باید ثابت و تست‌شده باشد. نام image upstream، `pull_policy: daily`، environment variableهای FUSE یا override فرمان را بدون بررسی Dockerfile/entrypoint همان image تغییر ندهید. در Dockerfile موجود این repo، command نمونه `./Hypersomnia-Headless.AppImage --appimage-extract-and-run` است؛ `APPIMAGE_EXTRACT_AND_RUN=1` فقط وقتی معتبر است که entrypoint image آن را پشتیبانی کند. این نکته جایگزین هشدار image upstream و فیلتر `only_official_servers` نیست.
- در C# از explicit `using`ها استفاده کنید اگر implicit usings غیرفعال‌اند؛ پروژهٔ فعلی را با `dotnet publish ... --self-contained true` در Windows/CI واقعاً build کنید. `using` به‌تنهایی تضمین‌کنندهٔ build نیست.
- Workflow انتشاری روی push به `main` می‌سازد و Release `latest` را به‌روزرسانی می‌کند؛ این با استقرار دستی assets روی VPS یکی نیست. برای نسخهٔ بعدی اول CI/Release را بررسی کنید، سپس assetها را با همان نام‌ها به پوشهٔ downloads منتقل کنید. `docker compose up -d` فقط وقتی لازم است که image/config سرور تغییر کرده باشد.
