[CmdletBinding(PositionalBinding = $false)]
param(
    [Parameter(Position = 0)][string]$Map = "",
    [switch]$Package,
    [string]$Tools = "sdhlt\sdhlt-v1.3.1\tools\Win64",
    [string]$Clang = "C:\msys64\clang64\bin",
    [string]$Game = ""
)
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

function Run([string]$exe, [string[]]$params) {
    Write-Host "> $exe $params" -ForegroundColor Cyan
    & $exe @params
    if ($LASTEXITCODE -ne 0) { throw "$exe failed (exit code $LASTEXITCODE)" }
}

function Get-Tool([string]$name) {
    foreach ($f in "${name}_x64.exe", "$name.exe") {
        $p = Join-Path $Tools $f
        if (Test-Path $p) { return (Resolve-Path $p).Path }
    }
    throw "$name not found in $Tools (README, Setup)"
}

function Find-Game {
    $steam = @()
    try { $steam += (Get-ItemProperty HKCU:\Software\Valve\Steam -ErrorAction Stop).SteamPath } catch {}
    $steam += "${env:ProgramFiles(x86)}\Steam"
    foreach ($s in $steam) {
        $libs = @($s)
        $vdf = Join-Path $s "steamapps\libraryfolders.vdf"
        if (Test-Path $vdf) {
            $libs += Select-String -Path $vdf -Pattern '"path"\s+"([^"]+)"' |
                ForEach-Object { $_.Matches[0].Groups[1].Value -replace '\\\\', '\' }
        }
        foreach ($l in $libs) {
            $v = Join-Path $l "steamapps\common\Half-Life\valve"
            if (Test-Path (Join-Path $v "liblist.gam")) { return (Resolve-Path $v).Path }
        }
    }
    return ""
}

function Build-Cpp {
    foreach ($t in "cmake.exe", "ninja.exe", "clang++.exe") {
        if (-not (Test-Path (Join-Path $Clang $t))) { throw "$t not found in $Clang (README, Setup)" }
    }
    $env:PATH = "$((Resolve-Path $Clang).Path);$env:PATH"
    if (-not (Test-Path build\cpp\build.ninja)) {
        Run "cmake.exe" @("-S", ".", "-B", "build\cpp", "-G", "Ninja", "-DCMAKE_CXX_COMPILER=clang++")
    }
    Run "cmake.exe" @("--build", "build\cpp")
}

function Save-Jpeg([string]$ppm, [string]$jpg) {
    if (-not ("PpmToJpeg" -as [type])) {
        Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System; using System.IO; using System.Drawing; using System.Drawing.Imaging; using System.Linq;
public static class PpmToJpeg {
    public static void Convert(string src, string dst) {
        byte[] d = File.ReadAllBytes(src); int pos = 0; string[] f = new string[4];
        for (int k = 0; k < 4; k++) { int s = pos; while (d[pos] != '\n' && d[pos] != ' ') pos++; f[k] = System.Text.Encoding.ASCII.GetString(d, s, pos - s); pos++; }
        int w = int.Parse(f[1]), h = int.Parse(f[2]);
        using (var bmp = new Bitmap(w, h, PixelFormat.Format24bppRgb)) {
            var bd = bmp.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.WriteOnly, PixelFormat.Format24bppRgb);
            byte[] row = new byte[bd.Stride];
            for (int y = 0; y < h; y++) {
                for (int x = 0; x < w; x++) { int i = pos + (y * w + x) * 3; row[x * 3] = d[i + 2]; row[x * 3 + 1] = d[i + 1]; row[x * 3 + 2] = d[i]; }
                System.Runtime.InteropServices.Marshal.Copy(row, 0, bd.Scan0 + y * bd.Stride, bd.Stride);
            }
            bmp.UnlockBits(bd);
            var codec = ImageCodecInfo.GetImageEncoders().First(c => c.FormatID == ImageFormat.Jpeg.Guid);
            var ps = new EncoderParameters(1); ps.Param[0] = new EncoderParameter(Encoder.Quality, 90L);
            bmp.Save(dst, codec, ps);
        }
    }
}
'@
    }
    [PpmToJpeg]::Convert((Resolve-Path $ppm).Path, (Join-Path (Resolve-Path (Split-Path $jpg)).Path (Split-Path $jpg -Leaf)))
}

function Get-ReleaseTags {
    $tags = @(& git tag --points-at HEAD | Where-Object { $_ -match '^.+-v\d+\.\d+\.\d+$' -and (-not $Map -or $_ -like "$Map-v*") })
    if (-not $tags.Count) { throw "HEAD has no <map>-vX.Y.Z tag$(if ($Map) { " for $Map" }): a release zip is made from its tag" }
    if (& git status --porcelain) { throw "The working tree has changes: a release zip is made from a clean tag" }
    return $tags
}

function New-ReleaseZip([string]$name, [string]$version) {
    $zip = Join-Path (Resolve-Path build).Path "$name-$version.zip"
    Remove-Item $zip -ErrorAction SilentlyContinue
    Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
    $base = (Resolve-Path "dist\$name").Path
    $archive = [System.IO.Compression.ZipFile]::Open($zip, [System.IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($f in Get-ChildItem "dist\$name\valve" -Recurse -File) {
            $entry = $f.FullName.Substring($base.Length + 1).Replace('\', '/')
            [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $f.FullName, $entry)
        }
    } finally { $archive.Dispose() }
    Write-Host "Release zip: $zip" -ForegroundColor Green
}

function Invoke-MapCompilers([string]$name) {
    $csg = Get-Tool "sdHLCSG"; $bsp = Get-Tool "sdHLBSP"; $vis = Get-Tool "sdHLVIS"; $rad = Get-Tool "sdHLRAD"
    Push-Location "build\$name"
    try {
        Run $csg @("-wadinclude", "$name.wad", $name)
        Run $bsp @($name)
        Run $vis @("-full", $name)
        Run $rad @("-extra", "-bounce", "8", "-compress", "0", "-rgbcompress", "0", $name)
        foreach ($f in "$name.pts", "$name.lin") {
            if ((Test-Path $f) -and (Get-Item $f).Length -gt 0) { throw "$name leaks, see build\$name\$f" }
        }
        if (-not (Test-Path "$name.bsp")) { throw "$name.bsp was not produced, see build\$name\$name.log" }
        $warnings = @(Select-String -Path "$name.log" -Pattern "^Warning:" | Where-Object { $_.Line -notmatch "\(trigger_\w+\) bbox overlaps" })
        if ($warnings.Count) { $warnings | ForEach-Object { Write-Host "  $($_.Line)" -ForegroundColor Red }; throw "The map compilers gave $($warnings.Count) warnings for $name" }
    } finally { Pop-Location }
}

function Build-Map([string]$name) {
    Write-Host "== $name" -ForegroundColor Cyan
    $source = "maps\$name"; $out = "build\$name"; $valve = "$out\valve"; $program = "build\cpp\$name.exe"
    if (Test-Path $out) { Remove-Item $out -Recurse -Force }
    New-Item -ItemType Directory -Force "$out\tex", "$out\previews", "$valve\maps", "$valve\gfx\env", "$source\previews" | Out-Null

    Run $program @("textures", "$out\$name.wad", "$out\tex")
    Run $program @("map", "$out\$name.map")
    Run build\cpp\check_movement.exe @("$out\$name.map", "$out\tex", "$source\routes.txt")
    Run $program @("sky", "$valve\gfx\env\$name")
    Invoke-MapCompilers $name
    Copy-Item "$out\$name.bsp", "$source\$name.res", "$source\$name.txt" "$valve\maps\"
    $check = @("$valve\maps\$name.bsp", "$source\probes.txt")
    if ($Game) { $check += $Game } else { Write-Host "Half-Life not found: sounds and sprites are not checked." -ForegroundColor Yellow }
    Run build\cpp\check_bsp.exe $check
    Run build\cpp\render_previews.exe @("$out\$name.map", "$out\tex", "$valve\gfx\env\$name", "$source\previews.txt", "$out\previews")

    if (Test-Path "dist\$name") { Remove-Item "dist\$name" -Recurse -Force }
    New-Item -ItemType Directory -Force "dist\$name" | Out-Null
    Copy-Item $valve "dist\$name\valve" -Recurse
    Get-ChildItem "$out\previews" -Filter *.ppm | ForEach-Object { Save-Jpeg $_.FullName "$source\previews\$($_.BaseName).jpg" }
}

function Show-Destination([string]$name) {
    $target = if ($Game) { $Game } else { "<Half-Life folder>\valve" }
    Write-Host "To play ${name}, copy:" -ForegroundColor Green
    foreach ($folder in "maps", "gfx\env") { Write-Host "  dist\$name\valve\$folder\*  ->  $target\$folder\" -ForegroundColor Green }
}

$all = @(Get-ChildItem maps -Directory | Where-Object { Test-Path (Join-Path $_.FullName "layout.cpp") } | ForEach-Object { $_.Name })
if ($Map -and $all -notcontains $Map) { throw "No map $Map in maps\. Maps: $($all -join ', ')" }
$tags = @(if ($Package) { Get-ReleaseTags })
$names = if ($Package) { $tags -replace '-v[\d.]+$', '' } elseif ($Map) { @($Map) } else { $all }
foreach ($name in $names) { if ($all -notcontains $name) { throw "The tag names $name, which is not in maps\" } }
if (-not $Game) { $Game = Find-Game }

Build-Cpp
foreach ($name in $names) { Build-Map $name }
foreach ($tag in $tags) { New-ReleaseZip ($tag -replace '-v[\d.]+$', '') ($tag -replace '^.+-v', '') }
foreach ($name in $names) { Show-Destination $name }
