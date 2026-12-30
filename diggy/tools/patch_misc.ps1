# one-time: shader list, sounds and lettering for the second version. Run by build.bat while src\ui.h has no "spoil"
$f = 'src\shaders_spv.h'; $t = [IO.File]::ReadAllText($f)
if (-not $t.Contains('spv_inst_vert')) { $t += "static const uint32_t spv_inst_vert[] =`r`n#include `"spv/inst.vert.inc`"`r`n;`r`nstatic const uint32_t spv_smoke_frag[] =`r`n#include `"spv/smoke.frag.inc`"`r`n;`r`n"; [IO.File]::WriteAllText($f, $t) }
$f = 'src\ui.h'; $t = [IO.File]::ReadAllText($f)
$t = $t.Replace('// ui.h - HUD drawing. The font is "Bib", drawn for this game: race numbers cut from tape with a broad nib, thick down, thin across.', '// ui.h - HUD drawing. The font is "Spoil": fat round strokes, as if pressed into clay with a thumb, never quite the same width twice.')
$t = $t.Replace('bib(', 'spoil(').Replace('SLANT = 0.14f', 'SLANT = 0').Replace("case '!':", "case '`$': return `"41301001021343444536160500 202026`"; case '%': return `"4006 0101 4545`"; case '!':")
$t = $t.Replace('"41301001021343444536160500 202026"', '"413010010213334445361605 2027"')
$i = $t.IndexOf('    void stroke('); $j = $t.IndexOf('    void text('); $t = $t.Remove($i, $j - $i).Insert($i, @'
    void stroke(float ax, float ay, float bx, float by, float hw, float, float, Col c) {      // a thumb pulled from a to b
        float r0 = hw * (1.02f + .12f * sinf(ax * 1.7f + ay)), r1 = hw * (.98f + .12f * sinf(bx * 2.3f + by)), dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy), a0 = l > 1e-3f ? atan2f(dy, dx) + PI / 2 : 0;
        const int M = 7; float px[M * 2 + 2], py[M * 2 + 2]; int n = 0; for (int i = 0; i <= M; i++, n++) { float a = a0 + PI * i / M; px[n] = ax + cosf(a) * r0; py[n] = ay + sinf(a) * r0; } for (int i = 0; i <= M; i++, n++) { float a = a0 + PI + PI * i / M; px[n] = bx + cosf(a) * r1; py[n] = by + sinf(a) * r1; }
        for (int i = 1; i + 1 < n; i++) tri(px[0], py[0], px[i], py[i], px[i + 1], py[i + 1], c);
    }
'@)
$t = $t.Replace('hw = e * 0.52f, hh = e * 0.36f', 'hw = e * 0.60f, hh = e * 0.60f')
[IO.File]::WriteAllText($f, $t)
$f = 'src\sound.h'; $t = [IO.File]::ReadAllText($f)
$t = $t.Replace('S_ENGINE };', 'S_ENGINE, S_BOOM, S_ROCK, S_CLANG, S_HISS };').Replace('.5f, .2f, .5f };', '.5f, .2f, .5f, 2.6f, .3f, .35f, .3f };')
$t = $t.Replace('y = a.lp * e * .6f; break; }', 'y = a.lp * e * .6f; break; case S_BOOM: a.lp += (n - a.lp) * (.012f + .25f * expf(-t * 9)); y = (a.lp * 5 * expf(-t * 1.8f) + sinf(260 * (1 - expf(-t * 3))) * expf(-t * 3.2f) * .9f + n * expf(-t * 40) * .6f) * tmin(1.f, t * 900); break; case S_ROCK: a.lp += (n - a.lp) * .12f; y = (a.lp * 1.6f + sinf(t * 500 * (1 - t)) * .5f) * expf(-t * 17); break; case S_CLANG: y = (sinf(t * 11000) + sinf(t * 16700) * .6f + sinf(t * 7100) * .5f) * expf(-t * 14) * .16f; break; case S_HISS: y = n * e * e * .12f; break; }')
[IO.File]::WriteAllText($f, $t)
