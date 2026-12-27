using System;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Net.Http;
using System.Net.Http.Headers;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text.Json;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace MiddleEastDefense2.Launcher;

internal static class Program
{
    [STAThread]
    private static void Main()
    {
        ApplicationConfiguration.Initialize();
        Application.Run(new LauncherWindow());
    }
}

internal sealed class ReleaseInfo
{
    public string version { get; set; } = "";
    public string sha256 { get; set; } = "";
    public string gameZip { get; set; } = "game.zip";
}

internal sealed class LauncherSettings
{
    public string InstallParent { get; set; } = "";
}

internal sealed class LauncherWindow : Form
{
    private const string DownloadsUrl = "https://middleeastdefense.ir/middleeastdefense2/downloads/";
    private static readonly Color WindowColor = ColorTranslator.FromHtml("#12161E");
    private static readonly Color SurfaceColor = ColorTranslator.FromHtml("#1A202C");
    private static readonly Color AccentColor = ColorTranslator.FromHtml("#00B4D8");
    private static readonly Color MutedColor = ColorTranslator.FromHtml("#9AA7B8");
    private static readonly JsonSerializerOptions JsonOptions = new() { PropertyNameCaseInsensitive = true };

    private readonly HttpClient http = new()
    {
        Timeout = TimeSpan.FromMinutes(20)
    };
    private readonly string settingsPath = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "MiddleEastDefense2", "launcher.json");
    private readonly Label stateLabel = new();
    private readonly Label detailLabel = new();
    private readonly Label pathLabel = new();
    private readonly Label progressText = new();
    private readonly SmoothProgressBar progressBar = new();
    private ModernButton installButton = null!;
    private ModernButton playButton = null!;
    private ModernButton pauseButton = null!;
    private ModernButton cancelButton = null!;
    private string installParent = "";
    private string installDirectory = "";
    private CancellationTokenSource? downloadCancellation;
    private CancellationTokenSource? activeRequestCancellation;
    private TaskCompletionSource<bool>? resumeSignal;
    private bool isPaused;
    private bool isBusy;
    private bool userCancelled;

    public LauncherWindow()
    {
        Text = "Middle East Defense 2";
        Name = "MiddleEastDefense2Launcher";
        ClientSize = new Size(820, 500);
        MinimumSize = MaximumSize = new Size(820, 500);
        FormBorderStyle = FormBorderStyle.None;
        StartPosition = FormStartPosition.CenterScreen;
        BackColor = WindowColor;
        ForeColor = Color.White;
        RightToLeft = RightToLeft.Yes;
        RightToLeftLayout = true;
        Font = new Font("Segoe UI", 10F, FontStyle.Regular, GraphicsUnit.Point);
        ShowInTaskbar = true;
        DoubleBuffered = true;

        try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
        LoadSettings();
        BuildInterface();
        ApplyRoundedCorners();
        UpdateInstallPathLabel();
        UpdatePlayButton();
    }

    private void BuildInterface()
    {
        var titleBar = new Panel { Dock = DockStyle.Top, Height = 98, BackColor = WindowColor };
        Controls.Add(titleBar);
        titleBar.MouseDown += DragWindow;

        var logo = LoadEmbeddedLogo();
        var logoBox = new PictureBox
        {
            Image = logo,
            SizeMode = PictureBoxSizeMode.Zoom,
            Bounds = new Rectangle(26, 14, 70, 70),
            BackColor = WindowColor
        };
        logoBox.MouseDown += DragWindow;
        titleBar.Controls.Add(logoBox);

        var appTitle = new Label
        {
            Text = "دفاع خاورمیانه ۲",
            Font = new Font("Segoe UI", 18F, FontStyle.Bold),
            ForeColor = Color.White,
            TextAlign = ContentAlignment.MiddleLeft,
            Bounds = new Rectangle(112, 18, 440, 34),
            RightToLeft = RightToLeft.Yes
        };
        appTitle.MouseDown += DragWindow;
        titleBar.Controls.Add(appTitle);

        var subtitle = new Label
        {
            Text = "لانچر رسمی  •  نسخهٔ ویندوز",
            Font = new Font("Segoe UI", 9.5F),
            ForeColor = MutedColor,
            TextAlign = ContentAlignment.MiddleLeft,
            Bounds = new Rectangle(114, 52, 440, 24),
            RightToLeft = RightToLeft.Yes
        };
        subtitle.MouseDown += DragWindow;
        titleBar.Controls.Add(subtitle);

        var minimize = WindowButton("—", 738, "کوچک‌کردن پنجره");
        minimize.Click += (_, _) => WindowState = FormWindowState.Minimized;
        titleBar.Controls.Add(minimize);
        var close = WindowButton("×", 776, "بستن لانچر");
        close.ForeColor = ColorTranslator.FromHtml("#FF7383");
        close.HoverColor = ColorTranslator.FromHtml("#48232B");
        close.Click += (_, _) => Close();
        titleBar.Controls.Add(close);

        var card = new RoundedPanel
        {
            Bounds = new Rectangle(28, 112, 764, 286),
            BackColor = SurfaceColor,
            CornerRadius = 20
        };
        Controls.Add(card);

        stateLabel.SetBounds(54, 132, 712, 32);
        stateLabel.Font = new Font("Segoe UI", 14F, FontStyle.Bold);
        stateLabel.ForeColor = Color.White;
        stateLabel.Text = "برای نصب یا به‌روزرسانی آماده‌اید؟";
        stateLabel.TextAlign = ContentAlignment.MiddleRight;
        stateLabel.RightToLeft = RightToLeft.Yes;
        card.Controls.Add(stateLabel);

        detailLabel.SetBounds(54, 166, 712, 26);
        detailLabel.Font = new Font("Segoe UI", 9F);
        detailLabel.ForeColor = MutedColor;
        detailLabel.Text = "بازی را دریافت کنید؛ پیشرفت دانلود هر زمان قابل توقف و ادامه است.";
        detailLabel.TextAlign = ContentAlignment.MiddleRight;
        detailLabel.RightToLeft = RightToLeft.Yes;
        card.Controls.Add(detailLabel);

        var pathCaption = new Label
        {
            Text = "محل نصب",
            Bounds = new Rectangle(54, 204, 712, 22),
            ForeColor = ColorTranslator.FromHtml("#C7D0DD"),
            TextAlign = ContentAlignment.MiddleRight,
            RightToLeft = RightToLeft.Yes
        };
        card.Controls.Add(pathCaption);

        pathLabel.SetBounds(54, 232, 530, 40);
        pathLabel.BackColor = ColorTranslator.FromHtml("#121923");
        pathLabel.ForeColor = ColorTranslator.FromHtml("#DCE6F2");
        pathLabel.TextAlign = ContentAlignment.MiddleLeft;
        pathLabel.Padding = new Padding(12, 0, 12, 0);
        pathLabel.AutoEllipsis = true;
        pathLabel.RightToLeft = RightToLeft.No;
        card.Controls.Add(pathLabel);

        var chooseButton = new ModernButton("انتخاب پوشه", AccentColor, ColorTranslator.FromHtml("#0794B2"))
        {
            Bounds = new Rectangle(598, 232, 168, 40),
            Font = new Font("Segoe UI", 9.5F, FontStyle.Bold)
        };
        chooseButton.Click += (_, _) => ChooseInstallFolder();
        card.Controls.Add(chooseButton);

        progressText.SetBounds(54, 286, 712, 22);
        progressText.ForeColor = MutedColor;
        progressText.Text = "آمادهٔ دریافت";
        progressText.TextAlign = ContentAlignment.MiddleRight;
        progressText.RightToLeft = RightToLeft.Yes;
        card.Controls.Add(progressText);

        progressBar.Bounds = new Rectangle(54, 314, 712, 12);
        progressBar.TrackColor = ColorTranslator.FromHtml("#0D1118");
        progressBar.FillColor = AccentColor;
        card.Controls.Add(progressBar);

        installButton = new ModernButton("نصب / به‌روزرسانی", AccentColor, ColorTranslator.FromHtml("#0794B2"))
        {
            Bounds = new Rectangle(552, 336, 214, 44),
            Font = new Font("Segoe UI", 10F, FontStyle.Bold)
        };
        installButton.Click += async (_, _) => await InstallOrUpdateAsync();
        card.Controls.Add(installButton);

        playButton = new ModernButton("اجرای بازی", ColorTranslator.FromHtml("#263244"), ColorTranslator.FromHtml("#34445B"))
        {
            Bounds = new Rectangle(326, 336, 214, 44),
            Font = new Font("Segoe UI", 10F, FontStyle.Bold),
            Enabled = false
        };
        playButton.Click += (_, _) => LaunchGame();
        card.Controls.Add(playButton);

        pauseButton = new ModernButton("توقف", ColorTranslator.FromHtml("#263244"), ColorTranslator.FromHtml("#34445B"))
        {
            Bounds = new Rectangle(176, 336, 138, 44),
            Font = new Font("Segoe UI", 9.5F, FontStyle.Bold),
            Visible = false
        };
        pauseButton.Click += (_, _) => TogglePause();
        card.Controls.Add(pauseButton);

        cancelButton = new ModernButton("لغو", ColorTranslator.FromHtml("#48232B"), ColorTranslator.FromHtml("#61303A"))
        {
            Bounds = new Rectangle(54, 336, 110, 44),
            Font = new Font("Segoe UI", 9.5F, FontStyle.Bold),
            Visible = false
        };
        cancelButton.Click += (_, _) => CancelDownload();
        card.Controls.Add(cancelButton);

        var footer = new Label
        {
            Text = "middleeastdefense.ir  •  MD 2",
            Bounds = new Rectangle(28, 425, 764, 28),
            ForeColor = ColorTranslator.FromHtml("#667386"),
            Font = new Font("Segoe UI", 8.5F),
            TextAlign = ContentAlignment.MiddleCenter,
            RightToLeft = RightToLeft.No
        };
        Controls.Add(footer);
    }

    private ModernButton WindowButton(string text, int x, string accessibleName)
    {
        return new ModernButton(text, WindowColor, SurfaceColor)
        {
            Bounds = new Rectangle(x, 25, 34, 34),
            Font = new Font("Segoe UI Symbol", 14F, FontStyle.Bold),
            AccessibleName = accessibleName,
            CornerRadius = 10
        };
    }

    private static Image LoadEmbeddedLogo()
    {
        using var stream = typeof(LauncherWindow).Assembly.GetManifestResourceStream("MiddleEastDefense2.LauncherLogo.png")
            ?? throw new InvalidOperationException("لوگوی تعبیه‌شده در فایل لانچر پیدا نشد.");
        using var image = Image.FromStream(stream);
        return new Bitmap(image);
    }

    private void LoadSettings()
    {
        try
        {
            if (!File.Exists(settingsPath)) return;
            var settings = JsonSerializer.Deserialize<LauncherSettings>(File.ReadAllText(settingsPath), JsonOptions);
            if (settings is null || string.IsNullOrWhiteSpace(settings.InstallParent)) return;
            installParent = settings.InstallParent;
            installDirectory = Path.Combine(installParent, "middleeastdefense2");
        }
        catch { installParent = ""; installDirectory = ""; }
    }

    private async Task SaveSettingsAsync()
    {
        Directory.CreateDirectory(Path.GetDirectoryName(settingsPath)!);
        await File.WriteAllTextAsync(settingsPath, JsonSerializer.Serialize(new LauncherSettings { InstallParent = installParent }));
    }

    private async void ChooseInstallFolder()
    {
        using var dialog = new FolderBrowserDialog
        {
            Description = "درایو یا پوشهٔ والد محل نصب بازی را انتخاب کنید. پوشهٔ middleeastdefense2 درون آن ساخته می‌شود.",
            UseDescriptionForTitle = true,
            ShowNewFolderButton = true,
            SelectedPath = Directory.Exists(installParent) ? installParent : Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments)
        };
        if (dialog.ShowDialog(this) != DialogResult.OK) return;
        installParent = dialog.SelectedPath;
        installDirectory = Path.Combine(installParent, "middleeastdefense2");
        UpdateInstallPathLabel();
        UpdatePlayButton();
        try { await SaveSettingsAsync(); }
        catch (Exception ex) { SetState("ذخیرهٔ مسیر نصب ناموفق بود", ex.Message); }
    }

    private void UpdateInstallPathLabel()
    {
        pathLabel.Text = string.IsNullOrWhiteSpace(installDirectory) ? "ابتدا پوشهٔ نصب را انتخاب کنید" : installDirectory;
    }

    private string GameExecutable => Path.Combine(installDirectory, "middleeastdefense2.exe");
    private string PartialZip => Path.Combine(installDirectory, "game.zip.part");

    private void UpdatePlayButton() => playButton.Enabled = !isBusy && File.Exists(GameExecutable);

    private async Task InstallOrUpdateAsync()
    {
        if (isBusy) return;
        if (string.IsNullOrWhiteSpace(installParent) || !Directory.Exists(installParent))
        {
            ChooseInstallFolder();
            if (string.IsNullOrWhiteSpace(installParent)) return;
        }

        isBusy = true;
        installButton.Enabled = false;
        playButton.Enabled = false;
        pauseButton.Visible = cancelButton.Visible = true;
        pauseButton.Enabled = true;
        cancelButton.Enabled = true;
        downloadCancellation = new CancellationTokenSource();
        userCancelled = false;
        try
        {
            Directory.CreateDirectory(installDirectory);
            SetState("در حال بررسی نسخهٔ جدید...", "ارتباط امن با سرور برقرار می‌شود.");
            var info = await FetchReleaseInfoAsync(downloadCancellation.Token);
            ValidateReleaseInfo(info);
            var versionMarker = Path.Combine(installDirectory, "version.txt");
            if (File.Exists(versionMarker) && File.Exists(GameExecutable) &&
                string.Equals((await File.ReadAllTextAsync(versionMarker)).Trim(), info.version, StringComparison.Ordinal))
            {
                await CreateDesktopShortcutAsync();
                SetState("بازی به‌روز است", $"نسخهٔ {info.version} نصب شده است.");
                progressBar.Value = 100;
                progressText.Text = "۱۰۰٪  •  آخرین نسخه";
                return;
            }

            SetState("در حال دریافت فایل‌های بازی", "در صورت نیاز می‌توانید دانلود را متوقف و بعداً ادامه دهید.");
            await DownloadWithResumeAsync(info, downloadCancellation.Token);
            SetState("در حال بررسی فایل دانلودشده...", "بررسی صحت فایل با SHA-256");
            var actualHash = await ComputeSha256Async(PartialZip, downloadCancellation.Token);
            if (!actualHash.Equals(info.sha256, StringComparison.OrdinalIgnoreCase))
            {
                TryDelete(PartialZip);
                throw new InvalidDataException("هش SHA-256 فایل با version.json مطابقت ندارد؛ فایل موقت حذف شد.");
            }

            SetState("در حال نصب فایل‌ها...", "لطفاً تا پایان استخراج پنجره را نبندید.");
            await ExtractAndInstallAsync(PartialZip, downloadCancellation.Token);
            await File.WriteAllTextAsync(versionMarker, info.version, downloadCancellation.Token);
            File.Delete(PartialZip);
            await CreateDesktopShortcutAsync();
            progressBar.Value = 100;
            progressText.Text = $"۱۰۰٪  •  نسخهٔ {info.version}";
            SetState("نصب با موفقیت انجام شد", "میان‌بُر بازی روی دسکتاپ ساخته شد.");
        }
        catch (OperationCanceledException)
        {
            if (userCancelled)
            {
                TryDelete(PartialZip);
                progressBar.Value = 0;
                progressText.Text = "دانلود لغو شد";
                SetState("دانلود لغو شد", "فایل موقت پاک شد. هر زمان خواستید دوباره نصب را آغاز کنید.");
            }
        }
        catch (Exception ex)
        {
            SetState("عملیات ناموفق بود", ex.Message);
            progressText.Text = "برای تلاش دوباره، نصب / به‌روزرسانی را انتخاب کنید.";
        }
        finally
        {
            activeRequestCancellation?.Dispose();
            activeRequestCancellation = null;
            downloadCancellation?.Dispose();
            downloadCancellation = null;
            isPaused = false;
            resumeSignal?.TrySetResult(true);
            resumeSignal = null;
            isBusy = false;
            if (!IsDisposed && !Disposing)
            {
                installButton.Enabled = true;
                pauseButton.Visible = cancelButton.Visible = false;
                pauseButton.Text = "توقف";
                UpdatePlayButton();
            }
        }
    }

    private async Task<ReleaseInfo> FetchReleaseInfoAsync(CancellationToken token)
    {
        using var response = await http.GetAsync(DownloadsUrl + "version.json", HttpCompletionOption.ResponseHeadersRead, token);
        response.EnsureSuccessStatusCode();
        await using var stream = await response.Content.ReadAsStreamAsync(token);
        return await JsonSerializer.DeserializeAsync<ReleaseInfo>(stream, JsonOptions, token)
            ?? throw new InvalidDataException("فایل version.json خالی یا نامعتبر است.");
    }

    private static void ValidateReleaseInfo(ReleaseInfo info)
    {
        if (string.IsNullOrWhiteSpace(info.version)) throw new InvalidDataException("شمارهٔ نسخه در version.json موجود نیست.");
        if (info.sha256.Length != 64 || !info.sha256.All(Uri.IsHexDigit)) throw new InvalidDataException("هش SHA-256 در version.json معتبر نیست.");
        if (string.IsNullOrWhiteSpace(info.gameZip) || Path.GetFileName(info.gameZip) != info.gameZip)
            throw new InvalidDataException("نام gameZip باید فقط نام فایل باشد.");
    }

    private async Task DownloadWithResumeAsync(ReleaseInfo info, CancellationToken token)
    {
        var fileUrl = DownloadsUrl + Uri.EscapeDataString(info.gameZip);
        var buffer = new byte[128 * 1024];
        long totalBytes = -1;

        while (true)
        {
            token.ThrowIfCancellationRequested();
            if (isPaused)
            {
                SetState("دانلود متوقف شده است", "برای ادامه، دکمهٔ ادامه را بزنید.");
                await (resumeSignal?.Task ?? Task.CompletedTask).WaitAsync(token);
                continue;
            }

            var offset = File.Exists(PartialZip) ? new FileInfo(PartialZip).Length : 0;
            using var requestCts = CancellationTokenSource.CreateLinkedTokenSource(token);
            activeRequestCancellation = requestCts;
            using var request = new HttpRequestMessage(HttpMethod.Get, fileUrl);
            if (offset > 0) request.Headers.Range = new RangeHeaderValue(offset, null);

            try
            {
                using var response = await http.SendAsync(request, HttpCompletionOption.ResponseHeadersRead, requestCts.Token);
                response.EnsureSuccessStatusCode();
                if (offset > 0 && (response.StatusCode != HttpStatusCode.PartialContent || response.Content.Headers.ContentRange?.From != offset))
                    throw new InvalidDataException("سرور دانلود پاسخ معتبر HTTP Range نداد؛ ادامهٔ دانلود امن نیست.");
                if (offset == 0 && response.StatusCode != HttpStatusCode.OK && response.StatusCode != HttpStatusCode.PartialContent)
                    throw new HttpRequestException("پاسخ سرور برای دریافت game.zip معتبر نیست.");

                totalBytes = response.Content.Headers.ContentRange?.Length ??
                    (response.Content.Headers.ContentLength is long length ? offset + length : -1);
                await using var input = await response.Content.ReadAsStreamAsync(requestCts.Token);
                await using var output = new FileStream(PartialZip, offset > 0 ? FileMode.Append : FileMode.Create,
                    FileAccess.Write, FileShare.Read, buffer.Length, FileOptions.Asynchronous | FileOptions.SequentialScan);
                int read;
                while ((read = await input.ReadAsync(buffer.AsMemory(0, buffer.Length), requestCts.Token)) > 0)
                {
                    await output.WriteAsync(buffer.AsMemory(0, read), requestCts.Token);
                    await output.FlushAsync(requestCts.Token);
                    offset += read;
                    UpdateDownloadProgress(offset, totalBytes);
                }
                if (totalBytes >= 0 && offset != totalBytes)
                    throw new EndOfStreamException("دانلود پیش از دریافت تمام بایت‌ها قطع شد؛ می‌توانید دوباره ادامه دهید.");
                return;
            }
            catch (OperationCanceledException) when (!token.IsCancellationRequested && isPaused)
            {
                // The partial file is flushed and retained. Resume starts with Range: bytes=<file length>-.
            }
            finally
            {
                if (ReferenceEquals(activeRequestCancellation, requestCts)) activeRequestCancellation = null;
            }
        }
    }

    private void UpdateDownloadProgress(long received, long total)
    {
        if (IsDisposed || Disposing) return;
        if (InvokeRequired) { BeginInvoke(new Action(() => UpdateDownloadProgress(received, total))); return; }
        if (total > 0)
        {
            progressBar.Value = (int)Math.Clamp(received * 100d / total, 0, 100);
            progressText.Text = $"{progressBar.Value}٪   •   {FormatBytes(received)} از {FormatBytes(total)}";
        }
        else
        {
            progressText.Text = $"{FormatBytes(received)} دریافت شده";
        }
    }

    private static string FormatBytes(long bytes) => $"{bytes / 1024d / 1024d:0.0} MB";

    private static async Task<string> ComputeSha256Async(string path, CancellationToken token)
    {
        await using var stream = File.OpenRead(path);
        var hash = await SHA256.HashDataAsync(stream, token);
        return Convert.ToHexString(hash);
    }

    private async Task ExtractAndInstallAsync(string zipPath, CancellationToken token)
    {
        var staging = installDirectory + ".staging-" + Guid.NewGuid().ToString("N");
        Directory.CreateDirectory(staging);
        try
        {
            await Task.Run(() => ZipFile.ExtractToDirectory(zipPath, staging, overwriteFiles: true), token);
            token.ThrowIfCancellationRequested();
            var executable = Directory.GetFiles(staging, "middleeastdefense2.exe", SearchOption.AllDirectories).FirstOrDefault()
                ?? throw new InvalidDataException("فایل middleeastdefense2.exe در game.zip پیدا نشد.");
            var payloadRoot = Path.GetDirectoryName(executable)!;
            await Task.Run(() => CopyDirectoryContents(payloadRoot, installDirectory), token);
        }
        finally
        {
            TryDeleteDirectory(staging);
        }
    }

    private static void CopyDirectoryContents(string source, string destination)
    {
        Directory.CreateDirectory(destination);
        foreach (var file in Directory.GetFiles(source))
            File.Copy(file, Path.Combine(destination, Path.GetFileName(file)), overwrite: true);
        foreach (var directory in Directory.GetDirectories(source))
            CopyDirectoryContents(directory, Path.Combine(destination, Path.GetFileName(directory)));
    }

    private async Task CreateDesktopShortcutAsync()
    {
        var desktop = Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory);
        Directory.CreateDirectory(desktop);
        var shortcutPath = Path.Combine(desktop, "Middle East Defense 2.lnk");
        await Task.Run(() =>
        {
            var shellType = Type.GetTypeFromProgID("WScript.Shell") ?? throw new InvalidOperationException("ساخت میان‌بُر در این نسخهٔ ویندوز پشتیبانی نمی‌شود.");
            dynamic shell = Activator.CreateInstance(shellType)!;
            try
            {
                dynamic shortcut = shell.CreateShortcut(shortcutPath);
                try
                {
                    shortcut.TargetPath = GameExecutable;
                    shortcut.WorkingDirectory = installDirectory;
                    shortcut.Description = "Middle East Defense 2";
                    shortcut.IconLocation = Application.ExecutablePath + ",0";
                    shortcut.Save();
                }
                finally { Marshal.FinalReleaseComObject(shortcut); }
            }
            finally { Marshal.FinalReleaseComObject(shell); }
        });
    }

    private void TogglePause()
    {
        if (!isBusy || downloadCancellation is null) return;
        if (!isPaused)
        {
            isPaused = true;
            resumeSignal = new TaskCompletionSource<bool>(TaskCreationOptions.RunContinuationsAsynchronously);
            pauseButton.Text = "ادامه";
            activeRequestCancellation?.Cancel();
            SetState("در حال توقف دانلود...", "فایل ناقص حفظ می‌شود تا از همان نقطه ادامه یابد.");
        }
        else
        {
            isPaused = false;
            pauseButton.Text = "توقف";
            resumeSignal?.TrySetResult(true);
            SetState("ادامهٔ دانلود", "در حال درخواست ادامه با HTTP Range...");
        }
    }

    private void CancelDownload()
    {
        if (!isBusy) return;
        userCancelled = true;
        isPaused = false;
        resumeSignal?.TrySetResult(true);
        downloadCancellation?.Cancel();
        activeRequestCancellation?.Cancel();
    }

    private void LaunchGame()
    {
        if (!File.Exists(GameExecutable))
        {
            SetState("بازی نصب نشده است", "ابتدا نصب / به‌روزرسانی را انتخاب کنید.");
            return;
        }
        try
        {
            Process.Start(new ProcessStartInfo(GameExecutable) { WorkingDirectory = installDirectory, UseShellExecute = true });
        }
        catch (Exception ex) { SetState("اجرای بازی ناموفق بود", ex.Message); }
    }

    private void SetState(string title, string detail)
    {
        if (IsDisposed || Disposing) return;
        if (InvokeRequired) { BeginInvoke(new Action(() => SetState(title, detail))); return; }
        stateLabel.Text = title;
        detailLabel.Text = detail;
    }

    private void ApplyRoundedCorners()
    {
        var path = new GraphicsPath();
        const int radius = 20;
        var bounds = new Rectangle(0, 0, Width, Height);
        path.AddArc(bounds.Left, bounds.Top, radius, radius, 180, 90);
        path.AddArc(bounds.Right - radius, bounds.Top, radius, radius, 270, 90);
        path.AddArc(bounds.Right - radius, bounds.Bottom - radius, radius, radius, 0, 90);
        path.AddArc(bounds.Left, bounds.Bottom - radius, radius, radius, 90, 90);
        path.CloseFigure();
        Region?.Dispose();
        Region = new Region(path);
        path.Dispose();
    }

    protected override void OnResize(EventArgs e)
    {
        base.OnResize(e);
        if (IsHandleCreated) ApplyRoundedCorners();
    }

    private static void DragWindow(object? sender, MouseEventArgs e)
    {
        if (e.Button != MouseButtons.Left) return;
        ReleaseCapture();
        SendMessage(((Control)sender!).FindForm()!.Handle, 0xA1, 0x2, 0);
    }

    [DllImport("user32.dll")] private static extern bool ReleaseCapture();
    [DllImport("user32.dll", EntryPoint = "SendMessageW")] private static extern IntPtr SendMessage(IntPtr hWnd, int msg, int wParam, int lParam);

    private static void TryDelete(string path) { try { if (File.Exists(path)) File.Delete(path); } catch { } }
    private static void TryDeleteDirectory(string path) { try { if (Directory.Exists(path)) Directory.Delete(path, recursive: true); } catch { } }

    protected override void OnFormClosing(FormClosingEventArgs e)
    {
        if (isBusy)
        {
            isPaused = false;
            resumeSignal?.TrySetResult(true);
            downloadCancellation?.Cancel();
            activeRequestCancellation?.Cancel();
        }
        base.OnFormClosing(e);
    }

    protected override void OnFormClosed(FormClosedEventArgs e)
    {
        http.Dispose();
        base.OnFormClosed(e);
    }
}

internal sealed class ModernButton : Button
{
    private Color normalColor;
    public Color HoverColor { get; set; }
    public int CornerRadius { get; set; } = 12;

    public ModernButton(string text, Color normal, Color hover)
    {
        Text = text;
        normalColor = normal;
        HoverColor = hover;
        BackColor = normal;
        ForeColor = Color.White;
        FlatStyle = FlatStyle.Flat;
        FlatAppearance.BorderSize = 0;
        UseVisualStyleBackColor = false;
        Cursor = Cursors.Hand;
        TabStop = true;
        SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint, true);
        ApplyRegion();
    }

    protected override void OnMouseEnter(EventArgs e) { base.OnMouseEnter(e); BackColor = HoverColor; Invalidate(); }
    protected override void OnMouseLeave(EventArgs e) { base.OnMouseLeave(e); BackColor = normalColor; Invalidate(); }
    protected override void OnEnabledChanged(EventArgs e) { base.OnEnabledChanged(e); ForeColor = Enabled ? Color.White : ColorTranslator.FromHtml("#758196"); Invalidate(); }
    protected override void OnSizeChanged(EventArgs e) { base.OnSizeChanged(e); ApplyRegion(); }

    private void ApplyRegion()
    {
        if (Width <= 0 || Height <= 0) return;
        using var path = new GraphicsPath();
        var r = Math.Min(CornerRadius, Math.Min(Width, Height) / 2);
        path.AddArc(0, 0, r * 2, r * 2, 180, 90);
        path.AddArc(Width - r * 2, 0, r * 2, r * 2, 270, 90);
        path.AddArc(Width - r * 2, Height - r * 2, r * 2, r * 2, 0, 90);
        path.AddArc(0, Height - r * 2, r * 2, r * 2, 90, 90);
        path.CloseFigure();
        Region?.Dispose();
        Region = new Region(path);
    }
}

internal sealed class RoundedPanel : Panel
{
    public int CornerRadius { get; set; } = 18;
    public RoundedPanel() => DoubleBuffered = true;
    protected override void OnSizeChanged(EventArgs e)
    {
        base.OnSizeChanged(e);
        if (Width <= 0 || Height <= 0) return;
        using var path = new GraphicsPath();
        var r = Math.Min(CornerRadius, Math.Min(Width, Height) / 2);
        path.AddArc(0, 0, r * 2, r * 2, 180, 90);
        path.AddArc(Width - r * 2, 0, r * 2, r * 2, 270, 90);
        path.AddArc(Width - r * 2, Height - r * 2, r * 2, r * 2, 0, 90);
        path.AddArc(0, Height - r * 2, r * 2, r * 2, 90, 90);
        path.CloseFigure();
        Region?.Dispose();
        Region = new Region(path);
    }
}

internal sealed class SmoothProgressBar : Control
{
    private int value;
    public int Value { get => value; set { this.value = Math.Clamp(value, 0, 100); Invalidate(); } }
    public Color TrackColor { get; set; } = Color.FromArgb(13, 17, 24);
    public Color FillColor { get; set; } = Color.FromArgb(0, 180, 216);

    public SmoothProgressBar() { SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint, true); }

    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
        var rect = new Rectangle(0, 0, Width - 1, Height - 1);
        using var track = CreateRoundRect(rect, Height);
        using var trackBrush = new SolidBrush(TrackColor);
        e.Graphics.FillPath(trackBrush, track);
        if (Value <= 0) return;
        var fillRect = new Rectangle(0, 0, Math.Max(Height, (Width - 1) * Value / 100), Height - 1);
        using var fill = CreateRoundRect(fillRect, Height);
        using var fillBrush = new SolidBrush(FillColor);
        e.Graphics.FillPath(fillBrush, fill);
    }

    private static GraphicsPath CreateRoundRect(Rectangle r, int radius)
    {
        var p = new GraphicsPath();
        var d = Math.Max(1, Math.Min(radius, Math.Min(r.Width, r.Height)));
        p.AddArc(r.Left, r.Top, d, d, 180, 90);
        p.AddArc(r.Right - d, r.Top, d, d, 270, 90);
        p.AddArc(r.Right - d, r.Bottom - d, d, d, 0, 90);
        p.AddArc(r.Left, r.Bottom - d, d, d, 90, 90);
        p.CloseFigure();
        return p;
    }
}
