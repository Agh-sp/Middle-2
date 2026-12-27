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
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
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
    public string InstallDirectory { get; set; } = "";
}

internal sealed class LauncherWindow : Form
{
    private const string DownloadsUrl = "https://middleeastdefense.ir/middleeastdefense2/downloads/";
    private const string AccountPageUrl = "https://middleeastdefense.ir/middleeastdefense2";
    private static readonly Color WindowColor = ColorTranslator.FromHtml("#0F131A");
    private static readonly Color CardColor = ColorTranslator.FromHtml("#161C26");
    private static readonly Color AccentColor = ColorTranslator.FromHtml("#00B4D8");
    private static readonly Color TextColor = ColorTranslator.FromHtml("#F4F7FB");
    private static readonly Color MutedColor = ColorTranslator.FromHtml("#9AA7B8");
    private static readonly JsonSerializerOptions JsonOptions = new() { PropertyNameCaseInsensitive = true };

    private readonly HttpClient http = new() { Timeout = TimeSpan.FromMinutes(20) };
    private readonly string tempDirectory = Path.Combine(Path.GetTempPath(), "MD2_Setup");
    private readonly string settingsPath = Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
        "MiddleEastDefense2", "launcher.json");

    private readonly Label stateLabel = new();
    private readonly Label detailLabel = new();
    private readonly Label progressText = new();
    private readonly SmoothProgressBar progressBar = new();
    private readonly ModernButton actionButton = new("دانلود بازی", AccentColor, ColorTranslator.FromHtml("#0794B2"));
    private readonly ModernButton updateButton = new("به‌روزرسانی", ColorTranslator.FromHtml("#263244"), ColorTranslator.FromHtml("#34445B"));
    private readonly ModernButton pauseButton = new("توقف", ColorTranslator.FromHtml("#263244"), ColorTranslator.FromHtml("#34445B"));
    private readonly ModernButton resumeButton = new("ادامه", ColorTranslator.FromHtml("#263244"), ColorTranslator.FromHtml("#34445B"));
    private readonly ModernButton cancelButton = new("لغو", ColorTranslator.FromHtml("#48232B"), ColorTranslator.FromHtml("#61303A"));

    private string installDirectory = "";
    private CancellationTokenSource? downloadCancellation;
    private CancellationTokenSource? activeRequestCancellation;
    private TaskCompletionSource<bool>? resumeSignal;
    private bool isBusy;
    private bool isPaused;
    private bool userCancelled;
    private long lastSpeedBytes;
    private long lastSpeedTick;
    private double currentSpeed;

    private string ZipPath => Path.Combine(tempDirectory, "game.zip");
    private string PartialZipPath => Path.Combine(tempDirectory, "game.zip.part");
    private string CachedReleasePath => Path.Combine(tempDirectory, "version.json");
    private string GameExecutable => string.IsNullOrWhiteSpace(installDirectory)
        ? ""
        : Path.Combine(installDirectory, "middleeastdefense2.exe");

    public LauncherWindow()
    {
        Text = "Middle East Defense 2";
        ClientSize = new Size(800, 520);
        MinimumSize = MaximumSize = new Size(800, 520);
        FormBorderStyle = FormBorderStyle.None;
        StartPosition = FormStartPosition.CenterScreen;
        BackColor = WindowColor;
        ForeColor = TextColor;
        Font = new Font("Segoe UI", 10F, FontStyle.Regular, GraphicsUnit.Point);
        RightToLeft = RightToLeft.Yes;
        RightToLeftLayout = false;
        DoubleBuffered = true;
        ShowInTaskbar = true;
        try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }

        LoadSettings();
        BuildLayout();
        UpdateActionState();
        RefreshRoundedRegion();
    }

    private void BuildLayout()
    {
        var root = new TableLayoutPanel
        {
            Dock = DockStyle.Fill,
            ColumnCount = 1,
            RowCount = 3,
            BackColor = WindowColor,
            Padding = new Padding(22, 10, 22, 10),
            RightToLeft = RightToLeft.Yes,
            Margin = Padding.Empty
        };
        root.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
        root.RowStyles.Add(new RowStyle(SizeType.Absolute, 82));
        root.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        root.RowStyles.Add(new RowStyle(SizeType.Absolute, 48));
        Controls.Add(root);

        var header = BuildHeader();
        root.Controls.Add(header, 0, 0);

        var card = new RoundedPanel
        {
            Dock = DockStyle.Fill,
            Margin = new Padding(0, 5, 0, 7),
            Padding = new Padding(22, 17, 22, 15),
            BackColor = CardColor,
            CornerRadius = 18
        };
        root.Controls.Add(card, 0, 1);

        var content = new TableLayoutPanel
        {
            Dock = DockStyle.Fill,
            ColumnCount = 1,
            RowCount = 6,
            BackColor = CardColor,
            Margin = Padding.Empty,
            Padding = Padding.Empty,
            RightToLeft = RightToLeft.Yes
        };
        content.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
        content.RowStyles.Add(new RowStyle(SizeType.Absolute, 39));
        content.RowStyles.Add(new RowStyle(SizeType.Absolute, 43));
        content.RowStyles.Add(new RowStyle(SizeType.Absolute, 31));
        content.RowStyles.Add(new RowStyle(SizeType.Absolute, 18));
        content.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        content.RowStyles.Add(new RowStyle(SizeType.Absolute, 56));
        card.Controls.Add(content);

        ConfigureLabel(stateLabel, 15F, FontStyle.Bold, TextColor, ContentAlignment.MiddleRight);
        stateLabel.Text = "آمادهٔ ورود به میدان؟";
        content.Controls.Add(stateLabel, 0, 0);

        ConfigureLabel(detailLabel, 9.5F, FontStyle.Regular, MutedColor, ContentAlignment.MiddleRight);
        detailLabel.AutoEllipsis = true;
        detailLabel.Text = "ابتدا فایل بازی را دریافت کنید؛ پس از دانلود، محل نصب را انتخاب خواهید کرد.";
        content.Controls.Add(detailLabel, 0, 1);

        ConfigureLabel(progressText, 9F, FontStyle.Regular, ColorTranslator.FromHtml("#C4CFDD"), ContentAlignment.MiddleRight);
        progressText.Text = "آمادهٔ دانلود";
        progressText.RightToLeft = RightToLeft.Yes;
        content.Controls.Add(progressText, 0, 2);

        progressBar.Dock = DockStyle.Fill;
        progressBar.Margin = new Padding(0, 2, 0, 3);
        progressBar.TrackColor = ColorTranslator.FromHtml("#0C1016");
        progressBar.FillColor = AccentColor;
        content.Controls.Add(progressBar, 0, 3);

        var actions = new FlowLayoutPanel
        {
            Dock = DockStyle.Fill,
            Margin = new Padding(0, 5, 0, 0),
            Padding = Padding.Empty,
            WrapContents = false,
            FlowDirection = FlowDirection.RightToLeft,
            BackColor = CardColor,
            RightToLeft = RightToLeft.Yes
        };
        ConfigureActionButton(actionButton, 216, 48, 10F, FontStyle.Bold);
        actionButton.Click += async (_, _) => await OnPrimaryActionAsync();
        ConfigureActionButton(updateButton, 142, 48, 9.5F, FontStyle.Bold);
        updateButton.Click += async (_, _) => await DownloadAndInstallAsync();
        ConfigureActionButton(pauseButton, 104, 48, 9F, FontStyle.Bold);
        pauseButton.Click += (_, _) => PauseDownload();
        ConfigureActionButton(resumeButton, 104, 48, 9F, FontStyle.Bold);
        resumeButton.Click += (_, _) => ResumeDownload();
        ConfigureActionButton(cancelButton, 86, 48, 9F, FontStyle.Bold);
        cancelButton.Click += (_, _) => CancelDownload();
        pauseButton.Visible = resumeButton.Visible = cancelButton.Visible = false;
        actions.Controls.Add(actionButton);
        actions.Controls.Add(updateButton);
        actions.Controls.Add(pauseButton);
        actions.Controls.Add(resumeButton);
        actions.Controls.Add(cancelButton);
        content.Controls.Add(actions, 0, 5);

        var footer = BuildFooter();
        root.Controls.Add(footer, 0, 2);
    }

    private Control BuildHeader()
    {
        var header = new Panel { Dock = DockStyle.Fill, BackColor = WindowColor, Margin = Padding.Empty };
        header.MouseDown += DragWindow;

        var logo = LoadEmbeddedLogo();
        var logoBox = new PictureBox
        {
            Image = logo,
            SizeMode = PictureBoxSizeMode.Zoom,
            Bounds = new Rectangle(8, 7, 66, 66),
            BackColor = WindowColor
        };
        logoBox.MouseDown += DragWindow;
        header.Controls.Add(logoBox);

        var title = new Label
        {
            Text = "دفاع خاورمیانه ۲",
            Bounds = new Rectangle(88, 14, 440, 34),
            Font = new Font("Segoe UI", 18F, FontStyle.Bold),
            ForeColor = TextColor,
            TextAlign = ContentAlignment.MiddleLeft,
            RightToLeft = RightToLeft.Yes,
            UseCompatibleTextRendering = false
        };
        title.MouseDown += DragWindow;
        header.Controls.Add(title);

        var subtitle = new Label
        {
            Text = "لانچر رسمی  •  نسخهٔ ویندوز",
            Bounds = new Rectangle(90, 48, 430, 22),
            Font = new Font("Segoe UI", 9F, FontStyle.Regular),
            ForeColor = MutedColor,
            TextAlign = ContentAlignment.MiddleLeft,
            RightToLeft = RightToLeft.Yes,
            UseCompatibleTextRendering = false
        };
        subtitle.MouseDown += DragWindow;
        header.Controls.Add(subtitle);

        var minimize = new ModernButton("—", WindowColor, CardColor)
        {
            Bounds = new Rectangle(680, 18, 32, 32),
            CornerRadius = 9,
            Font = new Font("Segoe UI Symbol", 13F, FontStyle.Bold),
            AccessibleName = "کوچک‌کردن پنجره"
        };
        minimize.Click += (_, _) => WindowState = FormWindowState.Minimized;
        header.Controls.Add(minimize);

        var close = new ModernButton("×", WindowColor, ColorTranslator.FromHtml("#48232B"))
        {
            Bounds = new Rectangle(718, 18, 32, 32),
            CornerRadius = 9,
            Font = new Font("Segoe UI Symbol", 15F, FontStyle.Regular),
            ForeColor = ColorTranslator.FromHtml("#FF7383"),
            AccessibleName = "بستن لانچر"
        };
        close.Click += (_, _) => Close();
        header.Controls.Add(close);
        return header;
    }

    private Control BuildFooter()
    {
        var footer = new TableLayoutPanel
        {
            Dock = DockStyle.Fill,
            ColumnCount = 2,
            RowCount = 1,
            Margin = Padding.Empty,
            Padding = new Padding(0, 3, 0, 0),
            BackColor = WindowColor,
            RightToLeft = RightToLeft.Yes
        };
        footer.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
        footer.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 322));
        footer.RowStyles.Add(new RowStyle(SizeType.Percent, 100));

        var siteLabel = new Label
        {
            Text = "https://middleeastdefense.ir/middleeastdefense2",
            Dock = DockStyle.Fill,
            ForeColor = ColorTranslator.FromHtml("#718096"),
            Cursor = Cursors.Hand,
            TextAlign = ContentAlignment.MiddleLeft,
            Font = new Font("Segoe UI", 8.5F),
            RightToLeft = RightToLeft.No,
            UseCompatibleTextRendering = false
        };
        siteLabel.Click += (_, _) => OpenUrl(AccountPageUrl);
        footer.Controls.Add(siteLabel, 0, 0);

        var links = new FlowLayoutPanel
        {
            Dock = DockStyle.Fill,
            FlowDirection = FlowDirection.RightToLeft,
            WrapContents = false,
            Padding = Padding.Empty,
            Margin = Padding.Empty,
            BackColor = WindowColor,
            RightToLeft = RightToLeft.Yes
        };
        var accountButton = new ModernButton("ساخت حساب / صفحهٔ بازی", ColorTranslator.FromHtml("#1A202C"), ColorTranslator.FromHtml("#263244"))
        {
            Size = new Size(196, 34),
            CornerRadius = 9,
            Font = new Font("Segoe UI", 8.5F, FontStyle.Bold)
        };
        accountButton.Click += (_, _) => OpenUrl(AccountPageUrl);
        var websiteButton = new ModernButton("وب‌سایت رسمی", ColorTranslator.FromHtml("#1A202C"), ColorTranslator.FromHtml("#263244"))
        {
            Size = new Size(112, 34),
            CornerRadius = 9,
            Font = new Font("Segoe UI", 8.5F, FontStyle.Bold)
        };
        websiteButton.Click += (_, _) => OpenUrl(AccountPageUrl);
        links.Controls.Add(accountButton);
        links.Controls.Add(websiteButton);
        footer.Controls.Add(links, 1, 0);
        return footer;
    }

    private static void ConfigureLabel(Label label, float size, FontStyle style, Color color, ContentAlignment alignment)
    {
        label.Dock = DockStyle.Fill;
        label.Font = new Font("Segoe UI", size, style, GraphicsUnit.Point);
        label.ForeColor = color;
        label.TextAlign = alignment;
        label.RightToLeft = RightToLeft.Yes;
        label.UseCompatibleTextRendering = false;
        label.Margin = Padding.Empty;
    }

    private static void ConfigureActionButton(ModernButton button, int width, int height, float fontSize, FontStyle style)
    {
        button.Size = new Size(width, height);
        button.Margin = new Padding(5, 0, 5, 0);
        button.Font = new Font("Segoe UI", fontSize, style, GraphicsUnit.Point);
        button.UseCompatibleTextRendering = false;
    }

    private static Image LoadEmbeddedLogo()
    {
        using var stream = typeof(LauncherWindow).Assembly.GetManifestResourceStream("MiddleEastDefense2.LauncherLogo.png")
            ?? throw new InvalidOperationException("لوگوی تعبیه‌شده در فایل لانچر پیدا نشد.");
        using var source = Image.FromStream(stream);
        return new Bitmap(source);
    }

    private void LoadSettings()
    {
        try
        {
            if (!File.Exists(settingsPath)) return;
            var settings = JsonSerializer.Deserialize<LauncherSettings>(File.ReadAllText(settingsPath), JsonOptions);
            if (!string.IsNullOrWhiteSpace(settings?.InstallDirectory))
                installDirectory = settings.InstallDirectory;
        }
        catch { installDirectory = ""; }
    }

    private async Task SaveSettingsAsync()
    {
        Directory.CreateDirectory(Path.GetDirectoryName(settingsPath)!);
        await File.WriteAllTextAsync(settingsPath, JsonSerializer.Serialize(new LauncherSettings { InstallDirectory = installDirectory }));
    }

    private async Task OnPrimaryActionAsync()
    {
        if (isBusy) return;
        if (File.Exists(GameExecutable))
        {
            LaunchGame();
            return;
        }

        if (File.Exists(ZipPath) && File.Exists(CachedReleasePath))
            await InstallCachedPackageAsync();
        else
            await DownloadAndInstallAsync();
    }

    private async Task DownloadAndInstallAsync()
    {
        if (isBusy) return;
        isBusy = true;
        userCancelled = false;
        downloadCancellation = new CancellationTokenSource();
        SetBusyControls(true);
        try
        {
            Directory.CreateDirectory(tempDirectory);
            SetState("در حال دریافت اطلاعات نسخه...", "بستهٔ بازی پس از تکمیل دانلود آمادهٔ انتخاب محل نصب می‌شود.");
            var token = downloadCancellation.Token;
            var release = await FetchReleaseInfoAsync(token);
            ValidateReleaseInfo(release);

            var cachedRelease = await TryReadCachedReleaseAsync();
            if (File.Exists(ZipPath) && cachedRelease?.version == release.version)
            {
                var cachedHash = await ComputeSha256Async(ZipPath, token);
                if (cachedHash.Equals(release.sha256, StringComparison.OrdinalIgnoreCase))
                {
                    await PromptForInstallLocationAndInstallAsync(release, token);
                    return;
                }
                TryDelete(ZipPath);
            }
            else if (File.Exists(ZipPath))
            {
                TryDelete(ZipPath);
            }

            var previousVersion = File.Exists(Path.Combine(tempDirectory, "download-version.txt"))
                ? (await File.ReadAllTextAsync(Path.Combine(tempDirectory, "download-version.txt"))).Trim()
                : "";
            if (!string.Equals(previousVersion, release.version, StringComparison.Ordinal))
                TryDelete(PartialZipPath);
            await File.WriteAllTextAsync(Path.Combine(tempDirectory, "download-version.txt"), release.version, token);

            SetState("در حال دانلود بازی", "می‌توانید دانلود را متوقف کنید؛ با ادامه، دریافت از همان بایت از سر گرفته می‌شود.");
            pauseButton.Visible = true;
            await DownloadGameZipAsync(release, token);

            var actualHash = await ComputeSha256Async(PartialZipPath, token);
            if (!actualHash.Equals(release.sha256, StringComparison.OrdinalIgnoreCase))
            {
                TryDelete(PartialZipPath);
                throw new InvalidDataException("هش SHA-256 فایل با version.json مطابقت ندارد؛ دانلود دوباره لازم است.");
            }

            File.Move(PartialZipPath, ZipPath, overwrite: true);
            await File.WriteAllTextAsync(CachedReleasePath, JsonSerializer.Serialize(release), token);
            progressBar.Value = 100;
            progressText.Text = $"۱۰۰٪  •  {FormatBytes(new FileInfo(ZipPath).Length)}  •  آمادهٔ نصب";
            SetState("دانلود کامل شد", "اکنون پوشهٔ نصب را انتخاب کنید.");
            await PromptForInstallLocationAndInstallAsync(release, token);
        }
        catch (OperationCanceledException)
        {
            if (userCancelled)
            {
                CleanupTempFiles();
                progressBar.Value = 0;
                progressText.Text = "دانلود لغو شد";
                SetState("دانلود لغو شد", "فایل‌های موقت پاک شدند.");
            }
        }
        catch (Exception ex)
        {
            SetState("عملیات ناموفق بود", ex.Message);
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
            SetBusyControls(false);
            UpdateActionState();
        }
    }

    private async Task InstallCachedPackageAsync()
    {
        if (isBusy) return;
        isBusy = true;
        userCancelled = false;
        downloadCancellation = new CancellationTokenSource();
        SetBusyControls(true);
        try
        {
            var release = await TryReadCachedReleaseAsync()
                ?? throw new InvalidDataException("اطلاعات نسخهٔ بستهٔ موقت پیدا نشد؛ دانلود را دوباره آغاز کنید.");
            ValidateReleaseInfo(release);
            var hash = await ComputeSha256Async(ZipPath, downloadCancellation.Token);
            if (!hash.Equals(release.sha256, StringComparison.OrdinalIgnoreCase))
            {
                CleanupTempFiles();
                throw new InvalidDataException("هش بستهٔ موقت معتبر نیست؛ فایل پاک شد. دانلود را دوباره آغاز کنید.");
            }
            await PromptForInstallLocationAndInstallAsync(release, downloadCancellation.Token);
        }
        catch (OperationCanceledException)
        {
            if (userCancelled) CleanupTempFiles();
        }
        catch (Exception ex) { SetState("نصب ناموفق بود", ex.Message); }
        finally
        {
            downloadCancellation?.Dispose();
            downloadCancellation = null;
            isBusy = false;
            SetBusyControls(false);
            UpdateActionState();
        }
    }

    private async Task PromptForInstallLocationAndInstallAsync(ReleaseInfo release, CancellationToken token)
    {
        token.ThrowIfCancellationRequested();
        using var dialog = new FolderBrowserDialog
        {
            Description = "درایو یا پوشهٔ والد را انتخاب کنید؛ پوشهٔ middleeastdefense2 درون آن ساخته می‌شود.",
            UseDescriptionForTitle = true,
            ShowNewFolderButton = true,
            SelectedPath = GetInitialInstallParent()
        };
        if (dialog.ShowDialog(this) != DialogResult.OK)
        {
            SetState("بستهٔ بازی آمادهٔ نصب است", "هر زمان آماده بودید، «انتخاب محل نصب» را بزنید. فایل دانلودشده حفظ شده است.");
            return;
        }

        installDirectory = Path.Combine(dialog.SelectedPath, "middleeastdefense2");
        SetState("در حال نصب بازی...", installDirectory);
        detailLabel.Text = "در حال استخراج فایل‌ها؛ پنجره را نبندید.";
        await ExtractAndInstallAsync(ZipPath, token);
        token.ThrowIfCancellationRequested();
        await File.WriteAllTextAsync(Path.Combine(installDirectory, "version.txt"), release.version, token);
        await SaveSettingsAsync();
        await CreateDesktopShortcutAsync();
        CleanupTempFiles();
        progressBar.Value = 100;
        progressText.Text = $"نسخهٔ {release.version} نصب شد";
        SetState("نصب با موفقیت انجام شد", $"محل نصب: {installDirectory}");
    }

    private string GetInitialInstallParent()
    {
        if (!string.IsNullOrWhiteSpace(installDirectory))
        {
            var parent = Directory.GetParent(installDirectory)?.FullName;
            if (!string.IsNullOrWhiteSpace(parent) && Directory.Exists(parent)) return parent;
        }
        var documents = Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments);
        return Directory.Exists(documents) ? documents : Environment.GetFolderPath(Environment.SpecialFolder.UserProfile);
    }

    private async Task<ReleaseInfo?> TryReadCachedReleaseAsync()
    {
        try
        {
            if (!File.Exists(CachedReleasePath)) return null;
            return JsonSerializer.Deserialize<ReleaseInfo>(await File.ReadAllTextAsync(CachedReleasePath), JsonOptions);
        }
        catch { return null; }
    }

    private async Task<ReleaseInfo> FetchReleaseInfoAsync(CancellationToken token)
    {
        using var response = await http.GetAsync(DownloadsUrl + "version.json", HttpCompletionOption.ResponseHeadersRead, token);
        response.EnsureSuccessStatusCode();
        await using var stream = await response.Content.ReadAsStreamAsync(token);
        return await JsonSerializer.DeserializeAsync<ReleaseInfo>(stream, JsonOptions, token)
            ?? throw new InvalidDataException("فایل version.json خالی یا نامعتبر است.");
    }

    private static void ValidateReleaseInfo(ReleaseInfo release)
    {
        if (string.IsNullOrWhiteSpace(release.version)) throw new InvalidDataException("شمارهٔ نسخه در version.json موجود نیست.");
        if (string.IsNullOrWhiteSpace(release.sha256) || release.sha256.Length != 64 || !release.sha256.All(Uri.IsHexDigit))
            throw new InvalidDataException("هش SHA-256 در version.json معتبر نیست.");
        if (string.IsNullOrWhiteSpace(release.gameZip) || Path.GetFileName(release.gameZip) != release.gameZip)
            throw new InvalidDataException("نام gameZip باید فقط نام فایل باشد.");
    }

    private async Task DownloadGameZipAsync(ReleaseInfo release, CancellationToken token)
    {
        var url = DownloadsUrl + Uri.EscapeDataString(release.gameZip);
        var buffer = new byte[128 * 1024];
        long totalBytes = -1;
        lastSpeedBytes = 0;
        lastSpeedTick = Stopwatch.GetTimestamp();
        currentSpeed = 0;

        while (true)
        {
            token.ThrowIfCancellationRequested();
            if (isPaused)
            {
                SetState("دانلود متوقف شده است", "برای ادامه، دکمهٔ «ادامه» را بزنید.");
                await (resumeSignal?.Task ?? Task.CompletedTask).WaitAsync(token);
                continue;
            }

            var offset = File.Exists(PartialZipPath) ? new FileInfo(PartialZipPath).Length : 0;
            using var requestCts = CancellationTokenSource.CreateLinkedTokenSource(token);
            activeRequestCancellation = requestCts;
            using var request = new HttpRequestMessage(HttpMethod.Get, url);
            if (offset > 0) request.Headers.Range = new RangeHeaderValue(offset, null);

            try
            {
                using var response = await http.SendAsync(request, HttpCompletionOption.ResponseHeadersRead, requestCts.Token);
                response.EnsureSuccessStatusCode();
                if (offset > 0 && (response.StatusCode != HttpStatusCode.PartialContent || response.Content.Headers.ContentRange?.From != offset))
                    throw new InvalidDataException("سرور پاسخ معتبر HTTP Range نداد؛ برای جلوگیری از خراب‌شدن فایل ادامه متوقف شد.");
                if (offset == 0 && response.StatusCode != HttpStatusCode.OK && response.StatusCode != HttpStatusCode.PartialContent)
                    throw new HttpRequestException("پاسخ سرور برای دریافت game.zip معتبر نیست.");

                totalBytes = response.Content.Headers.ContentRange?.Length ??
                    (response.Content.Headers.ContentLength is long length ? offset + length : -1);
                await using var input = await response.Content.ReadAsStreamAsync(requestCts.Token);
                await using var output = new FileStream(PartialZipPath, offset > 0 ? FileMode.Append : FileMode.Create,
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
                    throw new EndOfStreamException("دانلود کامل نشد؛ با تلاش دوباره از همان نقطه ادامه می‌یابد.");
                return;
            }
            catch (OperationCanceledException) when (!token.IsCancellationRequested && requestCts.IsCancellationRequested)
            {
                // The partial file is retained; the next request starts at its current byte length.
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
        if (InvokeRequired)
        {
            BeginInvoke(new Action(() => UpdateDownloadProgress(received, total)));
            return;
        }

        var tick = Stopwatch.GetTimestamp();
        var elapsed = (tick - lastSpeedTick) / (double)Stopwatch.Frequency;
        if (elapsed >= 0.25)
        {
            currentSpeed = Math.Max(0, received - lastSpeedBytes) / elapsed;
            lastSpeedBytes = received;
            lastSpeedTick = tick;
        }
        if (total > 0)
        {
            var percent = Math.Clamp(received * 100d / total, 0, 100);
            progressBar.Value = (int)percent;
            progressText.Text = $"{percent:0.0}%   •   {FormatBytes(received)} / {FormatBytes(total)}   •   {FormatBytesPerSecond(currentSpeed)}";
        }
        else
        {
            progressText.Text = $"{FormatBytes(received)} دریافت‌شده   •   {FormatBytesPerSecond(currentSpeed)}";
        }
    }

    private static string FormatBytes(long bytes) => $"{bytes / 1024d / 1024d:0.0} MB";
    private static string FormatBytesPerSecond(double bytesPerSecond) => $"{bytesPerSecond / 1024d / 1024d:0.00} MB/s";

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
            await Task.Run(() => CopyDirectoryContents(Path.GetDirectoryName(executable)!, installDirectory), token);
        }
        finally { TryDeleteDirectory(staging); }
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
            var shellType = Type.GetTypeFromProgID("WScript.Shell")
                ?? throw new InvalidOperationException("ساخت میان‌بُر در این نسخهٔ ویندوز در دسترس نیست.");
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

    private void PauseDownload()
    {
        if (!isBusy || isPaused) return;
        isPaused = true;
        resumeSignal = new TaskCompletionSource<bool>(TaskCreationOptions.RunContinuationsAsynchronously);
        pauseButton.Visible = false;
        resumeButton.Visible = true;
        activeRequestCancellation?.Cancel();
        SetState("در حال توقف دانلود...", "فایل ناقص حفظ می‌شود تا ادامه از همان بایت انجام شود.");
    }

    private void ResumeDownload()
    {
        if (!isBusy || !isPaused) return;
        isPaused = false;
        resumeButton.Visible = false;
        pauseButton.Visible = true;
        lastSpeedBytes = File.Exists(PartialZipPath) ? new FileInfo(PartialZipPath).Length : 0;
        lastSpeedTick = Stopwatch.GetTimestamp();
        resumeSignal?.TrySetResult(true);
        SetState("ادامهٔ دانلود", "اتصال با درخواست HTTP Range از نقطهٔ توقف ادامه پیدا می‌کند.");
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
        try
        {
            Process.Start(new ProcessStartInfo(GameExecutable)
            {
                WorkingDirectory = installDirectory,
                UseShellExecute = true
            });
        }
        catch (Exception ex) { SetState("اجرای بازی ناموفق بود", ex.Message); }
    }

    private void SetBusyControls(bool busy)
    {
        if (IsDisposed || Disposing) return;
        actionButton.Enabled = !busy;
        updateButton.Enabled = !busy;
        pauseButton.Visible = false;
        resumeButton.Visible = false;
        cancelButton.Visible = busy;
        if (busy)
        {
            actionButton.Text = "در حال آماده‌سازی...";
        }
        else
        {
            UpdateActionState(updateStatus: false);
        }
    }

    private void UpdateActionState(bool updateStatus = true)
    {
        if (IsDisposed || Disposing) return;
        var installed = File.Exists(GameExecutable);
        var cached = File.Exists(ZipPath) && File.Exists(CachedReleasePath);
        actionButton.Text = installed ? "شروع بازی" : cached ? "انتخاب محل نصب" : "دانلود بازی";
        actionButton.Enabled = !isBusy;
        updateButton.Visible = installed;
        updateButton.Enabled = !isBusy;
        updateButton.Margin = new Padding(installed ? 5 : 0, 0, 5, 0);
        if (!updateStatus) return;
        if (installed)
        {
            var versionPath = Path.Combine(installDirectory, "version.txt");
            var version = File.Exists(versionPath) ? File.ReadAllText(versionPath).Trim() : "نصب‌شده";
            SetState($"بازی آمادهٔ اجرا است  •  {version}", $"محل نصب: {installDirectory}");
        }
        else if (cached)
        {
            SetState("دانلود کامل و آمادهٔ نصب است", "برای انتخاب درایو و نصب بازی، دکمهٔ «انتخاب محل نصب» را بزنید.");
        }
        else
        {
            SetState("آمادهٔ ورود به میدان؟", "دانلود را شروع کنید؛ پس از تکمیل، محل نصب را انتخاب خواهید کرد.");
        }
    }

    private void SetState(string title, string detail)
    {
        if (IsDisposed || Disposing) return;
        if (InvokeRequired)
        {
            BeginInvoke(new Action(() => SetState(title, detail)));
            return;
        }
        stateLabel.Text = title;
        detailLabel.Text = detail;
    }

    private void LoadSettings()
    {
        try
        {
            if (!File.Exists(settingsPath)) return;
            var settings = JsonSerializer.Deserialize<LauncherSettings>(File.ReadAllText(settingsPath), JsonOptions);
            if (!string.IsNullOrWhiteSpace(settings?.InstallDirectory))
                installDirectory = settings.InstallDirectory;
        }
        catch { installDirectory = ""; }
    }

    private async Task<ReleaseInfo?> TryReadCachedReleaseAsync()
    {
        try
        {
            if (!File.Exists(CachedReleasePath)) return null;
            return JsonSerializer.Deserialize<ReleaseInfo>(await File.ReadAllTextAsync(CachedReleasePath), JsonOptions);
        }
        catch { return null; }
    }

    private void CleanupTempFiles()
    {
        TryDelete(ZipPath);
        TryDelete(PartialZipPath);
        TryDelete(CachedReleasePath);
        TryDelete(Path.Combine(tempDirectory, "download-version.txt"));
        TryDeleteDirectory(tempDirectory);
    }

    private static void TryDelete(string path) { try { if (File.Exists(path)) File.Delete(path); } catch { } }
    private static void TryDeleteDirectory(string path) { try { if (Directory.Exists(path)) Directory.Delete(path, recursive: true); } catch { } }

    private static void OpenUrl(string url)
    {
        try { Process.Start(new ProcessStartInfo(url) { UseShellExecute = true }); }
        catch { }
    }

    private static void DragWindow(object? sender, MouseEventArgs e)
    {
        if (e.Button != MouseButtons.Left) return;
        var control = sender as Control;
        var form = control?.FindForm();
        if (form is null) return;
        ReleaseCapture();
        SendMessage(form.Handle, 0xA1, 0x2, 0);
    }

    [DllImport("user32.dll")] private static extern bool ReleaseCapture();
    [DllImport("user32.dll", EntryPoint = "SendMessageW")] private static extern IntPtr SendMessage(IntPtr hWnd, int msg, int wParam, int lParam);

    private void RefreshRoundedRegion()
    {
        using var path = new GraphicsPath();
        const int radius = 18;
        var rect = new Rectangle(0, 0, Width, Height);
        path.AddArc(rect.Left, rect.Top, radius, radius, 180, 90);
        path.AddArc(rect.Right - radius, rect.Top, radius, radius, 270, 90);
        path.AddArc(rect.Right - radius, rect.Bottom - radius, radius, radius, 0, 90);
        path.AddArc(rect.Left, rect.Bottom - radius, radius, radius, 90, 90);
        path.CloseFigure();
        Region?.Dispose();
        Region = new Region(path);
    }

    protected override void OnResize(EventArgs e)
    {
        base.OnResize(e);
        if (IsHandleCreated) RefreshRoundedRegion();
    }

    protected override void OnFormClosing(FormClosingEventArgs e)
    {
        if (isBusy && downloadCancellation is not null && !userCancelled)
        {
            // Closing the launcher preserves the partial download for a later Range resume.
            isPaused = false;
            resumeSignal?.TrySetResult(true);
            downloadCancellation.Cancel();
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
    private readonly Color normalColor;
    public Color HoverColor { get; }
    public int CornerRadius { get; set; } = 11;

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
        UseCompatibleTextRendering = false;
        Cursor = Cursors.Hand;
        TabStop = true;
        SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint, true);
    }

    protected override void OnMouseEnter(EventArgs e) { base.OnMouseEnter(e); BackColor = HoverColor; Invalidate(); }
    protected override void OnMouseLeave(EventArgs e) { base.OnMouseLeave(e); BackColor = normalColor; Invalidate(); }
    protected override void OnEnabledChanged(EventArgs e) { base.OnEnabledChanged(e); ForeColor = Enabled ? Color.White : ColorTranslator.FromHtml("#758196"); Invalidate(); }

    protected override void OnSizeChanged(EventArgs e)
    {
        base.OnSizeChanged(e);
        if (Width <= 0 || Height <= 0) return;
        using var path = RoundedPath(new Rectangle(0, 0, Width, Height), CornerRadius);
        Region?.Dispose();
        Region = new Region(path);
    }

    private static GraphicsPath RoundedPath(Rectangle r, int radius)
    {
        var path = new GraphicsPath();
        var d = Math.Max(1, Math.Min(radius * 2, Math.Min(r.Width, r.Height)));
        path.AddArc(r.Left, r.Top, d, d, 180, 90);
        path.AddArc(r.Right - d, r.Top, d, d, 270, 90);
        path.AddArc(r.Right - d, r.Bottom - d, d, d, 0, 90);
        path.AddArc(r.Left, r.Bottom - d, d, d, 90, 90);
        path.CloseFigure();
        return path;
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
        var d = Math.Max(1, Math.Min(CornerRadius * 2, Math.Min(Width, Height)));
        path.AddArc(0, 0, d, d, 180, 90);
        path.AddArc(Width - d, 0, d, d, 270, 90);
        path.AddArc(Width - d, Height - d, d, d, 0, 90);
        path.AddArc(0, Height - d, d, d, 90, 90);
        path.CloseFigure();
        Region?.Dispose();
        Region = new Region(path);
    }
}

internal sealed class SmoothProgressBar : Control
{
    private int value;
    public int Value { get => value; set { this.value = Math.Clamp(value, 0, 100); Invalidate(); } }
    public Color TrackColor { get; set; } = Color.FromArgb(12, 16, 22);
    public Color FillColor { get; set; } = Color.FromArgb(0, 180, 216);

    public SmoothProgressBar()
    {
        SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint, true);
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        if (Width <= 0 || Height <= 0) return;
        e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
        using var track = MakeCapsule(new Rectangle(0, 0, Width - 1, Height - 1));
        using var trackBrush = new SolidBrush(TrackColor);
        e.Graphics.FillPath(trackBrush, track);
        if (Value <= 0) return;
        var fillWidth = Math.Max(Height, (Width - 1) * Value / 100);
        using var fill = MakeCapsule(new Rectangle(0, 0, Math.Min(Width - 1, fillWidth), Height - 1));
        using var fillBrush = new SolidBrush(FillColor);
        e.Graphics.FillPath(fillBrush, fill);
    }

    private static GraphicsPath MakeCapsule(Rectangle r)
    {
        var path = new GraphicsPath();
        var d = Math.Max(1, Math.Min(r.Height, r.Width));
        path.AddArc(r.Left, r.Top, d, d, 90, 180);
        path.AddArc(r.Right - d, r.Top, d, d, 270, 180);
        path.CloseFigure();
        return path;
    }
}
