# Compares the self-tests' pictures in obj\ with the ones kept in obj\before\ (build.bat runs this when that folder exists). For changes that must not change the look
Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System; using System.Drawing; using System.Drawing.Imaging; using System.Runtime.InteropServices;
public static class Cmp {
    static byte[] Px(string f, out int w, out int h) { using (var b = new Bitmap(f)) { w = b.Width; h = b.Height; var d = b.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.ReadOnly, PixelFormat.Format32bppRgb); var p = new byte[w * h * 4]; Marshal.Copy(d.Scan0, p, 0, p.Length); b.UnlockBits(d); return p; } }
    public static string Run(string a, string b) {
        int w, h, w2, h2; var p = Px(a, out w, out h); var q = Px(b, out w2, out h2); if (w != w2 || h != h2) return "another size"; string s = "";
        for (int y = 0; y < 2; y++) for (int x = 0; x < 2; x++) { long sum = 0; int worst = 0, far = 0, n = 0; for (int j = y * h / 2; j < (y + 1) * h / 2; j++) for (int i = x * w / 2; i < (x + 1) * w / 2; i++) { int o = (j * w + i) * 4, m = 0; for (int c = 0; c < 3; c++) { int e = Math.Abs(p[o + c] - q[o + c]); sum += e; if (e > m) m = e; } if (m > worst) worst = m; if (m > 8) far++; n++; }
            s += string.Format("  {0:0.000}/{1}/{2:0.00}%", sum / (3.0 * n), worst, far * 100.0 / n); }
        return s; } }
'@
Write-Output 'COMPARE for each of the four pictures on a sheet: mean difference (of 255) / worst / pixels more than 8 off'
Get-ChildItem 'obj\before\sheet_*.png' | ForEach-Object { $n = Join-Path 'obj' $_.Name; if (Test-Path $n) { Write-Output ('COMPARE ' + $_.Name + [Cmp]::Run($_.FullName, (Resolve-Path $n).Path)) } }
