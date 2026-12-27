using System.Diagnostics;
using System.IO.Compression;
using System.Net;
using System.Security.Cryptography;
using System.Text.Json;
using System.Windows.Forms;

ApplicationConfiguration.Initialize();
Application.Run(new LauncherForm());

sealed class ReleaseInfo { public string version { get; set; } = ""; public string sha256 { get; set; } = ""; public string gameZip { get; set; } = "game.zip"; }
sealed class LauncherForm : Form {
    const string BaseUrl = "https://middleeastdefense.ir/middleeastdefense2/downloads/";
    readonly string install = Path.Combine(AppContext.BaseDirectory, "game");
    readonly ProgressBar progress = new() { Dock = DockStyle.Top, Height = 24 };
    readonly Label status = new() { Dock = DockStyle.Top, Height = 34, Text = "آماده" };
    readonly Button play = new() { Text = "Play", Dock = DockStyle.Top, Height = 42 };
    readonly HttpClient http = new() { Timeout = TimeSpan.FromMinutes(10) };
    public LauncherForm() { Text = "Middle East Defense 2"; Width = 420; Height = 150; StartPosition = FormStartPosition.CenterScreen; Controls.Add(play); Controls.Add(status); Controls.Add(progress); play.Click += async (_,_) => await StartGame(); Shown += async (_,_) => await UpdateGame(); }
    async Task UpdateGame() {
        play.Enabled = false;
        try {
            Directory.CreateDirectory(install);
            status.Text = "بررسی نسخه...";
            var info = await JsonSerializer.DeserializeAsync<ReleaseInfo>(await http.GetStreamAsync(BaseUrl + "version.json")) ?? throw new Exception("version.json نامعتبر است");
            var marker = Path.Combine(install, "version.txt");
            if (File.Exists(marker) && (await File.ReadAllTextAsync(marker)).Trim() == info.version && File.Exists(Path.Combine(install,"middleeastdefense2.exe"))) { status.Text = "بازی به‌روز است"; play.Enabled = true; return; }
            var zip = Path.Combine(install, "game.zip.part");
            status.Text = "دانلود بازی...";
            using (var response = await http.GetAsync(BaseUrl + Uri.EscapeDataString(info.gameZip), HttpCompletionOption.ResponseHeadersRead)) {
                response.EnsureSuccessStatusCode(); var total = response.Content.Headers.ContentLength ?? -1;
                await using var input = await response.Content.ReadAsStreamAsync(); await using var output = File.Create(zip); var buffer = new byte[128*1024]; long got = 0; int n;
                while ((n=await input.ReadAsync(buffer))>0) { await output.WriteAsync(buffer.AsMemory(0,n)); got += n; if(total>0) { var p=(int)(got*100/total); progress.Value=Math.Clamp(p,0,100); status.Text=$"دانلود... {p}%"; } }
            }
            if (!string.IsNullOrWhiteSpace(info.sha256)) { using var f=File.OpenRead(zip); var hash=Convert.ToHexString(await SHA256.HashDataAsync(f)); if(!hash.Equals(info.sha256,StringComparison.OrdinalIgnoreCase)) throw new Exception("SHA-256 فایل دانلودی مطابقت ندارد"); }
            status.Text="استخراج فایل‌ها...";
            var staging=install+".new"; if(Directory.Exists(staging)) Directory.Delete(staging,true); Directory.CreateDirectory(staging);
            ZipFile.ExtractToDirectory(zip, staging, true);
            var exe=Directory.GetFiles(staging,"middleeastdefense2.exe",SearchOption.AllDirectories).FirstOrDefault() ?? throw new Exception("middleeastdefense2.exe در بسته پیدا نشد");
            var root=Path.GetDirectoryName(exe)!; foreach(var f in Directory.GetFiles(root)) File.Copy(f,Path.Combine(install,Path.GetFileName(f)),true); foreach(var d in Directory.GetDirectories(root)) { var dest=Path.Combine(install,Path.GetFileName(d)); if(Directory.Exists(dest)) Directory.Delete(dest,true); CopyDir(d,dest); }
            await File.WriteAllTextAsync(marker,info.version); File.Delete(zip); Directory.Delete(staging,true); status.Text="به‌روزرسانی کامل شد"; progress.Value=100;
        } catch(Exception e) { status.Text="خطا: "+e.Message; } finally { play.Enabled=File.Exists(Path.Combine(install,"middleeastdefense2.exe")); }
    }
    static void CopyDir(string src,string dst) { Directory.CreateDirectory(dst); foreach(var f in Directory.GetFiles(src)) File.Copy(f,Path.Combine(dst,Path.GetFileName(f)),true); foreach(var d in Directory.GetDirectories(src)) CopyDir(d,Path.Combine(dst,Path.GetFileName(d))); }
    async Task StartGame() { await UpdateGame(); if(!File.Exists(Path.Combine(install,"middleeastdefense2.exe"))) return; Process.Start(new ProcessStartInfo(Path.Combine(install,"middleeastdefense2.exe")){WorkingDirectory=install,UseShellExecute=true}); }
}
