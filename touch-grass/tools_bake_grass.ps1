# Bakes the grass blade textures from goochie's scan (uploads\blendertc-grass-texture-7744695.png).
# Takes the three lighter, non-burnt blades (4th, 5th and 6th from the left), straightens each one along its own
# centre line, and from the colour works out a height field (rounded cross-section, a midrib groove, and the fine
# veins from the scan's luminance). From that it writes:
#   assets\grass_albedo.png     colour + alpha, the 3 blades side by side
#   assets\grass_normal.png     tangent-space normal map (the blade's twist; RGB = normal xyz scaled to max 1)
#   assets\grass_roughness.png  roughness
#   assets\grass_maps_preview.png  all three maps next to each other on a dark background
#   src\grass_tex.inc           the same maps at game size (32x256 per blade), baked into the exe
# Runs only when the scan or this script is newer than src\grass_tex.inc.
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$src = 'uploads\blendertc-grass-texture-7744695.png'
$inc = 'src\grass_tex.inc'
if (-not (Test-Path $src)) {
  if (Test-Path $inc) { exit 0 }
  Write-Host "grass scan $src missing and no baked $inc"; exit 1
}
if (Test-Path $inc) {
  $t = (Get-Item $inc).LastWriteTime
  if ((Get-Item $src).LastWriteTime -le $t -and (Get-Item $PSCommandPath).LastWriteTime -le $t) { exit 0 }
}
Write-Host 'Baking grass blade maps'
if (-not (Test-Path assets)) { New-Item -ItemType Directory assets | Out-Null }

$code = @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Text;
using System.Runtime.InteropServices;

public static class GrassBake {
  const int HW = 64, HH = 512;   // working size per blade
  const int OW = 32, OH = 256;   // shipped size per blade
  static int W, H; static byte[] px;

  static float Ch(int x, int y, int c) {
    if (x < 0) x = 0; if (y < 0) y = 0; if (x >= W) x = W - 1; if (y >= H) y = H - 1;
    return px[(y * W + x) * 4 + c] / 255f;
  }
  // bilinear, premultiplied: returns r*a, g*a, b*a, a
  static void Sample(float x, float y, float[] o) {
    int x0 = (int)Math.Floor(x - 0.5f), y0 = (int)Math.Floor(y - 0.5f);
    float fx = x - 0.5f - x0, fy = y - 0.5f - y0;
    for (int i = 0; i < 4; i++) o[i] = 0;
    for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) {
      float w = (i == 1 ? fx : 1 - fx) * (j == 1 ? fy : 1 - fy);
      float a = Ch(x0 + i, y0 + j, 3);
      o[0] += Ch(x0 + i, y0 + j, 2) * a * w; o[1] += Ch(x0 + i, y0 + j, 1) * a * w; o[2] += Ch(x0 + i, y0 + j, 0) * a * w; o[3] += a * w;
    }
  }

  // Outputs per blade, working size: albedo rgba, normal xyz, roughness, thickness
  static void Blade(int x0, int x1, float[] alb, float[] nrm, float[] rgh, float[] thk) {
    int yTop = -1, yBot = -1;
    for (int y = 0; y < H; y++) {
      int cnt = 0;
      for (int x = x0; x < x1; x++) if (px[(y * W + x) * 4 + 3] > 128) cnt++;
      if (cnt >= 2) { if (yTop < 0) yTop = y; yBot = y; }
    }
    int n = yBot - yTop + 1;
    float[] L = new float[n], R = new float[n], C = new float[n], CS = new float[n];
    float pl = (x0 + x1) * 0.5f, pr = pl;
    for (int i = 0; i < n; i++) {
      int y = yTop + i, l = -1, r = -1;
      for (int x = x0; x < x1; x++) if (px[(y * W + x) * 4 + 3] > 128) { if (l < 0) l = x; r = x; }
      if (l < 0) { L[i] = pl; R[i] = pr; } else { L[i] = l; R[i] = r + 1; pl = L[i]; pr = R[i]; }
      C[i] = (L[i] + R[i]) * 0.5f;
    }
    int win = 80;   // straighten: follow a smoothed centre line
    for (int i = 0; i < n; i++) {
      float s = 0; int c = 0;
      for (int k = Math.Max(0, i - win); k <= Math.Min(n - 1, i + win); k++) { s += C[k]; c++; }
      CS[i] = s / c;
    }
    float half = 0;
    for (int i = 0; i < n; i++) half = Math.Max(half, Math.Max(CS[i] - L[i], R[i] - CS[i]));
    half += 3;
    float[] s4 = new float[4];
    float[] lum = new float[HW * HH];
    float[] up = new float[HW * HH];   // signed position across the blade's own width, -1..1
    for (int j = 0; j < HH; j++) {
      for (int i = 0; i < HW; i++) {
        float ar = 0, ag = 0, ab = 0, aa = 0;
        for (int sy = 0; sy < 4; sy++) for (int sx = 0; sx < 4; sx++) {
          float v = (j + (sy + 0.5f) / 4f) / HH, u = (i + (sx + 0.5f) / 4f) / HW;
          float y = yTop + v * n;
          int row = Math.Min(n - 1, Math.Max(0, (int)(v * n)));
          float x = CS[row] + (u * 2 - 1) * half;
          Sample(x, y, s4);
          ar += s4[0]; ag += s4[1]; ab += s4[2]; aa += s4[3];
        }
        int o = j * HW + i;
        aa /= 16f;
        alb[o * 4 + 3] = aa;
        if (aa > 0.001f) { alb[o * 4] = ar / 16f / aa; alb[o * 4 + 1] = ag / 16f / aa; alb[o * 4 + 2] = ab / 16f / aa; }
        int rr = Math.Min(n - 1, Math.Max(0, (int)((j + 0.5f) / HH * n)));
        float bh = Math.Max(1f, (R[rr] - L[rr]) * 0.5f) / half, bc = (C[rr] - CS[rr]) / half;
        up[o] = ((((i + 0.5f) / HW) * 2 - 1) - bc) / bh;
      }
    }
    // colour bleed into the transparent texels (keeps filtering and mipmaps from going dark at the edges)
    float[] prev = new float[] { 0.3f, 0.5f, 0.15f };
    for (int j = 0; j < HH; j++) {
      float sr = 0, sg = 0, sb = 0, c = 0;
      for (int i = 0; i < HW; i++) { int o = j * HW + i; if (alb[o * 4 + 3] > 0.5f) { sr += alb[o * 4]; sg += alb[o * 4 + 1]; sb += alb[o * 4 + 2]; c++; } }
      if (c > 0) { prev = new float[] { sr / c, sg / c, sb / c }; }
      for (int i = 0; i < HW; i++) {
        int o = j * HW + i; float a = alb[o * 4 + 3];
        float k = Math.Min(1f, a * 2f);
        for (int ch = 0; ch < 3; ch++) alb[o * 4 + ch] = alb[o * 4 + ch] * k + prev[ch] * (1 - k);
      }
    }
    for (int o = 0; o < HW * HH; o++) lum[o] = alb[o * 4] * 0.3f + alb[o * 4 + 1] * 0.59f + alb[o * 4 + 2] * 0.11f;
    // vein detail: luminance minus its horizontal blur (veins run along the blade)
    float[] det = new float[HW * HH];
    float lsum = 0, lc = 0;
    for (int j = 0; j < HH; j++) for (int i = 0; i < HW; i++) {
      int o = j * HW + i;
      if (alb[o * 4 + 3] < 0.5f) continue;
      float s = 0, c = 0;
      for (int k = -4; k <= 4; k++) { int ii = i + k; if (ii < 0 || ii >= HW) continue; int q = j * HW + ii; if (alb[q * 4 + 3] < 0.5f) continue; s += lum[q]; c++; }
      float v = 0, vc = 0;
      for (int k = -2; k <= 2; k++) { int jj = j + k; if (jj < 0 || jj >= HH) continue; v += lum[jj * HW + i]; vc++; }
      det[o] = v / vc - s / c;
      lsum += lum[o]; lc++;
    }
    float lmean = lc > 0 ? lsum / lc : 0.4f;
    // Normal + roughness follow goochie's reference maps (uploads\image.png): smooth, no vein detail.
    //   normal: the blade twists along its length. Facing straight out at the tip (blue), 45 degrees about the
    //           blade's axis halfway down (magenta), ~63 degrees at the root (pink-red), a little more on the
    //           right-hand side of the blade than the left.
    //   roughness: nearly matte (white), a touch glossier toward the edges and the tip.
    for (int j = 0; j < HH; j++) for (int i = 0; i < HW; i++) {
      int o = j * HW + i;
      float v = (j + 0.5f) / HH;                                   // 0 = tip, 1 = root
      float us = Math.Max(-1f, Math.Min(1f, up[o]));
      float th = 1.1071f * (float)Math.Pow(v, 0.8) * (1f + 0.12f * us);   // atan(2) = 63.4 degrees at the root
      th = Math.Max(0f, Math.Min(1.25f, th));
      nrm[o * 3] = (float)Math.Sin(th); nrm[o * 3 + 1] = 0f; nrm[o * 3 + 2] = (float)Math.Cos(th);
      float u = Math.Min(1f, Math.Abs(up[o])), tip = 1f - v;
      float r = 0.96f - 0.2f * u * u - 0.16f * tip * tip * tip;
      rgh[o] = Math.Max(0.6f, Math.Min(1f, r));
      thk[o] = 0.35f + 0.65f * (float)Math.Exp(-(u / 0.22f) * (u / 0.22f));
    }
  }

  static byte B(float v) { int i = (int)Math.Round(v * 255f); return (byte)(i < 0 ? 0 : i > 255 ? 255 : i); }

  static void Save(string path, int w, int h, byte[] rgba) {
    using (Bitmap bm = new Bitmap(w, h, PixelFormat.Format32bppArgb)) {
      BitmapData bd = bm.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
      byte[] bgra = new byte[w * 4];
      for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) { int s = (y * w + x) * 4; bgra[x * 4] = rgba[s + 2]; bgra[x * 4 + 1] = rgba[s + 1]; bgra[x * 4 + 2] = rgba[s]; bgra[x * 4 + 3] = rgba[s + 3]; }
        Marshal.Copy(bgra, 0, IntPtr.Add(bd.Scan0, y * bd.Stride), w * 4);
      }
      bm.UnlockBits(bd);
      bm.Save(path, ImageFormat.Png);
    }
  }

  static void Arr(StringBuilder sb, string name, byte[] d) {
    sb.Append("static const unsigned char ").Append(name).Append("[] = {\n");
    for (int i = 0; i < d.Length; i++) { sb.Append(d[i]).Append(','); if (i % 48 == 47) sb.Append('\n'); }
    sb.Append("};\n");
  }

  public static string Run(string srcPath, string incPath, string assetDir, int[] ranges) {
    using (Bitmap bm = new Bitmap(srcPath)) {
      W = bm.Width; H = bm.Height;
      BitmapData bd = bm.LockBits(new Rectangle(0, 0, W, H), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
      px = new byte[W * H * 4];
      for (int y = 0; y < H; y++) Marshal.Copy(IntPtr.Add(bd.Scan0, y * bd.Stride), px, y * W * 4, W * 4);
      bm.UnlockBits(bd);
    }
    int nb = ranges.Length / 2;
    float sx = W / 4032f;
    float[][] alb = new float[nb][], nrm = new float[nb][], rgh = new float[nb][], thk = new float[nb][];
    for (int b = 0; b < nb; b++) {
      alb[b] = new float[HW * HH * 4]; nrm[b] = new float[HW * HH * 3]; rgh[b] = new float[HW * HH]; thk[b] = new float[HW * HH];
      Blade((int)(ranges[b * 2] * sx), (int)(ranges[b * 2 + 1] * sx), alb[b], nrm[b], rgh[b], thk[b]);
    }
    // full-size PNGs
    int AW = HW * nb;
    byte[] pa = new byte[AW * HH * 4], pn = new byte[AW * HH * 4], pr = new byte[AW * HH * 4];
    for (int b = 0; b < nb; b++) for (int j = 0; j < HH; j++) for (int i = 0; i < HW; i++) {
      int o = j * HW + i, d = (j * AW + b * HW + i) * 4;
      for (int c = 0; c < 4; c++) pa[d + c] = B(alb[b][o * 4 + c]);
      // the PNG uses the reference's look: the unit normal's components, scaled so the largest is 1
      // (the game itself stores the usual x,y * 0.5 + 0.5)
      float nmx = Math.Max(1e-4f, Math.Max(nrm[b][o * 3], Math.Max(nrm[b][o * 3 + 1], nrm[b][o * 3 + 2])));
      for (int c = 0; c < 3; c++) pn[d + c] = B(Math.Max(0f, nrm[b][o * 3 + c]) / nmx);
      pn[d + 3] = 255;
      pr[d] = pr[d + 1] = pr[d + 2] = B(rgh[b][o]); pr[d + 3] = 255;
    }
    Save(Path.Combine(assetDir, "grass_albedo.png"), AW, HH, pa);
    Save(Path.Combine(assetDir, "grass_normal.png"), AW, HH, pn);
    Save(Path.Combine(assetDir, "grass_roughness.png"), AW, HH, pr);
    // preview sheet: albedo | normal | roughness, each blade masked by its alpha, on dark grey, 2x
    int gap = 24, PW = (AW * 3 + gap * 4) , PH = HH + gap * 2;
    byte[] pv = new byte[PW * PH * 4];
    for (int i = 0; i < PW * PH; i++) { pv[i * 4] = 28; pv[i * 4 + 1] = 30; pv[i * 4 + 2] = 32; pv[i * 4 + 3] = 255; }
    for (int m = 0; m < 3; m++) for (int j = 0; j < HH; j++) for (int i = 0; i < AW; i++) {
      int s = (j * AW + i) * 4, d = ((j + gap) * PW + gap + m * (AW + gap) + i) * 4;
      float a = pa[s + 3] / 255f;
      byte[] src = m == 0 ? pa : m == 1 ? pn : pr;
      for (int c = 0; c < 3; c++) pv[d + c] = (byte)(src[s + c] * a + pv[d + c] * (1 - a));
    }
    Save(Path.Combine(assetDir, "grass_maps_preview.png"), PW, PH, pv);
    // game size: 2x2 box down
    byte[] ga = new byte[nb * OW * OH * 4], gn = new byte[nb * OW * OH * 4];
    for (int b = 0; b < nb; b++) for (int j = 0; j < OH; j++) for (int i = 0; i < OW; i++) {
      float r = 0, g = 0, bl = 0, a = 0, nx = 0, ny = 0, nz = 0, ro = 0, th = 0;
      for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) {
        int o = (j * 2 + dy) * HW + i * 2 + dx;
        r += alb[b][o * 4]; g += alb[b][o * 4 + 1]; bl += alb[b][o * 4 + 2]; a += alb[b][o * 4 + 3];
        nx += nrm[b][o * 3]; ny += nrm[b][o * 3 + 1]; nz += nrm[b][o * 3 + 2]; ro += rgh[b][o]; th += thk[b][o];
      }
      float l = (float)Math.Sqrt(nx * nx + ny * ny + nz * nz);
      int d = ((b * OH + j) * OW + i) * 4;
      ga[d] = B(r / 4); ga[d + 1] = B(g / 4); ga[d + 2] = B(bl / 4); ga[d + 3] = B(a / 4);
      gn[d] = B(nx / l * 0.5f + 0.5f); gn[d + 1] = B(ny / l * 0.5f + 0.5f); gn[d + 2] = B(ro / 4); gn[d + 3] = B(th / 4);
    }
    StringBuilder sb = new StringBuilder();
    sb.Append("// Generated by tools_bake_grass.ps1 from uploads/blendertc-grass-texture-7744695.png. Do not edit.\n");
    sb.Append("// 3 blades, each ").Append(OW).Append("x").Append(OH).Append(", row 0 = tip.\n");
    sb.Append("static const int GRASS_W = ").Append(OW).Append(", GRASS_H = ").Append(OH).Append(", GRASS_LAYERS = ").Append(nb).Append(";\n");
    sb.Append("// RGBA8 sRGB colour + alpha\n");
    Arr(sb, "GRASS_ALBEDO", ga);
    sb.Append("// R,G = tangent-space normal x,y (+y toward the tip), B = roughness, A = thickness (less light gets through)\n");
    Arr(sb, "GRASS_NRM", gn);
    File.WriteAllText(incPath, sb.ToString());
    return "baked " + nb + " blades from " + W + "x" + H;
  }
}
'@
Add-Type -TypeDefinition $code -ReferencedAssemblies System.Drawing
# x ranges of the three light blades in the 4032-wide scan
$r = [GrassBake]::Run((Resolve-Path $src).Path, (Join-Path $PSScriptRoot $inc), (Join-Path $PSScriptRoot 'assets'), [int[]]@(990, 1200, 1255, 1460, 1570, 1810))
Write-Host $r
