# Makes the resources of the exe small. Called by build.bat.
# Every font in assets\fonts that is on the list, and all of web\*.txt together, become obj\z\<name>.z:
# four bytes with the real size, then a deflate stream. src\pack.h unpacks them.
# With -music it only packs obj\z\music.raw, which tools\midimaker makes later in the build.
param([string]$fonts, [switch]$music)
$ErrorActionPreference = 'Stop'
$here = (Get-Location).Path
New-Item -ItemType Directory -Force "$here\obj\z" | Out-Null

function Write-Packed([byte[]]$bytes, [string]$file) {
    $m = New-Object IO.MemoryStream
    $m.Write([BitConverter]::GetBytes([int]$bytes.Length), 0, 4)
    $d = New-Object IO.Compression.DeflateStream($m, [IO.Compression.CompressionLevel]::Optimal, $true)
    $d.Write($bytes, 0, $bytes.Length)
    $d.Close()
    [IO.File]::WriteAllBytes($file, $m.ToArray())
}

if ($music) {
    # Several pieces, each of them packed on its own: see src\musiclib.h
    $raw = [IO.File]::ReadAllBytes("$here\obj\z\music.raw"); $n = [BitConverter]::ToInt32($raw, 0); $at = 4 + 4 * $n
    $head = New-Object IO.MemoryStream; $body = New-Object IO.MemoryStream; $head.Write([BitConverter]::GetBytes([int]$n), 0, 4)
    for ($i = 0; $i -lt $n; $i++) {
        $len = [BitConverter]::ToInt32($raw, 4 + 4 * $i); $was = $body.Length; $body.Write([BitConverter]::GetBytes([int]$len), 0, 4)
        $d = New-Object IO.Compression.DeflateStream($body, [IO.Compression.CompressionLevel]::Optimal, $true); $d.Write($raw, $at, $len); $d.Close(); $at += $len
        $head.Write([BitConverter]::GetBytes([int]($body.Length - $was)), 0, 4)
    }
    $body.WriteTo($head); [IO.File]::WriteAllBytes("$here\obj\z\music.z", $head.ToArray())
    Write-Output "music: $([int]((Get-Item "$here\obj\z\music.z").Length / 1024)) KB in the exe"
    exit 0
}

$rc = @()
foreach ($f in $fonts.Split(' ')) {
    Write-Packed ([IO.File]::ReadAllBytes("$here\assets\fonts\$f.ttf")) "$here\obj\z\$f.z"
    $rc += "$f ZFONT ""obj/z/$f.z"""
}
$text = ''
foreach ($t in Get-ChildItem "$here\web\*.txt" | Sort-Object Name) { $text += [IO.File]::ReadAllText($t.FullName).Replace("`r", '') + "`n" }
Write-Packed ([Text.Encoding]::ASCII.GetBytes($text)) "$here\obj\z\web.z"
Write-Packed ([IO.File]::ReadAllBytes("$here\assets\dos\ModernDOS8x16.ttf")) "$here\obj\z\dos.z"
$rc += 'DOS ZDOS "obj/z/dos.z"'
$rc += 'WEB ZTEXT "obj/z/web.z"'
$rc += 'MUSIC ZTEXT "obj/z/music.z"'
# The screenshots on the sites of the games
foreach ($s in Get-ChildItem "$here\assets\shots\*.shot" -ErrorAction SilentlyContinue | Sort-Object Name) {
    Write-Packed ([IO.File]::ReadAllBytes($s.FullName)) "$here\obj\z\shot_$($s.BaseName).z"
    $rc += "$($s.BaseName) ZSHOT ""obj/z/shot_$($s.BaseName).z"""
}
[IO.File]::WriteAllText("$here\obj\fonts.rc", ($rc -join "`r`n") + "`r`n")
