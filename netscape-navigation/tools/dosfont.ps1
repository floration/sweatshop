# Takes the 8 x 16 font out of goochie's modern_dos.zip into assets\dos, once. Called by build.bat while that folder has no font yet.
$ErrorActionPreference = 'Stop'
$here = (Get-Location).Path
New-Item -ItemType Directory -Force "$here\assets\dos" | Out-Null
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip = [IO.Compression.ZipFile]::OpenRead("$here\uploads\modern_dos.zip")
foreach ($e in $zip.Entries) {
    Write-Output "zip: $($e.FullName) $($e.Length)"
    if (-not $e.Name) { continue }
    # GetFileName: a name in a zip must not lead out of the folder
    $name = [IO.Path]::GetFileName($e.FullName)
    if ($name -match '8x16.*\.ttf$' -or $name -match '\.txt$') {
        [IO.Compression.ZipFileExtensions]::ExtractToFile($e, "$here\assets\dos\$name", $true)
    }
}
$zip.Dispose()
