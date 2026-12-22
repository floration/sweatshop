# Turns assets\palettes\*.gpl (GIMP palettes) into web\palettes.js. Drop more .gpl files in there to add palettes.
# The first run unpacks them from uploads\palettes.zip.
$ErrorActionPreference = 'Stop'
$dir = 'assets\palettes'
if (-not (Test-Path $dir)) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    New-Item -ItemType Directory $dir | Out-Null
    $zip = [IO.Compression.ZipFile]::OpenRead((Resolve-Path 'uploads\palettes.zip').Path)
    foreach ($e in $zip.Entries) { if ($e.Name -match '^[\w\-]+\.gpl$') { [IO.Compression.ZipFileExtensions]::ExtractToFile($e, (Join-Path (Resolve-Path $dir).Path $e.Name)) } }
    $zip.Dispose()
}
# file name = label shown in the app. Anything not listed shows up under "Other" with its file name.
$groups = [ordered]@{
    'Pixel art' = 'a64=A64|aap-64=AAP-64|aap-micro12=AAP-Micro12|aap-radiantxv=AAP-RadiantXV|aap-splendor128=AAP-Splendor128|arne16=Arne 16|arne32=Arne 32|arq4=ARQ4|arq16=ARQ16|bubblegum-16=Bubblegum 16|cg-arne=CG Arne|copper-tech=Copper Tech|cpc-boy=CPC Boy|db16=DB16 (DawnBringer)|db32=DB32 (DawnBringer)|edg8=EDG8 (Endesga)|edg16=EDG16 (Endesga)|edg32=EDG32 (Endesga)|en4=EN4|enos16=ENOS16|eroge-copper=Eroge Copper|hept32=HEPT32|jmp=JMP|mail24=Mail 24|matriax8c=Matriax8c|nyx8=NYX8|psygnosia=Psygnosia|rosy-42=Rosy 42|simplejpc-16=SimpleJPC-16|zughy-32=Zughy 32'
    'Computers and consoles' = 'apple-ii=Apple II|atari2600-ntsc=Atari 2600 NTSC|atari2600-pal=Atari 2600 PAL|cga=CGA, all 16|cga0=CGA 0|cga0hi=CGA 0 bright|cga1=CGA 1|cga1hi=CGA 1 bright|cga3rd=CGA 3rd|cga3rdhi=CGA 3rd bright|commodore64=Commodore 64|commodore-plus4=Commodore Plus/4|commodore-vic20=Commodore VIC-20|cpc=Amstrad CPC|gameboy=Game Boy|gameboy-color-type1=Game Boy Color|master-system=Master System|msx1=MSX|msx2=MSX2|nes=NES|nes-ntsc=NES NTSC|pico-8=PICO-8|smile-basic=SmileBASIC|teletext=Teletext|vga-13h=VGA mode 13h|virtualboy=Virtual Boy|win16=Windows 16|zx-spectrum=ZX Spectrum'
    'Other' = 'google-ui=Google UI|minecraft=Minecraft|monokai=Monokai|solarized=Solarized|web-safe-colors=Web safe|x11=X11'
}
$info = @{}; $order = 0
foreach ($g in $groups.Keys) { foreach ($p in $groups[$g].Split('|')) { $id, $label = $p.Split('=', 2); $info[$id] = @{ label = $label; group = $g; order = $order++ } } }

$rows = foreach ($f in Get-ChildItem $dir -Filter *.gpl) {
    $id = $f.BaseName.ToLower(); $text = [IO.File]::ReadAllLines($f.FullName)
    if ($text[0].Trim() -ne 'GIMP Palette') { throw "$($f.Name) is not a GIMP palette" }
    $rgba = $text -match '^Channels:\s*RGBA'; $by = ''; $cols = New-Object Collections.Generic.List[string]
    foreach ($l in $text) {
        if ($l -match '^\s*(\d+)\s+(\d+)\s+(\d+)(?:\s+(\d+))?(?:\s|$)') {
            if ($rgba -and $matches[4] -eq '0') { continue } # the "transparent" entry
            $v = 1..3 | ForEach-Object { [int]$matches[$_] }
            if (($v | Measure-Object -Maximum).Maximum -gt 255) { throw "$($f.Name): bad color '$l'" }
            $h = '{0:x2}{1:x2}{2:x2}' -f $v; if (-not $cols.Contains($h)) { $cols.Add($h) }
        } elseif (-not $by -and $l -match '^(?:#|Description:).*\bby\s+(.+?)(?:\s+for the .*|\.)?\s*$') { $by = $matches[1] }
        elseif ($l.Trim() -and $l -notmatch '^\s*#|^GIMP|^(Palette )?Name:|^Columns:|^Channels:|^Description:|^Colors:') { throw "$($f.Name): cannot read '$l'" }
    }
    if ($cols.Count -lt 2 -or $cols.Count -gt 256) { throw "$($f.Name): $($cols.Count) colors" }
    $i = $info[$id]; if (-not $i) { $i = @{ label = $f.BaseName; group = 'Other'; order = 1000 } }
    [pscustomobject]@{ order = $i.order; id = $id; label = $i.label; group = $i.group; by = $by; hex = $cols -join '' ; n = $cols.Count }
}
$out = @('// Made by tools/mkpalettes.ps1 from assets/palettes/*.gpl. Do not edit.', '// [id, label, group, author, colors as rrggbb]', 'export const PALETTES = [')
foreach ($r in $rows | Sort-Object order, id) { $out += '  ' + (ConvertTo-Json @($r.id, $r.label, $r.group, $r.by, $r.hex) -Compress) + ',' }
$out += '].map(([id, label, group, by, hex]) => ({ id, label, group, by, colors: hex.match(/.{6}/g).map(h => [0, 2, 4].map(i => parseInt(h.slice(i, i + 2), 16))) }));'
[IO.File]::WriteAllText((Join-Path (Get-Location).Path 'web\palettes.js'), ($out -join "`n") + "`n")
"$(@($rows).Count) palettes"
