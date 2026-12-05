using System.Drawing.Drawing2D;
using System.Globalization;
using System.Runtime.InteropServices;

namespace CursorLanguageIndicator;

internal static class Program
{
    [STAThread]
    private static void Main()
    {
        ApplicationConfiguration.Initialize();
        Application.Run(new IndicatorForm());
    }
}

internal sealed class IndicatorForm : Form
{
    // Tweak these values to change the badge's position relative to the cursor.
    // X is the horizontal offset from the cursor tip.
    // Y aligns the badge's vertical center near the lower edge of a typical cursor.
    private const int CursorOffsetX = 42;
    private const int CursorOffsetY = 30;

    private const int BadgeWidth = 76;
    private const int BadgeHeight = 48;

    private readonly System.Windows.Forms.Timer _timer;
    private string _language = "EN";

    public IndicatorForm()
    {
        FormBorderStyle = FormBorderStyle.None;
        ShowInTaskbar = false;
        StartPosition = FormStartPosition.Manual;
        TopMost = true;
        Size = new Size(BadgeWidth, BadgeHeight);
        BackColor = Color.Magenta;
        TransparencyKey = Color.Magenta;
        DoubleBuffered = true;

        // Do not activate the overlay or intercept mouse clicks.
        _timer = new System.Windows.Forms.Timer { Interval = 40 };
        _timer.Tick += (_, _) => UpdateIndicator();
        Shown += (_, _) => _timer.Start();
        FormClosing += (_, _) => _timer.Stop();
    }

    protected override CreateParams CreateParams
    {
        get
        {
            const int WS_EX_TRANSPARENT = 0x00000020;
            const int WS_EX_TOOLWINDOW = 0x00000080;
            const int WS_EX_NOACTIVATE = 0x08000000;
            var cp = base.CreateParams;
            cp.ExStyle |= WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
            return cp;
        }
    }

    protected override bool ShowWithoutActivation => true;

    private void UpdateIndicator()
    {
        var nextLanguage = GetForegroundKeyboardLanguage();
        if (!string.Equals(nextLanguage, _language, StringComparison.Ordinal))
        {
            _language = nextLanguage;
            Invalidate();
        }

        if (!NativeMethods.GetCursorPos(out var cursor))
            return;

        var screen = Screen.FromPoint(new Point(cursor.X, cursor.Y)).WorkingArea;
        int x = cursor.X + CursorOffsetX;
        int y = cursor.Y + CursorOffsetY - (Height / 2);

        // Keep the badge fully visible near screen edges.
        x = Math.Clamp(x, screen.Left, screen.Right - Width);
        y = Math.Clamp(y, screen.Top, screen.Bottom - Height);

        if (Location != new Point(x, y))
            Location = new Point(x, y);
    }

    private static string GetForegroundKeyboardLanguage()
    {
        IntPtr foreground = NativeMethods.GetForegroundWindow();
        if (foreground == IntPtr.Zero)
            return "EN";

        uint threadId = NativeMethods.GetWindowThreadProcessId(foreground, out _);
        IntPtr layout = NativeMethods.GetKeyboardLayout(threadId);
        ushort languageId = unchecked((ushort)(layout.ToInt64() & 0xFFFF));

        try
        {
            var culture = CultureInfo.GetCultureInfo(languageId);
            return culture.TwoLetterISOLanguageName.ToUpperInvariant();
        }
        catch (CultureNotFoundException)
        {
            return languageId.ToString("X4");
        }
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
        e.Graphics.TextRenderingHint = System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;

        var bounds = new Rectangle(2, 2, Width - 5, Height - 5);
        using var path = RoundedRectangle(bounds, 23);
        using var fill = new SolidBrush(Color.FromArgb(225, 15, 35, 105));
        using var border = new Pen(Color.FromArgb(190, 130, 170, 255), 2.2f);

        e.Graphics.FillPath(fill, path);
        e.Graphics.DrawPath(border, path);

        using var font = new Font("Segoe UI", 21, FontStyle.Regular, GraphicsUnit.Pixel);
        using var textBrush = new SolidBrush(Color.White);
        var textSize = e.Graphics.MeasureString(_language, font);
        float textX = (Width - textSize.Width) / 2f;
        float textY = (Height - textSize.Height) / 2f - 1;
        e.Graphics.DrawString(_language, font, textBrush, textX, textY);
    }

    private static GraphicsPath RoundedRectangle(Rectangle bounds, int radius)
    {
        int diameter = radius * 2;
        var path = new GraphicsPath();
        path.AddArc(bounds.X, bounds.Y, diameter, diameter, 180, 90);
        path.AddArc(bounds.Right - diameter, bounds.Y, diameter, diameter, 270, 90);
        path.AddArc(bounds.Right - diameter, bounds.Bottom - diameter, diameter, diameter, 0, 90);
        path.AddArc(bounds.X, bounds.Bottom - diameter, diameter, diameter, 90, 90);
        path.CloseFigure();
        return path;
    }
}

internal static class NativeMethods
{
    [StructLayout(LayoutKind.Sequential)]
    internal struct POINT
    {
        public int X;
        public int Y;
    }

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    internal static extern bool GetCursorPos(out POINT lpPoint);

    [DllImport("user32.dll")]
    internal static extern IntPtr GetForegroundWindow();

    [DllImport("user32.dll")]
    internal static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint processId);

    [DllImport("user32.dll")]
    internal static extern IntPtr GetKeyboardLayout(uint idThread);
}
