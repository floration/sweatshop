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
    Write-Packed ([IO.File]::ReadAllBytes("$here\obj\z\music.raw")) "$here\obj\z\music.z"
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
