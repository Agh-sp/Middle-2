# انتشار تفاضلی لانچر

## ساخت خروجی

از ریشهٔ مخزن روی ویندوزی که .NET 8 SDK و سورس/خروجی کامل بازی را دارد:

```powershell
./launcher/publish-release.ps1 -Configuration Release -GameDirectory ./hypersomnia -OutputDirectory ./publish_new -GameVersion <version> -ReleaseNotesPath ./hypersomnia/release_notes.txt
```

این اجرای عادی `Launcher.exe`، `middleeastdefense2.exe`، `game.zip`، `version.json` و درخت فایل‌های بازی در `publish_new/files/` را می‌سازد. برای انتشار جزئی، ابتدا `publish_new/game.zip` را با نسخهٔ مبنای فعلی همگام کنید، سپس `-SkipZip` بدهید؛ این گزینه بستهٔ ZIP را دوباره نمی‌سازد. در این حالت مقدار `sha256` در manifest تا پایان deploy، هش بستهٔ مبنا است؛ آن را جداگانه روی سرور کپی نکنید.

## اعمال delta روی سرور با SSH

```powershell
./launcher/deploy-delta.ps1 -PublishDirectory ./publish_new -RemoteHost user@your-server -SshKeyPath ~/.ssh/id_ed25519
```

اسکریپت manifest فعلی را از URL عمومی می‌خواند، SHA-256ها را با `publish_new/files` مقایسه می‌کند و فقط فایل‌های تغییرکرده/جدید (به‌علاوهٔ لانچر در صورت تغییر) را به سرور می‌فرستد. روی سرور، فایل‌های حذف‌شده از بسته و `files/` پاک می‌شوند، فایل‌های جدید به `game.zip` با `zip -u` اعمال می‌شوند و هش نهایی ZIP در manifest محاسبه می‌شود. `Launcher.exe` و سپس `version.json` نهایی جایگزین می‌شوند.

اگر اسکریپت را مستقیماً روی خود سرور اجرا می‌کنید، `-RemoteHost` را ندهید و `publish_new` را روی سرور در دسترس قرار دهید؛ به `pwsh`، `tar`، `zip` و Python 3 نیاز است. برای اولین انتشار، پوشهٔ کامل `publish_new/files/` را یک‌بار به `/srv/middleeastdefense2/downloads/files/` کپی کنید و `game.zip`، `Launcher.exe` و `version.json` را نیز کامل منتشر کنید. workflow هم پوشهٔ repair را با نام artifact `MD2-per-file-payload` نگه می‌دارد. برای اولین انتشار یا وقتی ZIP مبنا روی سرور موجود نیست، از انتشار کامل استفاده کنید، نه delta.
