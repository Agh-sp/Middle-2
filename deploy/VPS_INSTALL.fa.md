# راه‌اندازی VPS — Middle East Defense 2

> این تنظیمات از پورت‌های TCP محلی 8000 (Signaling)، 8410/8420 (HTTP Masterserver)، UDP 8430–8433 (فرمان Masterserver)، UDP 27015 (بازی) و UDP 9000–9050 (WebRTC) استفاده می‌کنند. پورت‌های TCP وب Nginx یعنی 80/443 تغییر نمی‌کنند. پورت 8765 و مسیرهای `/`, `/w0/`, `/w1/` دست‌نخورده می‌مانند.
>
> **توجه:** لازم است ایمیج Docker حاوی build این شاخه باشد تا `only_official_servers` شناخته شود. ایمیج upstream موجود در compose ممکن است این patch را نداشته باشد؛ قبل از بالا آوردن نهایی، آن را با ایمیجی که از کد این شاخه ساخته شده جایگزین و تست کنید. هرگز با ایمیج upstream فرض نکنید فیلتر رسمی فعال است.

## 1) بررسی اولیه

```bash
sudo ss -tulpn
sudo nginx -t
sudo systemctl is-active nginx
sudo docker compose version
```

اگر هر یک از پورت‌های 8000, 8410, 8420, 8430–8433, 27015 یا 9000–9050 اشغال است، قبل از ادامه پورت‌های compose، `deploy/masterserver.json` و server config را هماهنگ تغییر دهید.

## 2) پوشهٔ دانلود و assets انتشار

دستورها از ریشهٔ clone این repository اجرا می‌شوند. اگر Release با tag ثابت `latest` ساخته شده باشد:

```bash
sudo install -d -m 0755 /srv/middleeastdefense2/downloads
sudo chown -R "$USER":"$USER" /srv/middleeastdefense2
cd /path/to/Middle-2
for f in game.zip Launcher.exe version.json; do
  curl --fail --location --retry 3 "https://github.com/Agh-sp/Middle-2/releases/download/latest/$f" \
    --output "/srv/middleeastdefense2/downloads/$f"
done
sudo chmod 0644 /srv/middleeastdefense2/downloads/{game.zip,Launcher.exe,version.json}
```

## 3) Nginx — تغییر محدود و قابل بازگشت

ابتدا نسخهٔ پشتیبان بگیرید. فایل `deploy/nginx-middleeastdefense2.conf` را **داخل همان `server {}` مربوط به 443**، پیش از `location /` اضافه کنید؛ locationهای فعلی را حذف یا جایگزین نکنید.

```bash
sudo cp -a /etc/nginx/sites-enabled/middleeastdefense.ir \
  "/etc/nginx/sites-enabled/middleeastdefense.ir.bak.$(date +%Y%m%d-%H%M%S)"
sudoedit /etc/nginx/sites-enabled/middleeastdefense.ir
sudo nginx -t && sudo systemctl reload nginx
```

سپس چک کنید:

```bash
curl -I https://middleeastdefense.ir/middleeastdefense2/downloads/Launcher.exe
curl -fsS https://middleeastdefense.ir/middleeastdefense2/api/server_list_json
```

اولی باید فایل را برگرداند؛ دومی ممکن است قبل از وجود heartbeat، آرایهٔ خالی باشد. اگر `nginx -t` شکست خورد، reload نکنید و از فایل `.bak.*` بازیابی کنید.

## 4) ساخت کلید اختصاصی و ثبت کلید عمومی

کلید خصوصی در volume سرور Dedicated ساخته و نگهداری می‌شود؛ **آن را منتشر یا در Git commit نکنید.** فقط کلید عمومی 64-رقمی در `official_servers` قرار می‌گیرد. از ریشهٔ repo:

```bash
mkdir -p vps/dedicated-user vps/masterserver-user/conf.d vps/official_servers
chmod 700 vps/dedicated-user
# ساخت جفت‌کلید در volume دائمی و چاپ فقط public key روی stdout:
docker compose run --rm dedicated-server --print-server-key | tee /tmp/md2-public-key.txt
PUBKEY=$(grep -E '^[0-9a-fA-F]{64}$' /tmp/md2-public-key.txt | tail -n1)
test "${#PUBKEY}" -eq 64 || { echo 'کلید عمومی استخراج نشد؛ متوقف شد.'; exit 1; }
printf '%s\n' "$PUBKEY" > vps/official_servers/middleeastdefense2
chmod 0644 vps/official_servers/middleeastdefense2
```

بررسی کنید که فایل private key تنها در `vps/dedicated-user` بماند و در آن directory ماندگار باشد. Masterserver پوشهٔ کلید عمومی را read-only می‌خواند و با `only_official_servers: true` سرورهای فاقد کلید ثبت‌شده را از فهرست‌های JSON و binary حذف می‌کند.

## 5) سرویس‌ها و فایروال

پس از آن‌که image حاوی patch همین شاخه در دسترس باشد، از ریشهٔ repo:

```bash
docker compose pull
docker compose up -d
sudo ufw allow 22/tcp
sudo ufw allow 80,443/tcp
sudo ufw allow 8430:8433/udp
sudo ufw allow 27015/udp
sudo ufw allow 9000:9050/udp
sudo ufw status
```

TCPهای 8000، 8410 و 8420 فقط روی loopback publish شده‌اند و از Nginx قابل دسترسی‌اند؛ برایشان rule عمومی firewall اضافه نکنید. UDP 8430–8433 برای heartbeat/فرمان Masterserver و UDP 9000–9050 برای WebRTC لازم‌اند. تست وضعیت:

```bash
docker compose ps
docker compose logs --tail=100 masterserver dedicated-server
sudo ss -tulpn | grep -E ':(8000|8410|8420|8430|8431|8432|8433|27015|9000)\\b'
```

اگر VPS از UFW استفاده نمی‌کند، ruleهای معادل را در firewall همان provider اعمال کنید. پیش از فعال‌کردن UFW روی سرور remote، مطمئن شوید SSH/22 مجاز است.

## بازگشت Nginx

برای بازگشت، فایل `.bak.*` که در مرحلهٔ 3 ساخته شد را به نام اصلی برگردانید، `sudo nginx -t` و سپس reload کنید. مسیر `/middleeastdefense2/downloads/` روی فضای سایت موجود proxy نمی‌شود و فقط از `/srv/middleeastdefense2/downloads/` فایل سرو می‌کند.
