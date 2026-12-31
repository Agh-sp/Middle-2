using System;
using System.Diagnostics;
using System.Globalization;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Net.Http;
using System.Net.Http.Headers;
using System.Net.Http.Json;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text.Json;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;
using Microsoft.Web.WebView2.Core;
using Microsoft.Web.WebView2.WinForms;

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
    public string? gameExeSha256 { get; set; }
    public string? launcherVersion { get; set; }
    public string? launcherUrl { get; set; }
    public string? launcherSha256 { get; set; }
    public string? notes { get; set; }
    public List<ReleaseFile> files { get; set; } = new();
}

internal sealed class ReleaseFile
{
    public string path { get; set; } = "";
    public string sha256 { get; set; } = "";
}

internal sealed class LauncherSettings
{
    public string InstallDirectory { get; set; } = "";
}

internal sealed class LauncherWindow : Form
{
    private const string DownloadsUrl = "https://middleeastdefense.ir/middleeastdefense2/downloads/";
    private const string FileBaseUrl = DownloadsUrl + "files/";
    private const string LoginApiUrl = "https://middleeastdefense.ir/api/med2/login";
    private const string AccountPageUrl = "https://middleeastdefense.ir/middleeastdefense2";
    private const string WebsiteUrl = "https://middleeastdefense.ir";
    private const string LauncherVersion = "1.1.0";
    private static readonly Color WindowColor = ColorTranslator.FromHtml("#0F131A");
    private static readonly Color CardColor = ColorTranslator.FromHtml("#161C26");
    private static readonly Color AccentColor = ColorTranslator.FromHtml("#D4AF37");
    private static readonly Color TextColor = ColorTranslator.FromHtml("#F4F7FB");
    private static readonly Color MutedColor = ColorTranslator.FromHtml("#9AA7B8");
    private static readonly JsonSerializerOptions JsonOptions = new() { PropertyNameCaseInsensitive = true };

    private readonly HttpClient http = new(new HttpClientHandler
    {
        AutomaticDecompression = DecompressionMethods.GZip | DecompressionMethods.Deflate | DecompressionMethods.Brotli
    })
    {
        Timeout = TimeSpan.FromMinutes(20),
        DefaultRequestVersion = HttpVersion.Version11,
        DefaultVersionPolicy = HttpVersionPolicy.RequestVersionExact
    };
    private readonly System.Windows.Forms.Timer serverStatusTimer = new() { Interval = 15_000 };
    private bool serverStatusCheckInProgress;
    private readonly WebView2 browser = new() { Dock = DockStyle.Fill };
    private ReleaseInfo? currentRelease;
    private string currentStatus = "در حال بررسی فایل‌ها...";
    private string currentDetail = "نسخه و فایل‌های بازی بررسی می‌شوند.";
    private double currentProgress;
    private bool progressIndeterminate;
    private string currentProgressLabel = "0% · 0.0 MB/s";
    private bool serverOnline;
    private readonly string tempDirectory = Path.Combine(Path.GetTempPath(), "MD2_Setup");
    private readonly string settingsPath = Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
        "MiddleEastDefense2", "launcher.json");

    private readonly Label stateLabel = new();
    private readonly Label detailLabel = new();
    private readonly Label progressText = new();
    private readonly Label patchNotesLabel = new();
    private readonly Label serverStatusLabel = new();
    private readonly Label gameVersionLabel = new();
    private readonly SmoothProgressBar progressBar = new();
    private readonly ModernButton actionButton = new("شروع بازی", AccentColor, ColorTranslator.FromHtml("#0794B2"));
    private readonly ModernButton updateButton = new("به‌روزرسانی", ColorTranslator.FromHtml("#263244"), ColorTranslator.FromHtml("#34445B"));
    private readonly ModernButton settingsButton = new("⚙", ColorTranslator.FromHtml("#263244"), ColorTranslator.FromHtml("#34445B"));
    private HeroPanel? heroPanel;
    private TableLayoutPanel? rootLayout;
    private Panel? progressFooter;
    private bool startupVerified;
    private string authenticatedUsername = "";
    private string authenticatedPassword = "";
    private string authenticatedNickname = "";
    private readonly TextBox usernameInput = new();
    private readonly TextBox passwordInput = new();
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
    private long lastUiProgressTick;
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
        ClientSize = new Size(1040, 600);
        MinimumSize = MaximumSize = new Size(1040, 600);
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
        actionButton.Enabled = false;
        updateButton.Enabled = false;
        serverStatusTimer.Tick += async (_, _) => await UpdateServerStatusAsync();
        Shown += async (_, _) =>
        {
            serverStatusTimer.Start();
            try
            {
                await InitializeWebViewAsync();
                await InitializeOnlineStateAsync();
            }
            catch (Exception ex)
            {
                MessageBox.Show(this, "لانچر شروع نشد. بررسی کنید WebView2 Runtime نصب باشد.\n" + ex.Message,
                    "خطای لانچر", MessageBoxButtons.OK, MessageBoxIcon.Error);
                Close();
            }
        };
        RefreshRoundedRegion();
    }

    private void BuildLayout()
    {
        browser.Dock = DockStyle.Fill;
        browser.DefaultBackgroundColor = Color.FromArgb(9, 13, 20);
        Controls.Add(browser);
    }

    protected override CreateParams CreateParams
    {
        get
        {
            var parameters = base.CreateParams;
            parameters.ClassStyle |= 0x00020000; // CS_DROPSHADOW
            return parameters;
        }
    }

    private async Task InitializeWebViewAsync()
    {
        var dataDirectory = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "MiddleEastDefense2", "WebView2");
        Directory.CreateDirectory(dataDirectory);
        var environment = await CoreWebView2Environment.CreateAsync(null, dataDirectory);
        await browser.EnsureCoreWebView2Async(environment);
        browser.CoreWebView2.Settings.AreDefaultContextMenusEnabled = false;
        browser.CoreWebView2.Settings.AreDevToolsEnabled = false;
        browser.CoreWebView2.Settings.IsStatusBarEnabled = false;
        browser.CoreWebView2.Settings.IsZoomControlEnabled = false;
        browser.CoreWebView2.Settings.IsPasswordAutosaveEnabled = false;
        browser.CoreWebView2.Settings.IsGeneralAutofillEnabled = false;
        browser.CoreWebView2.WebMessageReceived += OnWebMessageReceived;
        browser.CoreWebView2.NavigateToString(BuildEmbeddedUi());
    }

    private string BuildEmbeddedUi()
    {
        var html = ReadEmbeddedText("MiddleEastDefense2.Launcher.ui.launcher.html");
        var css = ReadEmbeddedText("MiddleEastDefense2.Launcher.ui.launcher.css");
        var js = ReadEmbeddedText("MiddleEastDefense2.Launcher.ui.launcher.js");
        var logo = ReadEmbeddedBase64("MiddleEastDefense2.Launcher.logo.png");
        var arabicFont = ReadEmbeddedBase64("MiddleEastDefense2.Launcher.ui.fonts.arabic.woff2");
        var latinFont = ReadEmbeddedBase64("MiddleEastDefense2.Launcher.ui.fonts.latin.woff2");
        css = css.Replace("{{FONT_AR}}", arabicFont).Replace("{{FONT_LATIN}}", latinFont).Replace("{{LOGO}}", "data:image/png;base64," + logo);
        return html.Replace("{{CSS}}", css).Replace("{{JS}}", js).Replace("{{LOGO}}", "data:image/png;base64," + logo);
    }

    private static string ReadEmbeddedText(string name)
    {
        using var stream = typeof(LauncherWindow).Assembly.GetManifestResourceStream(name)
            ?? throw new InvalidOperationException("منبع رابط کاربری پیدا نشد: " + name);
        using var reader = new StreamReader(stream, System.Text.Encoding.UTF8);
        return reader.ReadToEnd();
    }

    private static string ReadEmbeddedBase64(string name)
    {
        using var stream = typeof(LauncherWindow).Assembly.GetManifestResourceStream(name)
            ?? throw new InvalidOperationException("منبع تعبیه‌شده پیدا نشد: " + name);
        using var memory = new MemoryStream();
        stream.CopyTo(memory);
        return Convert.ToBase64String(memory.ToArray());
    }

    private async void OnWebMessageReceived(object? sender, CoreWebView2WebMessageReceivedEventArgs e)
    {
        try
        {
            using var document = JsonDocument.Parse(e.WebMessageAsJson);
            var root = document.RootElement;
            var type = root.TryGetProperty("type", out var typeNode) ? typeNode.GetString() : "";
            switch (type)
            {
                case "ready": SendUiState(); break;
                case "login":
                    await AuthenticatePlayerAsync(root.GetProperty("username").GetString() ?? "", root.GetProperty("password").GetString() ?? "");
                    break;
                case "launch": await OnPrimaryActionAsync(); break;
                case "pause": PauseDownload(); break;
                case "resume": ResumeDownload(); break;
                case "cancel": CancelDownload(); break;
                case "chooseInstall": await ChangeInstallLocationAsync(); break;
                case "repair": await DownloadAndInstallAsync(autoInstallExisting: true, forceRepair: true); break;
                case "check": await InitializeOnlineStateAsync(); break;
                case "minimize": WindowState = FormWindowState.Minimized; break;
                case "close": Close(); break;
                case "drag": BeginNativeDrag(); break;
                case "website": case "store": case "support": case "register": OpenUrl(WebsiteUrl); break;
                case "forgot": OpenUrl(AccountPageUrl); break;
                case "socialTelegram": OpenUrl("https://t.me/"); break;
                case "socialInstagram": OpenUrl("https://instagram.com/"); break;
                case "socialDiscord": OpenUrl("https://discord.com/"); break;
            }
        }
        catch (Exception ex) { PostUi(new { message = ex.Message }); }
    }

    private void BeginNativeDrag()
    {
        ReleaseCapture();
        SendMessage(Handle, 0xA1, 0x2, 0);
    }

    private void PostUi(object payload)
    {
        if (IsDisposed || Disposing) return;
        try
        {
            var core = browser.CoreWebView2;
            if (core is null) return;
            var json = JsonSerializer.Serialize(payload);
            _ = core.ExecuteScriptAsync("window.md2Receive(" + json + ")");
        }
        catch (InvalidOperationException) { }
    }

    private void SendUiState(string? message = null)
    {
        PostUi(new
        {
            loggedIn = !string.IsNullOrWhiteSpace(authenticatedUsername),
            username = authenticatedUsername,
            nickname = authenticatedNickname,
            busy = isBusy,
            ready = startupVerified,
            installed = File.Exists(GameExecutable),
            version = currentRelease?.version ?? "",
            notes = currentRelease?.notes ?? "",
            server = serverOnline,
            launcherVersion = GetLauncherVersionString(),
            installPath = installDirectory,
            status = currentStatus,
            detail = currentDetail,
            progress = currentProgress,
            speed = currentSpeed / 1024d / 1024d,
            progressLabel = currentProgressLabel,
            indeterminate = progressIndeterminate,
            paused = isPaused,
            message
        });
    }

    private void BuildHeroLabels()
    {
        if (heroPanel is null) return;
        var brand = new Label
        {
            Text = "MIDDLE EAST\nDEFENSE 2",
            Bounds = new Rectangle(28, 36, 300, 86),
            Font = new Font("Segoe UI", 24F, FontStyle.Bold),
            ForeColor = Color.White,
            TextAlign = ContentAlignment.MiddleLeft,
            RightToLeft = RightToLeft.No,
            UseCompatibleTextRendering = false
        };
        heroPanel.Controls.Add(brand);

        var tagline = new Label
        {
            Text = "نسخه رسمی بازی",
            Bounds = new Rectangle(31, 126, 292, 25),
            Font = new Font("Segoe UI", 8.5F, FontStyle.Bold),
            ForeColor = ColorTranslator.FromHtml("#A7B4C5"),
            TextAlign = ContentAlignment.MiddleLeft,
            RightToLeft = RightToLeft.No,
            UseCompatibleTextRendering = false
        };
        heroPanel.Controls.Add(tagline);

        serverStatusLabel.SetBounds(28, 337, 290, 28);
        serverStatusLabel.Font = new Font("Segoe UI", 10F, FontStyle.Bold);
        serverStatusLabel.ForeColor = AccentColor;
        serverStatusLabel.Text = "● سرور ایران: در حال بررسی";
        serverStatusLabel.TextAlign = ContentAlignment.MiddleLeft;
        serverStatusLabel.RightToLeft = RightToLeft.Yes;
        serverStatusLabel.UseCompatibleTextRendering = false;
        heroPanel.Controls.Add(serverStatusLabel);

        gameVersionLabel.SetBounds(28, 368, 290, 24);
        gameVersionLabel.Font = new Font("Segoe UI", 9F);
        gameVersionLabel.ForeColor = ColorTranslator.FromHtml("#C5CFDC");
        gameVersionLabel.Text = "نسخهٔ بازی: —";
        gameVersionLabel.TextAlign = ContentAlignment.MiddleLeft;
        gameVersionLabel.RightToLeft = RightToLeft.Yes;
        gameVersionLabel.UseCompatibleTextRendering = false;
        heroPanel.Controls.Add(gameVersionLabel);
    }

    private Control BuildHeader()
    {
        var header = new Panel { Dock = DockStyle.Fill, BackColor = ColorTranslator.FromHtml("#10151D"), Margin = Padding.Empty };
        header.MouseDown += DragWindow;
        var title = new Label { Text = "🇮🇷  دفاع خاورمیانه ۲", Bounds = new Rectangle(18, 8, 250, 32), Font = new Font("Segoe UI", 10F, FontStyle.Bold), ForeColor = TextColor, TextAlign = ContentAlignment.MiddleLeft, UseCompatibleTextRendering = false };
        title.MouseDown += DragWindow; header.Controls.Add(title);
        var logoFrame = new Panel { Bounds = new Rectangle(421, 3, 118, 43), BackColor = ColorTranslator.FromHtml("#272315") };
        var logo = new PictureBox { Image = LoadEmbeddedLogo(), Dock = DockStyle.Fill, SizeMode = PictureBoxSizeMode.Zoom, Padding = new Padding(12, 5, 12, 5), BackColor = Color.Transparent };
        logoFrame.Controls.Add(logo); header.Controls.Add(logoFrame);
        var nav = new[] { "وب‌سایت", "فروشگاه", "پشتیبانی" };
        for (var i = 0; i < nav.Length; i++)
        {
            var button = new ModernButton(nav[i], ColorTranslator.FromHtml("#1A2029"), ColorTranslator.FromHtml("#2B3442"))
            { Bounds = new Rectangle(310 - i * 96, 51, 88, 28), CornerRadius = 5, Font = new Font("Segoe UI", 8.5F, FontStyle.Bold) };
            button.Click += (_, _) => OpenUrl(AccountPageUrl); header.Controls.Add(button);
        }
        var social = new[] { ("TG", "https://t.me/"), ("IG", "https://instagram.com/"), ("DS", "https://discord.com/") };
        for (var i = 0; i < social.Length; i++)
        {
            var item = social[i]; var button = new ModernButton(item.Item1, ColorTranslator.FromHtml("#1A2029"), ColorTranslator.FromHtml("#2B3442"))
            { Bounds = new Rectangle(18 + i * 42, 49, 36, 29), CornerRadius = 6, Font = new Font("Segoe UI", 8F, FontStyle.Bold) };
            button.Click += (_, _) => OpenUrl(item.Item2); header.Controls.Add(button);
        }
        var settings = new ModernButton("⚙", WindowColor, CardColor) { Bounds = new Rectangle(846, 8, 30, 30), CornerRadius = 7, Font = new Font("Segoe UI Symbol", 12F), AccessibleName = "تنظیمات" };
        settings.Click += (_, _) => ShowSettingsMenu(); header.Controls.Add(settings);
        var minimize = new ModernButton("—", WindowColor, CardColor) { Bounds = new Rectangle(882, 8, 30, 30), CornerRadius = 7, Font = new Font("Segoe UI Symbol", 12F) };
        minimize.Click += (_, _) => WindowState = FormWindowState.Minimized; header.Controls.Add(minimize);
        var close = new ModernButton("✕", WindowColor, ColorTranslator.FromHtml("#48232B")) { Bounds = new Rectangle(918, 8, 30, 30), CornerRadius = 7, Font = new Font("Segoe UI Symbol", 11F), ForeColor = ColorTranslator.FromHtml("#FF7383") };
        close.Click += (_, _) => Close(); header.Controls.Add(close);
        return header;
    }

    private Control BuildOperationsPanel()
    {
        var panel = new RoundedPanel
        {
            Dock = DockStyle.Fill,
            Margin = new Padding(10, 0, 0, 0),
            Padding = new Padding(24, 20, 24, 18),
            BackColor = CardColor,
            CornerRadius = 18
        };
        var layout = new TableLayoutPanel
        {
            Dock = DockStyle.Fill,
            ColumnCount = 1,
            RowCount = 6,
            BackColor = CardColor,
            Padding = Padding.Empty,
            Margin = Padding.Empty,
            RightToLeft = RightToLeft.Yes
        };
        layout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
        layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 36));
        layout.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 36));
        layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 46));
        layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 30));
        layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 62));
        panel.Controls.Add(layout);

        var newsHeading = new Label
        {
            Text = "آخرین تغییرات و اخبار",
            Dock = DockStyle.Fill,
            Font = new Font("Segoe UI", 15F, FontStyle.Bold),
            ForeColor = TextColor,
            TextAlign = ContentAlignment.MiddleRight,
            RightToLeft = RightToLeft.Yes,
            UseCompatibleTextRendering = false,
            Margin = Padding.Empty
        };
        layout.Controls.Add(newsHeading, 0, 0);

        var notesCard = new RoundedPanel
        {
            Dock = DockStyle.Fill,
            Margin = new Padding(0, 5, 0, 12),
            Padding = new Padding(14),
            BackColor = ColorTranslator.FromHtml("#111720"),
            CornerRadius = 12
        };
        patchNotesLabel.Dock = DockStyle.Fill;
        patchNotesLabel.Font = new Font("Segoe UI", 10F, FontStyle.Regular);
        patchNotesLabel.ForeColor = ColorTranslator.FromHtml("#C3CDDA");
        patchNotesLabel.TextAlign = ContentAlignment.TopRight;
        patchNotesLabel.RightToLeft = RightToLeft.Yes;
        patchNotesLabel.UseCompatibleTextRendering = false;
        patchNotesLabel.AutoEllipsis = true;
        patchNotesLabel.Text = "آخرین تغییرات بازی در این بخش نمایش داده می‌شود.";
        notesCard.Controls.Add(patchNotesLabel);
        layout.Controls.Add(notesCard, 0, 1);

        ConfigureLabel(stateLabel, 12F, FontStyle.Bold, TextColor, ContentAlignment.MiddleRight);
        stateLabel.Text = "در حال بررسی نسخهٔ رسمی...";
        layout.Controls.Add(stateLabel, 0, 2);
        ConfigureLabel(detailLabel, 9F, FontStyle.Regular, MutedColor, ContentAlignment.MiddleRight);
        detailLabel.AutoEllipsis = true;
        detailLabel.Text = "لانچر پیش از فعال‌کردن بازی، نسخه و سلامت فایل‌ها را کنترل می‌کند.";
        layout.Controls.Add(detailLabel, 0, 3);

        var actionStatus = new Label
        {
            Text = "نسخهٔ لانچر: " + GetLauncherVersionString(),
            Dock = DockStyle.Fill,
            Font = new Font("Segoe UI", 8.5F),
            ForeColor = ColorTranslator.FromHtml("#77859A"),
            TextAlign = ContentAlignment.MiddleRight,
            RightToLeft = RightToLeft.Yes,
            UseCompatibleTextRendering = false
        };
        layout.Controls.Add(actionStatus, 0, 4);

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
        ConfigureActionButton(actionButton, 224, 52, 10.5F, FontStyle.Bold);
        actionButton.Text = "ورود به حساب";
        actionButton.Click += async (_, _) => await OnPrimaryActionAsync();
        ConfigureActionButton(updateButton, 126, 52, 9F, FontStyle.Bold);
        updateButton.Click += async (_, _) => await DownloadAndInstallAsync(autoInstallExisting: true);
        ConfigureActionButton(settingsButton, 52, 52, 17F, FontStyle.Bold);
        settingsButton.Font = new Font("Segoe UI Symbol", 16F, FontStyle.Regular);
        settingsButton.CornerRadius = 15;
        settingsButton.AccessibleName = "تنظیمات";
        settingsButton.Click += (_, _) => ShowSettingsMenu();
        ConfigureActionButton(pauseButton, 98, 52, 9F, FontStyle.Bold);
        pauseButton.Click += (_, _) => PauseDownload();
        ConfigureActionButton(resumeButton, 98, 52, 9F, FontStyle.Bold);
        resumeButton.Click += (_, _) => ResumeDownload();
        ConfigureActionButton(cancelButton, 76, 52, 9F, FontStyle.Bold);
        cancelButton.Click += (_, _) => CancelDownload();
        pauseButton.Visible = resumeButton.Visible = cancelButton.Visible = false;
        actions.Controls.Add(actionButton);
        actions.Controls.Add(updateButton);
        actions.Controls.Add(settingsButton);
        actions.Controls.Add(pauseButton);
        actions.Controls.Add(resumeButton);
        actions.Controls.Add(cancelButton);
        layout.Controls.Add(actions, 0, 5);
        panel.Controls.Add(layout);
        return panel;
    }

    private Control BuildFooter()
    {
        var footer = new TableLayoutPanel
        {
            Dock = DockStyle.Fill,
            ColumnCount = 1,
            RowCount = 2,
            BackColor = WindowColor,
            Padding = new Padding(22, 0, 22, 2),
            Margin = Padding.Empty,
            RightToLeft = RightToLeft.Yes
        };
        footer.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
        footer.RowStyles.Add(new RowStyle(SizeType.Absolute, 0));
        footer.RowStyles.Add(new RowStyle(SizeType.Percent, 100));

        progressFooter = new Panel { Dock = DockStyle.Fill, BackColor = WindowColor, Margin = Padding.Empty, Visible = false };
        progressText.SetBounds(0, 0, 235, 22);
        progressText.Font = new Font("Segoe UI", 8.5F, FontStyle.Regular);
        progressText.ForeColor = ColorTranslator.FromHtml("#C3CDDA");
        progressText.TextAlign = ContentAlignment.MiddleLeft;
        progressText.RightToLeft = RightToLeft.No;
        progressText.UseCompatibleTextRendering = false;
        progressBar.SetBounds(245, 5, 630, 12);
        progressBar.TrackColor = ColorTranslator.FromHtml("#171E29");
        progressBar.FillColor = AccentColor;
        progressFooter.Controls.Add(progressText);
        progressFooter.Controls.Add(progressBar);
        footer.Controls.Add(progressFooter, 0, 0);

        var bottom = new TableLayoutPanel
        {
            Dock = DockStyle.Fill,
            ColumnCount = 2,
            RowCount = 1,
            BackColor = WindowColor,
            Margin = Padding.Empty,
            Padding = Padding.Empty,
            RightToLeft = RightToLeft.Yes
        };
        bottom.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
        bottom.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 260));
        bottom.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        var siteLabel = new Label
        {
            Text = "© تمامی حقوق برای دفاع خاورمیانه ۲ محفوظ می‌باشد 2026",
            Dock = DockStyle.Fill,
            ForeColor = ColorTranslator.FromHtml("#718096"),
            Cursor = Cursors.Hand,
            TextAlign = ContentAlignment.MiddleCenter,
            Font = new Font("Segoe UI", 8F),
            RightToLeft = RightToLeft.No,
            UseCompatibleTextRendering = false
        };
        siteLabel.Click += (_, _) => OpenUrl(AccountPageUrl);
        bottom.Controls.Add(siteLabel, 0, 0);
        var account = new ModernButton("ساخت حساب / صفحهٔ بازی", ColorTranslator.FromHtml("#1A202C"), ColorTranslator.FromHtml("#263244"))
        {
            Dock = DockStyle.Fill,
            Margin = new Padding(4, 0, 4, 1),
            CornerRadius = 9,
            Font = new Font("Segoe UI", 8.5F, FontStyle.Bold)
        };
        account.Click += (_, _) => OpenUrl(AccountPageUrl);
        bottom.Controls.Add(account, 1, 0);
        footer.Controls.Add(bottom, 0, 1);
        return footer;
    }

    private void ShowSettingsMenu()
    {
        var menu = new ContextMenuStrip { RightToLeft = RightToLeft.Yes, ShowImageMargin = false };
        menu.Items.Add("تغییر محل نصب", null, async (_, _) => await ChangeInstallLocationAsync());
        menu.Items.Add("بررسی و تعمیر فایل‌ها", null, async (_, _) => await DownloadAndInstallAsync(autoInstallExisting: true, forceRepair: true));
        menu.Items.Add("بررسی نسخهٔ جدید", null, async (_, _) => await InitializeOnlineStateAsync());
        menu.Items.Add("صفحهٔ بازی / ساخت حساب", null, (_, _) => OpenUrl(AccountPageUrl));
        menu.Show(settingsButton, new Point(0, settingsButton.Height));
    }

    private static string GetLauncherVersionString()
    {
        return System.Reflection.Assembly.GetExecutingAssembly().GetName().Version?.ToString(3) ?? LauncherVersion;
    }

    private async Task InitializeOnlineStateAsync()
    {
        if (isBusy) return;
        startupVerified = false;
        currentProgress = 0;
        currentSpeed = 0;
        progressIndeterminate = false;
        currentProgressLabel = "0% · 0.0 MB/s";
        actionButton.Enabled = false;
        updateButton.Enabled = false;
        SetState("در حال بررسی فایل‌ها...", "در حال بررسی نسخه و سلامت فایل‌های بازی.");
        try
        {
            var release = await FetchReleaseInfoAsync(CancellationToken.None);
            currentRelease = release;
            ValidateReleaseInfo(release);
            patchNotesLabel.Text = string.IsNullOrWhiteSpace(release.notes)
                ? "آخرین تغییرات بازی در این بخش نمایش داده می‌شود."
                : release.notes.Trim();
            gameVersionLabel.Text = $"نسخهٔ بازی: {release.version}";

            if (await TryScheduleLauncherUpdateAsync(release))
            {
                Close();
                return;
            }

            await UpdateServerStatusAsync();
            SetState("در حال بررسی فایل‌ها...", "نسخهٔ بازی و فایل‌های نصب‌شده بررسی می‌شوند.");
            if (Directory.Exists(installDirectory))
                await DownloadAndInstallAsync(release, autoInstallExisting: true);
            else
                await DownloadAndInstallAsync(release);

            if (startupVerified && File.Exists(GameExecutable))
            {
                startupVerified = true;
                UpdateActionState(updateStatus: false);
                SetState("آماده اجرا", $"نسخهٔ {release.version} نصب و تأیید شد.");
                SendUiState();
            }
        }
        catch (Exception ex)
        {
            startupVerified = false;
            currentProgress = 0;
            currentSpeed = 0;
            progressIndeterminate = false;
            currentProgressLabel = "ناموفق";
            actionButton.Enabled = false;
            updateButton.Enabled = false;
            SetState("خطا در بررسی فایل‌ها", ex.Message);
            SendUiState();
        }
    }

    private async Task UpdateServerStatusAsync()
    {
        if (serverStatusCheckInProgress || IsDisposed || Disposing) return;
        serverStatusCheckInProgress = true;
        try
        {
            const string api = "https://middleeastdefense.ir/middleeastdefense2/api/server_list_json";
            using var requestCts = new CancellationTokenSource(TimeSpan.FromSeconds(15));
            using var response = await http.GetAsync(api, HttpCompletionOption.ResponseHeadersRead, requestCts.Token);
            response.EnsureSuccessStatusCode();
            await using var stream = await response.Content.ReadAsStreamAsync(requestCts.Token);
            using var document = await JsonDocument.ParseAsync(stream, cancellationToken: requestCts.Token);
            var online = document.RootElement.ValueKind == JsonValueKind.Array && document.RootElement.GetArrayLength() > 0;
            serverOnline = online;
            serverStatusLabel.Text = online ? "● سرور ایران: آنلاین" : "● سرور ایران: آفلاین";
            SendUiState();
            serverStatusLabel.ForeColor = online ? AccentColor : ColorTranslator.FromHtml("#E5A65B");
        }
        catch (OperationCanceledException)
        {
            serverOnline = false;
            serverStatusLabel.Text = "● سرور ایران: پاسخ نداد (مهلت ۱۵ ثانیه)";
            SendUiState("پاسخ وضعیت سرور در ۱۵ ثانیه نرسید؛ اتصال شبکه را بررسی کنید.");
            serverStatusLabel.ForeColor = ColorTranslator.FromHtml("#E5A65B");
        }
        catch
        {
            serverOnline = false;
            serverStatusLabel.Text = "● سرور ایران: وضعیت نامشخص";
            SendUiState();
            serverStatusLabel.ForeColor = ColorTranslator.FromHtml("#E5A65B");
        }
        finally
        {
            serverStatusCheckInProgress = false;
        }
    }

    private async Task<bool> IsInstalledGameCurrentAsync(ReleaseInfo release, CancellationToken token = default)
    {
        if (string.IsNullOrWhiteSpace(installDirectory) || !Directory.Exists(installDirectory)) return false;
        var installRoot = Path.GetFullPath(installDirectory);
        if ((File.GetAttributes(installRoot) & FileAttributes.ReparsePoint) != 0)
            throw new InvalidDataException("پوشهٔ اصلی نصب نمی‌تواند symbolic link یا junction باشد.");
        ValidateReleaseInfo(release);
        var rootPrefix = installRoot.TrimEnd(Path.DirectorySeparatorChar) + Path.DirectorySeparatorChar;
        var allowed = new HashSet<string>(StringComparer.OrdinalIgnoreCase) { "version.txt" };
        var manifestPaths = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        var checkedFiles = new List<(ReleaseFile Item, string Relative, string Target, bool Valid)>();
        var verificationIndex = 0;
        foreach (var item in release.files)
        {
            token.ThrowIfCancellationRequested();
            if (isPaused)
                await (resumeSignal?.Task ?? Task.CompletedTask).WaitAsync(token);
            currentProgress = verificationIndex * 100d / release.files.Count;
            progressIndeterminate = false;
            currentProgressLabel = $"بررسی فایل {verificationIndex + 1} از {release.files.Count}";
            SetState("در حال بررسی فایل‌ها...", currentProgressLabel);

            var relative = SafeRelativePath(item.path);
            if (relative.Equals("version.txt", StringComparison.OrdinalIgnoreCase) || !manifestPaths.Add(relative))
                throw new InvalidDataException("مسیر تکراری یا رزروشده در version.json وجود دارد.");
            allowed.Add(relative);
            var target = Path.GetFullPath(Path.Combine(installRoot, relative));
            if (!target.StartsWith(rootPrefix, StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("مسیر فایل manifest از پوشه نصب خارج می‌شود.");
            EnsureNoReparseParents(installRoot, relative);
            var valid = false;
            if (File.Exists(target))
            {
                if ((File.GetAttributes(target) & FileAttributes.ReparsePoint) == 0)
                    valid = string.Equals(await ComputeSha256Async(target, token), item.sha256, StringComparison.OrdinalIgnoreCase);
            }
            else if (Directory.Exists(target))
                throw new InvalidDataException("یک پوشه با مسیر فایل مورد انتظار برخورد دارد: " + relative);
            checkedFiles.Add((item, relative, target, valid));
            verificationIndex++;
            currentProgress = verificationIndex * 100d / release.files.Count;
            currentProgressLabel = $"بررسی فایل {verificationIndex} از {release.files.Count}";
            PostUi(new { progress = currentProgress, speed = 0d, progressLabel = currentProgressLabel, indeterminate = false, busy = isBusy });
        }

        var invalidCount = checkedFiles.Count(f => !f.Valid);
        if (invalidCount * 2 > checkedFiles.Count)
        {
            SetState("در حال دریافت بستهٔ کامل", $"{invalidCount} از {checkedFiles.Count} فایل نیازمند بازیابی‌اند؛ دانلود کامل برای این نصب بهینه‌تر است.");
            return false;
        }

        var repairFiles = checkedFiles.Where(f => !f.Valid).ToList();
        if (repairFiles.Count > 0)
        {
            currentProgress = 0;
            currentSpeed = 0;
            currentProgressLabel = $"بازیابی ۰ از {repairFiles.Count} فایل";
        }
        var repairClock = Stopwatch.StartNew();
        long repairBytes = 0;
        for (var repairIndex = 0; repairIndex < repairFiles.Count; repairIndex++)
        {
            token.ThrowIfCancellationRequested();
            var file = repairFiles[repairIndex];
            SetState("در حال دریافت فایل‌های ناقص...", $"فایل {repairIndex + 1} از {repairFiles.Count}: {file.Relative}");
            Directory.CreateDirectory(Path.GetDirectoryName(file.Target)!);
            if (File.Exists(file.Target) && (File.GetAttributes(file.Target) & FileAttributes.ReparsePoint) != 0)
                File.Delete(file.Target);
            var url = FileBaseUrl + string.Join("/", file.Relative.Split(Path.DirectorySeparatorChar).Select(Uri.EscapeDataString));
            using var response = await http.GetAsync(url, HttpCompletionOption.ResponseHeadersRead, token);
            response.EnsureSuccessStatusCode();
            var fileLength = response.Content.Headers.ContentLength ?? -1;
            var temp = file.Target + ".md2repair-" + Guid.NewGuid().ToString("N");
            try
            {
                await using var input = await response.Content.ReadAsStreamAsync(token);
                var buffer = new byte[81920];
                long fileReceived = 0;
                int read;
                {
                    await using var output = new FileStream(temp, FileMode.CreateNew, FileAccess.Write, FileShare.None, 81920, FileOptions.Asynchronous | FileOptions.WriteThrough);
                    while (true)
                    {
                        if (isPaused)
                        {
                            repairClock.Stop();
                            await (resumeSignal?.Task ?? Task.CompletedTask).WaitAsync(token);
                            repairClock.Start();
                        }
                        read = await input.ReadAsync(buffer.AsMemory(), token);
                        if (read == 0) break;
                        await output.WriteAsync(buffer.AsMemory(0, read), token);
                        fileReceived += read;
                        repairBytes += read;
                        var fileFraction = fileLength > 0 ? Math.Clamp(fileReceived / (double)fileLength, 0, 1) : 0;
                        currentProgress = (repairIndex + fileFraction) * 100d / repairFiles.Count;
                        currentSpeed = repairClock.Elapsed.TotalSeconds > 0 ? repairBytes / repairClock.Elapsed.TotalSeconds : 0;
                        progressIndeterminate = fileLength <= 0;
                        currentProgressLabel = fileLength > 0
                            ? $"{currentProgress:0}% · {currentSpeed / 1024d / 1024d:0.0} MB/s"
                            : $"{FormatBytes(repairBytes)} · {FormatBytesPerSecond(currentSpeed)}";
                        PostUi(new { progress = currentProgress, speed = currentSpeed / 1024d / 1024d, progressLabel = currentProgressLabel, indeterminate = progressIndeterminate, busy = isBusy });
                    }
                    await output.FlushAsync(token);
                }
                if (!string.Equals(await ComputeSha256Async(temp, token), file.Item.sha256, StringComparison.OrdinalIgnoreCase))
                    throw new InvalidDataException("هش فایل دریافت‌شده معتبر نیست؛ فایل نصب جایگزین نشد: " + file.Relative);
                File.Move(temp, file.Target, overwrite: true);
            }
            catch
            {
                TryDelete(temp);
                throw;
            }
        }

        if (repairFiles.Count > 0)
        {
            currentProgress = 100;
            currentSpeed = 0;
            progressIndeterminate = false;
            currentProgressLabel = "100% · 0.0 MB/s";
            PostUi(new { progress = 100d, speed = 0d, progressLabel = currentProgressLabel, indeterminate = false, busy = isBusy });
        }
        RemoveUnexpectedInstallFiles(installRoot, allowed);
        await File.WriteAllTextAsync(Path.Combine(installRoot, "version.txt"), release.version, token);
        return File.Exists(GameExecutable) &&
            string.Equals(await ComputeSha256Async(GameExecutable, token), release.gameExeSha256, StringComparison.OrdinalIgnoreCase);
    }

    private async Task<bool> TryScheduleLauncherUpdateAsync(ReleaseInfo release)
    {
        if (!Version.TryParse(release.launcherVersion, out var offered) || offered is null) return false;
        var currentText = GetLauncherVersionString();
        if (!Version.TryParse(currentText, out var current) || current is null || offered <= current) return false;
        if (string.IsNullOrWhiteSpace(release.launcherUrl) ||
            !Uri.TryCreate(release.launcherUrl, UriKind.Absolute, out var parsedUrl) ||
            parsedUrl.Scheme != Uri.UriSchemeHttps ||
            !parsedUrl.Host.Equals("middleeastdefense.ir", StringComparison.OrdinalIgnoreCase) ||
            !parsedUrl.AbsolutePath.EndsWith(".exe", StringComparison.OrdinalIgnoreCase))
            return false;
        if (string.IsNullOrWhiteSpace(release.launcherSha256) || release.launcherSha256.Length != 64 ||
            !release.launcherSha256.All(Uri.IsHexDigit)) return false;

        var launcherPath = Application.ExecutablePath;
        var updatePath = Path.Combine(Path.GetDirectoryName(launcherPath)!, "Launcher.update.exe");
        var updateUrl = parsedUrl.ToString();
        SetState("در حال به‌روزرسانی لانچر...", $"نسخهٔ {current} ← {offered}");
        try
        {
            using var response = await http.GetAsync(updateUrl, HttpCompletionOption.ResponseHeadersRead);
            response.EnsureSuccessStatusCode();
            await using (var input = await response.Content.ReadAsStreamAsync())
            await using (var output = new FileStream(updatePath, FileMode.Create, FileAccess.Write, FileShare.None))
                await input.CopyToAsync(output);

            var hash = await ComputeSha256Async(updatePath, CancellationToken.None);
            if (!hash.Equals(release.launcherSha256, StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("هش لانچر جدید معتبر نیست.");

            var scriptPath = Path.Combine(Path.GetTempPath(), "MD2_LauncherUpdate_" + Guid.NewGuid().ToString("N") + ".cmd");
            var script = string.Join("\r\n", new[]
            {
                "@echo off",
                "setlocal",
                "set \"target=%~1\"",
                "set \"replacement=%~2\"",
                "set \"pid=%~3\"",
                ":wait",
                "tasklist /FI \"PID eq %pid%\" /NH 2>NUL | findstr /C:\"%pid%\" >NUL",
                "if not errorlevel 1 (timeout /t 1 /nobreak >NUL & goto wait)",
                "set /a tries=0",
                ":replace",
                "move /Y \"%replacement%\" \"%target%\" >NUL",
                "if not errorlevel 1 goto replaced",
                "set /a tries+=1",
                "if %tries% LSS 20 goto retrywait",
                "exit /b 1",
                ":retrywait",
                "timeout /t 1 /nobreak >NUL",
                "goto replace",
                ":replaced",
                "start \"\" \"%target%\"",
                "del \"%~f0\"",
                ""
            });
            await File.WriteAllTextAsync(scriptPath, script, new System.Text.UTF8Encoding(false));
            var start = new ProcessStartInfo("cmd.exe")
            {
                Arguments = $"/d /c \"\"{scriptPath}\" \"{launcherPath}\" \"{updatePath}\" {Environment.ProcessId}\"",
                CreateNoWindow = true,
                UseShellExecute = false,
                WindowStyle = ProcessWindowStyle.Hidden
            };
            if (Process.Start(start) is null)
                throw new InvalidOperationException("فرایند جایگزینی لانچر شروع نشد.");
            return true;
        }
        catch
        {
            TryDelete(updatePath);
            throw;
        }
    }

    private static string ResolveLauncherUrl(string? configuredUrl)
    {
        if (!Uri.TryCreate(configuredUrl, UriKind.Absolute, out var uri) || uri.Scheme != Uri.UriSchemeHttps ||
            !uri.Host.Equals("middleeastdefense.ir", StringComparison.OrdinalIgnoreCase) ||
            !uri.AbsolutePath.EndsWith(".exe", StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("launcherUrl باید فایل EXE معتبر و HTTPS روی middleeastdefense.ir باشد.");
        return uri.ToString();
    }

    private async Task ChangeInstallLocationAsync()
    {
        using var dialog = new FolderBrowserDialog
        {
            Description = "پوشهٔ والد محل نصب بازی را انتخاب کنید؛ پوشهٔ middleeastdefense2 درون آن ساخته می‌شود.",
            UseDescriptionForTitle = true,
            ShowNewFolderButton = true
        };
        if (dialog.ShowDialog(this) != DialogResult.OK) return;
        var newPath = Path.Combine(dialog.SelectedPath, "middleeastdefense2");
        if (string.Equals(newPath, installDirectory, StringComparison.OrdinalIgnoreCase)) return;
        try
        {
            if (Directory.Exists(installDirectory))
                await Task.Run(() => CopyDirectoryContents(installDirectory, newPath));
            installDirectory = newPath;
            await SaveSettingsAsync();
            if (File.Exists(GameExecutable)) await CreateDesktopShortcutAsync();
            UpdateActionState();
            SetState("محل نصب تغییر کرد", installDirectory);
        }
        catch (Exception ex) { SetState("تغییر محل نصب ناموفق بود", ex.Message); }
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
        using var stream = typeof(LauncherWindow).Assembly.GetManifestResourceStream("MiddleEastDefense2.Launcher.logo.png")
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
        if (isBusy || !startupVerified || string.IsNullOrWhiteSpace(authenticatedUsername)) return;
        if (File.Exists(GameExecutable))
        {
            await VerifyAndLaunchAsync();
            return;
        }
        if (Directory.Exists(installDirectory))
        {
            await DownloadAndInstallAsync(autoInstallExisting: true);
            return;
        }
        if (File.Exists(ZipPath) && File.Exists(CachedReleasePath))
            await InstallCachedPackageAsync();
        else
            await DownloadAndInstallAsync();
    }

    private async Task AuthenticatePlayerAsync(string username, string password)
    {
        if (!startupVerified || isBusy || !File.Exists(GameExecutable))
        {
            PostUi(new { message = "ابتدا دانلود و بررسی فایل‌های بازی باید کامل شود." });
            return;
        }
        if (string.IsNullOrWhiteSpace(username) || string.IsNullOrEmpty(password))
        {
            PostUi(new { message = "نام کاربری و کلمه عبور را وارد کنید." });
            return;
        }
        try
        {
            using var requestCts = new CancellationTokenSource(TimeSpan.FromSeconds(15));
            using var response = await http.PostAsJsonAsync(LoginApiUrl, new { username = username.Trim(), password }, requestCts.Token);
            using var json = JsonDocument.Parse(await response.Content.ReadAsStringAsync());
            var root = json.RootElement;
            if (response.IsSuccessStatusCode && root.TryGetProperty("ok", out var ok) && ok.GetBoolean()
                && root.TryGetProperty("account", out var account) && account.TryGetProperty("username", out var accountName)
                && (!account.TryGetProperty("isBanned", out var banned) || !banned.GetBoolean())
                && (!account.TryGetProperty("game", out var game) || game.GetString() == "med2"))
            {
                authenticatedUsername = accountName.GetString() ?? username.Trim();
                authenticatedPassword = password;
                authenticatedNickname = account.TryGetProperty("nickname", out var nicknameNode) && nicknameNode.ValueKind == JsonValueKind.String
                    ? nicknameNode.GetString()?.Trim() ?? ""
                    : "";
                currentStatus = "خوش آمدید";
                currentDetail = "ورود موفق بود؛ فایل‌های نصب‌شده بررسی و بازی اجرا می‌شود.";
                SendUiState();
                if (startupVerified && File.Exists(GameExecutable))
                {
                    await VerifyAndLaunchAsync();
                }
                return;
            }
            var message = root.TryGetProperty("message", out var msg) ? msg.GetString() : null;
            if (response.StatusCode == HttpStatusCode.Forbidden && root.TryGetProperty("account", out var accountError)
                && accountError.TryGetProperty("banReason", out var reason)) message = reason.GetString() ?? message;
            PostUi(new { message = message ?? $"ورود ناموفق بود ({(int)response.StatusCode})." });
        }
        catch (OperationCanceledException) { PostUi(new { message = "درخواست ورود بیش از ۱۵ ثانیه طول کشید؛ اتصال اینترنت را بررسی و دوباره تلاش کنید." }); }
        catch (Exception ex) { PostUi(new { message = ex.Message }); }
    }

    private async Task VerifyAndLaunchAsync()
    {
        if (isBusy) return;
        actionButton.Enabled = false;
        updateButton.Enabled = false;
        try
        {
            SetState("در حال بررسی فایل‌ها...", "نسخه و فایل‌های بازی بررسی می‌شوند.");
            var release = await FetchReleaseInfoAsync(CancellationToken.None);
            currentRelease = release;
            ValidateReleaseInfo(release);
            patchNotesLabel.Text = string.IsNullOrWhiteSpace(release.notes)
                ? patchNotesLabel.Text
                : release.notes.Trim();
            SendUiState();
            if (await TryScheduleLauncherUpdateAsync(release))
            {
                Close();
                return;
            }
            if (!await IsInstalledGameCurrentAsync(release))
            {
                startupVerified = false;
                await DownloadAndInstallAsync(release, autoInstallExisting: true, integrityAlreadyChecked: true);
                return;
            }
            startupVerified = true;
            LaunchGame();
            SetState("آماده اجرا", "فایل اجرایی با نسخهٔ آنلاین مطابقت دارد.");
        }
        catch (Exception ex)
        {
            startupVerified = false;
            SetState("ورود مسدود شد", ex.Message);
        }
        finally
        {
            if (!IsDisposed && !Disposing)
            {
                UpdateActionState(updateStatus: false);
                actionButton.Enabled = startupVerified && !isBusy;
                updateButton.Enabled = startupVerified && !isBusy;
            }
        }
    }

    private async Task DownloadAndInstallAsync(ReleaseInfo? knownRelease = null, bool autoInstallExisting = false, bool forceRepair = false, bool integrityAlreadyChecked = false)
    {
        if (isBusy) return;
        isBusy = true;
        userCancelled = false;
        currentProgress = 0;
        currentSpeed = 0;
        progressIndeterminate = false;
        currentProgressLabel = "0% · 0.0 MB/s";
        downloadCancellation = new CancellationTokenSource();
        SetBusyControls(true);
        try
        {
            Directory.CreateDirectory(tempDirectory);
            SetState("در حال دریافت اطلاعات نسخه...", "پس از دانلود، محل نصب بازی را انتخاب کنید.");
            var token = downloadCancellation.Token;
            var release = knownRelease ?? await FetchReleaseInfoAsync(token);
            currentRelease = release;
            ValidateReleaseInfo(release);
            SendUiState();
            if (Directory.Exists(installDirectory) && !integrityAlreadyChecked && await IsInstalledGameCurrentAsync(release, token))
            {
                startupVerified = true;
                SetState("فایل‌های بازی تأیید شدند", $"نسخهٔ {release.version} آمادهٔ اجراست.");
                return;
            }

            var cachedRelease = await TryReadCachedReleaseAsync();
            if (!forceRepair && File.Exists(ZipPath) && cachedRelease?.version == release.version)
            {
                var cachedHash = await ComputeSha256Async(ZipPath, token);
                if (cachedHash.Equals(release.sha256, StringComparison.OrdinalIgnoreCase))
                {
                    await PromptForInstallLocationAndInstallAsync(release, token, autoInstallExisting);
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

            SetState("در حال دانلود بازی...", "دانلود را می‌توانید متوقف یا لغو کنید.");
            currentProgress = 0;
            currentSpeed = 0;
            progressIndeterminate = false;
            currentProgressLabel = "0% · 0.0 MB/s";
            SetDownloadProgressVisible(true);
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
            SetDownloadProgressVisible(false);
            progressBar.Value = 100;
            progressText.Text = $"۱۰۰٪  •  {FormatBytes(new FileInfo(ZipPath).Length)}  •  آمادهٔ نصب";
            SetState("دانلود کامل شد", "محل نصب بازی را انتخاب کنید.");
            await PromptForInstallLocationAndInstallAsync(release, token, autoInstallExisting);
        }
        catch (OperationCanceledException)
        {
            if (userCancelled)
            {
                CleanupTempFiles();
                currentProgress = 0;
                progressBar.Value = 0;
                progressText.Text = "دانلود لغو شد";
                SetState("دانلود لغو شد", "برای شروع دوباره، بررسی نسخه را انتخاب کنید.");
            }
            else
            {
                currentProgress = 0;
                currentSpeed = 0;
                progressIndeterminate = false;
                currentProgressLabel = "ناموفق";
                SetState("دانلود متوقف شد", "ارتباط با سرور قطع شد؛ اتصال اینترنت را بررسی و دوباره تلاش کنید.");
            }
        }
        catch (Exception ex)
        {
            currentProgress = 0;
            currentSpeed = 0;
            progressIndeterminate = false;
            currentProgressLabel = "ناموفق";
            SetState("خطا در دریافت یا نصب بازی", ex.Message);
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
            SetDownloadProgressVisible(false);
            SetBusyControls(false);
            UpdateActionState(updateStatus: false);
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
            currentRelease = release;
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
            SetDownloadProgressVisible(false);
            SetBusyControls(false);
            UpdateActionState(updateStatus: false);
        }
    }

    private async Task PromptForInstallLocationAndInstallAsync(ReleaseInfo release, CancellationToken token, bool autoInstallExisting = false)
    {
        token.ThrowIfCancellationRequested();
        if (!(autoInstallExisting && Directory.Exists(installDirectory)))
        {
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
        }
        SetState("در حال نصب بازی...", installDirectory);
        detailLabel.Text = "در حال استخراج فایل‌ها؛ پنجره را نبندید.";
        await ExtractAndInstallAsync(ZipPath, token);
        token.ThrowIfCancellationRequested();
        if (string.IsNullOrWhiteSpace(release.gameExeSha256))
            throw new InvalidDataException("version.json فاقد gameExeSha256 است؛ نمی‌توان سلامت فایل اجرایی را تأیید کرد.");
        var installedHash = await ComputeSha256Async(GameExecutable, token);
        if (!installedHash.Equals(release.gameExeSha256, StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("فایل اجرایی نصب‌شده با SHA-256 رسمی مطابقت ندارد.");
        if (!await IsInstalledGameCurrentAsync(release))
            throw new InvalidDataException("تأیید کامل همهٔ فایل‌های نصب‌شده ناموفق بود.");
        await File.WriteAllTextAsync(Path.Combine(installDirectory, "version.txt"), release.version, token);
        await SaveSettingsAsync();
        await CreateDesktopShortcutAsync();
        startupVerified = true;
        currentProgress = 100;
        currentSpeed = 0;
        progressIndeterminate = false;
        currentProgressLabel = "100% · 0.0 MB/s";
        gameVersionLabel.Text = $"نسخهٔ بازی: {release.version}";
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
        using var requestCts = CancellationTokenSource.CreateLinkedTokenSource(token);
        requestCts.CancelAfter(TimeSpan.FromSeconds(15));
        try
        {
            using var response = await http.GetAsync(DownloadsUrl + "version.json", HttpCompletionOption.ResponseHeadersRead, requestCts.Token);
            response.EnsureSuccessStatusCode();
            await using var stream = await response.Content.ReadAsStreamAsync(requestCts.Token);
            return await JsonSerializer.DeserializeAsync<ReleaseInfo>(stream, JsonOptions, requestCts.Token)
                ?? throw new InvalidDataException("فایل version.json خالی یا نامعتبر است.");
        }
        catch (OperationCanceledException) when (!token.IsCancellationRequested)
        {
            throw new TimeoutException("دریافت اطلاعات نسخه بیش از ۱۵ ثانیه طول کشید؛ اتصال شبکه را بررسی کنید.");
        }
    }

    private static void EnsureNoReparseParents(string installRoot, string relative)
    {
        var parts = relative.Split(Path.DirectorySeparatorChar);
        var current = installRoot;
        for (var i = 0; i < parts.Length - 1; i++)
        {
            current = Path.Combine(current, parts[i]);
            if (File.Exists(current)) throw new InvalidDataException("فایل در مسیر پوشهٔ مورد انتظار وجود دارد.");
            if (Directory.Exists(current) && (File.GetAttributes(current) & FileAttributes.ReparsePoint) != 0)
                throw new InvalidDataException("مسیر نصب شامل junction یا symbolic link ناامن است.");
        }
    }

    private static void RemoveUnexpectedInstallFiles(string installRoot, HashSet<string> allowed)
    {
        var stack = new Stack<string>();
        stack.Push(installRoot);
        while (stack.Count > 0)
        {
            var parent = stack.Pop();
            foreach (var entry in Directory.EnumerateFileSystemEntries(parent))
            {
                var attributes = File.GetAttributes(entry);
                var relative = Path.GetRelativePath(installRoot, entry);
                var firstPart = relative.Split(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar)[0];
                var userData = firstPart.Equals("user", StringComparison.OrdinalIgnoreCase) ||
                    firstPart.Equals("logs", StringComparison.OrdinalIgnoreCase) ||
                    firstPart.Equals("cache", StringComparison.OrdinalIgnoreCase);
                if ((attributes & FileAttributes.ReparsePoint) != 0)
                {
                    if ((attributes & FileAttributes.Directory) != 0) Directory.Delete(entry, false);
                    else File.Delete(entry);
                    continue;
                }
                if ((attributes & FileAttributes.Directory) != 0)
                {
                    if (!userData) stack.Push(entry);
                    continue;
                }
                if (!userData && !allowed.Contains(relative)) File.Delete(entry);
            }
        }
        foreach (var directory in Directory.EnumerateDirectories(installRoot, "*", SearchOption.AllDirectories).OrderByDescending(x => x.Length))
            if ((File.GetAttributes(directory) & FileAttributes.ReparsePoint) == 0 && !Directory.EnumerateFileSystemEntries(directory).Any())
                TryDeleteDirectory(directory);
    }

    private static string SafeRelativePath(string value)
    {
        if (string.IsNullOrWhiteSpace(value) || Path.IsPathRooted(value) || value.Contains('\\') || value.Contains(':'))
            throw new InvalidDataException("مسیر فایل در manifest ناامن است.");
        var parts = value.Split('/');
        if (parts.Any(p => p.Length == 0 || p == "." || p == "..")) throw new InvalidDataException("مسیر فایل در manifest نامعتبر است.");
        return Path.Combine(parts);
    }

    private static void ValidateReleaseInfo(ReleaseInfo release)
    {
        if (string.IsNullOrWhiteSpace(release.version)) throw new InvalidDataException("شمارهٔ نسخه در version.json موجود نیست.");
        if (string.IsNullOrWhiteSpace(release.sha256) || release.sha256.Length != 64 || !release.sha256.All(Uri.IsHexDigit))
            throw new InvalidDataException("هش SHA-256 بستهٔ بازی در version.json معتبر نیست.");
        if (string.IsNullOrWhiteSpace(release.gameExeSha256) || release.gameExeSha256.Length != 64 || !release.gameExeSha256.All(Uri.IsHexDigit))
            throw new InvalidDataException("version.json فاقد هش معتبر gameExeSha256 برای کنترل سلامت فایل اجرایی است.");
        if (string.IsNullOrWhiteSpace(release.gameZip) || Path.GetFileName(release.gameZip) != release.gameZip)
            throw new InvalidDataException("نام gameZip باید فقط نام فایل باشد.");
        if (release.files is null || release.files.Count == 0)
            throw new InvalidDataException("فهرست فایل‌های نسخه موجود نیست.");
        var paths = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (var file in release.files)
        {
            var safe = SafeRelativePath(file.path);
            if (!paths.Add(safe)) throw new InvalidDataException("مسیر تکراری در فهرست files وجود دارد.");
            if (string.IsNullOrWhiteSpace(file.sha256) || file.sha256.Length != 64 || !file.sha256.All(Uri.IsHexDigit))
                throw new InvalidDataException("هش یکی از فایل‌های manifest معتبر نیست.");
        }
        var exeFile = release.files.FirstOrDefault(f => f.path.Equals("middleeastdefense2.exe", StringComparison.OrdinalIgnoreCase));
        if (exeFile is null || !exeFile.sha256.Equals(release.gameExeSha256, StringComparison.OrdinalIgnoreCase) ||
            !paths.Contains("default_config.json") || !paths.Any(x => x.StartsWith("content" + Path.DirectorySeparatorChar, StringComparison.OrdinalIgnoreCase)))
            throw new InvalidDataException("فهرست فایل‌ها ناقص است یا هش فایل اجرایی ناهماهنگ است.");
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

    private void SetDownloadProgressVisible(bool visible)
    {
        if (!visible)
        {
            currentProgress = 0;
            currentSpeed = 0;
            progressIndeterminate = false;
            currentProgressLabel = "0% · 0.0 MB/s";
        }
        SendUiState();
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
        progressIndeterminate = total <= 0;
        if (total > 0)
        {
            var percent = Math.Clamp(received * 100d / total, 0, 100);
            currentProgress = percent;
            progressBar.Value = (int)percent;
            currentProgressLabel = $"{percent:0}% · {currentSpeed / 1024d / 1024d:0.0} MB/s";
            progressText.Text = $"{percent:0.0}%   •   {FormatBytes(received)} / {FormatBytes(total)}   •   {FormatBytesPerSecond(currentSpeed)}";
        }
        else
        {
            currentProgress = 0;
            currentProgressLabel = $"{FormatBytes(received)} · {FormatBytesPerSecond(currentSpeed)}";
            progressText.Text = $"{FormatBytes(received)} دریافت‌شده   •   {FormatBytesPerSecond(currentSpeed)}";
        }
        if (tick - lastUiProgressTick >= Stopwatch.Frequency / 5 || (total > 0 && received >= total))
        {
            lastUiProgressTick = tick;
            PostUi(new { progress = currentProgress, speed = currentSpeed / 1024d / 1024d, progressLabel = currentProgressLabel, indeterminate = progressIndeterminate, busy = isBusy, paused = isPaused });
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

    private static void ValidateNoReparseTree(string root)
    {
        if ((File.GetAttributes(root) & FileAttributes.ReparsePoint) != 0)
            throw new InvalidDataException("پوشهٔ نصب شامل junction یا symbolic link ناامن است.");
        var stack = new Stack<string>();
        stack.Push(root);
        while (stack.Count > 0)
        {
            foreach (var entry in Directory.EnumerateFileSystemEntries(stack.Pop()))
            {
                var attributes = File.GetAttributes(entry);
                if ((attributes & FileAttributes.ReparsePoint) != 0)
                    throw new InvalidDataException("پوشهٔ نصب شامل junction یا symbolic link ناامن است.");
                if ((attributes & FileAttributes.Directory) != 0) stack.Push(entry);
            }
        }
    }

    private async Task ExtractAndInstallAsync(string zipPath, CancellationToken token)
    {
        currentProgress = 0;
        progressIndeterminate = true;
        currentProgressLabel = "در حال نصب...";
        SetState("در حال نصب بازی...", "فایل‌ها در پوشهٔ نصب استخراج می‌شوند.");
        if (File.Exists(installDirectory)) throw new InvalidDataException("مسیر نصب با یک فایل موجود تداخل دارد.");
        if (Directory.Exists(installDirectory)) ValidateNoReparseTree(Path.GetFullPath(installDirectory));
        var staging = installDirectory + ".staging-" + Guid.NewGuid().ToString("N");
        Directory.CreateDirectory(staging);
        try
        {
            await Task.Run(() => ZipFile.ExtractToDirectory(zipPath, staging, overwriteFiles: true), token);
            token.ThrowIfCancellationRequested();
            ValidateNoReparseTree(staging);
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
                    shortcut.TargetPath = Application.ExecutablePath;
                    shortcut.WorkingDirectory = installDirectory;
                    shortcut.Description = "Middle East Defense 2 Launcher";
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
        SetState("در حال توقف...", "درخواست در نقطهٔ امن متوقف می‌شود.");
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
        if (!startupVerified || string.IsNullOrWhiteSpace(authenticatedUsername))
        {
            SetState("ورود به حساب", "ابتدا فایل‌های بازی را بررسی و تأیید کنید.");
            return;
        }
        try
        {
            var launchTimestamp = DateTimeOffset.UtcNow.ToUnixTimeSeconds().ToString(CultureInfo.InvariantCulture);
            var launchProof = Convert.ToHexString(SHA256.HashData(System.Text.Encoding.UTF8.GetBytes(authenticatedUsername + launchTimestamp)));
            var startInfo = new ProcessStartInfo(GameExecutable)
            {
                WorkingDirectory = installDirectory,
                UseShellExecute = false
            };
            startInfo.ArgumentList.Add("--md2-launcher");
            startInfo.ArgumentList.Add(authenticatedUsername);
            startInfo.ArgumentList.Add(launchTimestamp);
            startInfo.ArgumentList.Add(launchProof);
            startInfo.Environment["MD2_ACCOUNT_USERNAME"] = authenticatedUsername;
            startInfo.Environment["MD2_ACCOUNT_PASSWORD"] = authenticatedPassword;
            startInfo.Environment["MD2_ACCOUNT_NICKNAME"] = authenticatedNickname;
            Process.Start(startInfo);
        }
        catch (Exception ex) { SetState("اجرای بازی ناموفق بود", ex.Message); }
    }

    private void SetBusyControls(bool busy)
    {
        if (IsDisposed || Disposing) return;
        actionButton.Enabled = !busy && startupVerified;
        updateButton.Enabled = !busy && startupVerified;
        settingsButton.Visible = !busy;
        updateButton.Visible = !busy && File.Exists(GameExecutable);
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
        PostUi(new { busy = isBusy, ready = startupVerified, loggedIn = !string.IsNullOrWhiteSpace(authenticatedUsername), username = authenticatedUsername, installed = File.Exists(GameExecutable), paused = isPaused });
    }

    private void UpdateActionState(bool updateStatus = true)
    {
        if (IsDisposed || Disposing) return;
        var installed = File.Exists(GameExecutable);
        var cached = File.Exists(ZipPath) && File.Exists(CachedReleasePath);
        actionButton.Text = installed ? "شروع بازی" : cached ? "انتخاب محل نصب" : "در حال آماده‌سازی";
        actionButton.Enabled = !isBusy && startupVerified;
        updateButton.Visible = installed && !isBusy;
        updateButton.Enabled = !isBusy && startupVerified;
        settingsButton.Visible = !isBusy;
        updateButton.Margin = new Padding(installed ? 5 : 0, 0, 5, 0);
        PostUi(new { ready = startupVerified, installed, busy = isBusy, loggedIn = !string.IsNullOrWhiteSpace(authenticatedUsername), username = authenticatedUsername, progress = currentProgress, speed = currentSpeed / 1024d / 1024d, paused = isPaused });
        if (!updateStatus) return;
        if (installed)
        {
            var versionPath = Path.Combine(installDirectory, "version.txt");
            var version = File.Exists(versionPath) ? File.ReadAllText(versionPath).Trim() : "نصب‌شده";
            SetState($"آماده اجرا · {version}", $"محل نصب: {installDirectory}");
        }
        else if (cached)
        {
            SetState("دانلود کامل و آمادهٔ نصب است", "برای انتخاب درایو و نصب بازی، دکمهٔ «انتخاب محل نصب» را بزنید.");
        }
        else
        {
            SetState("در حال آماده‌سازی بازی...", "نسخهٔ بازی دریافت و بررسی می‌شود.");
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
        currentStatus = title;
        currentDetail = detail;
        SendUiState();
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
        serverStatusTimer.Stop();
        serverStatusTimer.Dispose();
        http.Dispose();
        browser.Dispose();
        base.OnFormClosed(e);
    }
}

internal sealed class HeroPanel : Panel
{
    private readonly Image heroImage;

    public HeroPanel(Image image)
    {
        heroImage = image;
        DoubleBuffered = true;
        BackColor = ColorTranslator.FromHtml("#0B0E14");
        SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint, true);
    }

    protected override void OnPaintBackground(PaintEventArgs e)
    {
        using var background = new LinearGradientBrush(ClientRectangle,
            ColorTranslator.FromHtml("#0B0E14"), ColorTranslator.FromHtml("#131924"), LinearGradientMode.Horizontal);
        e.Graphics.FillRectangle(background, ClientRectangle);
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
        var side = Math.Min(Width + 10, Height - 20);
        var imageRect = new Rectangle(-20, Math.Max(30, (Height - side) / 2), side, side);
        using (var attributes = new ImageAttributes())
        {
            var matrix = new ColorMatrix { Matrix33 = 0.46f };
            attributes.SetColorMatrix(matrix, ColorMatrixFlag.Default, ColorAdjustType.Bitmap);
            e.Graphics.DrawImage(heroImage, imageRect, 0, 0, heroImage.Width, heroImage.Height, GraphicsUnit.Pixel, attributes);
        }
        using var fade = new LinearGradientBrush(new Rectangle(Math.Max(0, Width / 3), 0, Math.Max(1, Width * 2 / 3), Height),
            Color.FromArgb(0, 11, 14, 20), Color.FromArgb(250, 19, 25, 36), LinearGradientMode.Horizontal);
        e.Graphics.FillRectangle(fade, new Rectangle(Width / 3, 0, Width * 2 / 3, Height));
        using var border = new Pen(Color.FromArgb(75, 0, 180, 216), 1.0f);
        e.Graphics.DrawRectangle(border, 0, 0, Width - 1, Height - 1);
    }

    protected override void OnSizeChanged(EventArgs e)
    {
        base.OnSizeChanged(e);
        if (Width <= 0 || Height <= 0) return;
        using var path = new GraphicsPath();
        const int radius = 18;
        path.AddArc(0, 0, radius * 2, radius * 2, 180, 90);
        path.AddArc(Width - radius * 2, 0, radius * 2, radius * 2, 270, 90);
        path.AddArc(Width - radius * 2, Height - radius * 2, radius * 2, radius * 2, 0, 90);
        path.AddArc(0, Height - radius * 2, radius * 2, radius * 2, 90, 90);
        path.CloseFigure();
        Region?.Dispose();
        Region = new Region(path);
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
