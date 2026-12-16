# bake_music.ps1 - turns a REAPER render (16/24-bit PCM WAV, stereo) into the game's music format.
# The render holds the piece twice plus a tail; the loop is cut from the second time through (from -Start for -Len
# seconds), so the reverb and held notes from the first pass are already ringing at its start: the loop is seamless.
# Writes the compact file (-Out, 4-bit IMA ADPCM, "CFM1") and the byte list the exe includes (-Inc).
# (Same format and tool as crabfox's.)
param([string]$In, [string]$Out, [string]$Inc, [double]$Start, [double]$Len)
$ErrorActionPreference = 'Stop'
Add-Type -TypeDefinition @'
using System; using System.IO; using System.Text;
public static class CfMusic {
  static readonly int[] STEP = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
  static readonly int[] IDX = { -1, -1, -1, -1, 2, 4, 6, 8 };
  static int Enc(int s, ref int pred, ref int ix) {
    int st = STEP[ix], diff = s - pred, code = 0;
    if (diff < 0) { code = 8; diff = -diff; }
    int d = st >> 3;
    if (diff >= st) { code |= 4; diff -= st; d += st; } st >>= 1;
    if (diff >= st) { code |= 2; diff -= st; d += st; } st >>= 1;
    if (diff >= st) { code |= 1; d += st; }
    pred += (code & 8) != 0 ? -d : d; if (pred > 32767) pred = 32767; if (pred < -32768) pred = -32768;
    ix += IDX[code & 7]; if (ix < 0) ix = 0; if (ix > 88) ix = 88;
    return code;
  }
  public static string Bake(string inWav, string outBin, string outInc, double start, double len) {
    byte[] w = File.ReadAllBytes(inWav);
    if (Encoding.ASCII.GetString(w, 0, 4) != "RIFF" || Encoding.ASCII.GetString(w, 8, 4) != "WAVE") throw new Exception("not a wav");
    int p = 12, ch = 0, rate = 0, bits = 0, dataOff = -1, dataLen = 0;
    while (p + 8 <= w.Length) {
      string id = Encoding.ASCII.GetString(w, p, 4); int sz = BitConverter.ToInt32(w, p + 4);
      if (id == "fmt ") { ch = BitConverter.ToInt16(w, p + 10); rate = BitConverter.ToInt32(w, p + 12); bits = BitConverter.ToInt16(w, p + 22); }
      if (id == "data") { dataOff = p + 8; dataLen = Math.Min(sz, w.Length - dataOff); break; }
      p += 8 + sz + (sz & 1);
    }
    if (ch != 2 || (bits != 16 && bits != 24) || dataOff < 0) throw new Exception("need 16/24-bit stereo, got " + ch + "ch " + bits + " bit");
    int bps = bits / 8, total = dataLen / (bps * 2);
    int f0 = (int)Math.Round(start * rate), n = (int)Math.Round(len * rate);
    if (f0 + n > total) throw new Exception("render too short: " + total + " frames, need " + (f0 + n));
    Func<int, int, int> smp = (f, c) => { int o = dataOff + (f * 2 + c) * bps; return bps == 2 ? BitConverter.ToInt16(w, o) : (int)((w[o] | (w[o + 1] << 8) | ((sbyte)w[o + 2] << 16)) >> 8); };
    const int BF = 4096;
    var ms = new MemoryStream(); var bw = new BinaryWriter(ms);
    bw.Write(Encoding.ASCII.GetBytes("CFM1")); bw.Write(rate); bw.Write(2); bw.Write(n); bw.Write(BF);
    int[] pred = new int[2], ix = new int[2];
    for (int b0 = 0; b0 < n; b0 += BF) {
      for (int c = 0; c < 2; c++) { pred[c] = smp(f0 + b0, c); bw.Write((short)pred[c]); bw.Write((byte)ix[c]); bw.Write((byte)0); }
      int cnt = Math.Min(BF, n - b0);
      for (int i = 0; i < cnt; i++) {
        int l = Enc(smp(f0 + b0 + i, 0), ref pred[0], ref ix[0]), r = Enc(smp(f0 + b0 + i, 1), ref pred[1], ref ix[1]);
        bw.Write((byte)(l | (r << 4)));
      }
    }
    bw.Flush(); byte[] o2 = ms.ToArray(); File.WriteAllBytes(outBin, o2);
    var sb = new StringBuilder(o2.Length * 4);
    for (int i = 0; i < o2.Length; i++) { sb.Append(o2[i]).Append(','); if ((i & 63) == 63) sb.Append('\n'); }
    File.WriteAllText(outInc, sb.ToString());
    return string.Format("{0}: {1} Hz, {2:F2} s loop from {3:F2} s, {4} bytes", Path.GetFileName(outBin), rate, n / (double)rate, start, o2.Length);
  }
}
'@
Write-Output ([CfMusic]::Bake((Resolve-Path $In).Path, [IO.Path]::GetFullPath($Out), [IO.Path]::GetFullPath($Inc), $Start, $Len))
