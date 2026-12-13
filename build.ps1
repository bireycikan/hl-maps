param(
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

function Get-ReleaseTag {
    $tag = @(& git tag --points-at HEAD) -match '^v\d+\.\d+\.\d+$' | Select-Object -First 1
    if (-not $tag) { throw "HEAD has no vX.Y.Z tag: a release zip is made from its tag" }
    if (& git status --porcelain) { throw "The working tree has changes: a release zip is made from a clean tag" }
    return $tag
}

function New-ReleaseZip([string]$tag) {
    $zip = Join-Path (Resolve-Path build).Path "aphelion-$($tag.Substring(1)).zip"
    Remove-Item $zip -ErrorAction SilentlyContinue
    Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
    $base = (Resolve-Path dist).Path
    $archive = [System.IO.Compression.ZipFile]::Open($zip, [System.IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($f in Get-ChildItem dist\valve -Recurse -File) {
            $name = $f.FullName.Substring($base.Length + 1).Replace('\', '/')
            [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $f.FullName, $name)
        }
    } finally { $archive.Dispose() }
    Write-Host "Release zip: $zip" -ForegroundColor Green
}

if (-not $Game) { $Game = Find-Game }
$tag = if ($Package) { Get-ReleaseTag } else { "" }
foreach ($d in "build\valve", "build\tex") { if (Test-Path $d) { Remove-Item $d -Recurse -Force } }
New-Item -ItemType Directory -Force build\tex, build\valve\maps, build\valve\gfx\env | Out-Null

Build-Cpp
Run build\cpp\aphelion.exe @("textures", "build\aphelion.wad", "build\tex")
Run build\cpp\aphelion.exe @("map", "build\aphelion.map")
Run build\cpp\check_movement.exe @("build\aphelion.map", "build\tex", "maps\aphelion\routes.txt")
Run build\cpp\aphelion.exe @("sky", "build\valve\gfx\env\aphelion")
Copy-Item maps\aphelion\aphelion.res, maps\aphelion\aphelion.txt build\valve\maps\

$csg = Get-Tool "sdHLCSG"; $bsp = Get-Tool "sdHLBSP"; $vis = Get-Tool "sdHLVIS"; $rad = Get-Tool "sdHLRAD"
Push-Location build
try {
    Remove-Item aphelion.bsp, aphelion.pts, aphelion.lin, aphelion.err -ErrorAction SilentlyContinue
    Run $csg @("-wadinclude", "aphelion.wad", "aphelion")
    Run $bsp @("aphelion")
    Run $vis @("-full", "aphelion")
    Run $rad @("-extra", "-bounce", "8", "-compress", "0", "-rgbcompress", "0", "aphelion")
    foreach ($f in "aphelion.pts", "aphelion.lin") {
        if ((Test-Path $f) -and (Get-Item $f).Length -gt 0) { throw "The map leaks, see build\$f" }
    }
    if (-not (Test-Path aphelion.bsp)) { throw "aphelion.bsp was not produced, see build\aphelion.log" }
    $warnings = @(Select-String -Path aphelion.log -Pattern "^Warning:" | Where-Object { $_.Line -notmatch "\(trigger_\w+\) bbox overlaps" })
    if ($warnings.Count) { $warnings | ForEach-Object { Write-Host "  $($_.Line)" -ForegroundColor Red }; throw "The map compilers gave $($warnings.Count) warnings" }
} finally { Pop-Location }

Copy-Item build\aphelion.bsp build\valve\maps\
$check = @("build\valve\maps\aphelion.bsp", "maps\aphelion\probes.txt")
if ($Game) { $check += $Game } else { Write-Host "Half-Life not found: sounds and sprites are not checked." -ForegroundColor Yellow }
Run build\cpp\check_bsp.exe $check
if (Test-Path dist) { Remove-Item dist -Recurse -Force }
New-Item -ItemType Directory -Force dist | Out-Null
Copy-Item build\valve dist\valve -Recurse

if (Test-Path build\previews) { Remove-Item build\previews -Recurse -Force }
New-Item -ItemType Directory -Force build\previews, maps\aphelion\previews | Out-Null
Run build\cpp\render_previews.exe @("build\aphelion.map", "build\tex", "build\valve\gfx\env\aphelion", "maps\aphelion\previews.txt", "build\previews")
Get-ChildItem build\previews -Filter *.ppm | ForEach-Object { Save-Jpeg $_.FullName "maps\aphelion\previews\$($_.BaseName).jpg" }

if ($Package) { New-ReleaseZip $tag }
$target = if ($Game) { $Game } else { "the Half-Life folder's valve folder" }
Write-Host "To play: copy everything in dist\valve into $target" -ForegroundColor Green
