param(
    [switch]$Install,
    [switch]$Previews,
    [switch]$Sky,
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

function Build-Cpp([string]$src, [string]$exe) {
    $cxx = Join-Path $Clang "clang++.exe"
    if (-not (Test-Path $cxx)) { throw "clang++ not found in $Clang (README, Setup)" }
    if ((Test-Path $exe) -and (Get-Item $exe).LastWriteTime -gt (Get-Item $src).LastWriteTime) { return }
    Run $cxx @("-O3", "-std=c++17", "-static", "-Wall", "-o", $exe, $src)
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

function Get-ServerProcess([int]$port) {
    @(Get-CimInstance Win32_Process -Filter "Name='hlds.exe'" | Where-Object { $_.CommandLine -match "-port $port\b" })
}

function Stop-Server([int]$port) {
    foreach ($q in Get-ServerProcess $port) {
        try { Stop-Process -Id $q.ProcessId -Force -ErrorAction Stop } catch {}
    }
    $deadline = (Get-Date).AddSeconds(30)
    while ((Get-ServerProcess $port).Count -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 500 }
    if ((Get-ServerProcess $port).Count) { throw "The game server on port $port did not stop" }
}

function Test-ServerLoad([string]$valve) {
    $root = Split-Path $valve
    $log = Join-Path $root "qconsole.log"
    $saved = if (Test-Path $log) { [System.IO.File]::ReadAllBytes($log) } else { $null }
    $lines = @()
    try {
        Remove-Item $log -ErrorAction SilentlyContinue
        $port = Get-Random -Minimum 27200 -Maximum 27900
        Start-Process (Join-Path $root "hlds.exe") -WorkingDirectory $root -WindowStyle Minimized -ArgumentList `
            "-console -game valve -condebug -port $port +sv_lan 1 +developer 2 +maxplayers 8 +deathmatch 1 +map aphelion"
        try {
            $deadline = (Get-Date).AddSeconds(60)
            while ((Get-Date) -lt $deadline) {
                Start-Sleep -Milliseconds 500
                if ((Test-Path $log) -and (Select-String -Path $log -Pattern "entities inhibited|FATAL ERROR" -Quiet)) { break }
            }
        } finally { Stop-Server $port }
        if (-not (Test-Path $log)) { throw "The game server wrote no log" }
        $lines = Get-Content $log
    } finally {
        if ($null -ne $saved) { [System.IO.File]::WriteAllBytes($log, $saved) } else { Remove-Item $log -ErrorAction SilentlyContinue }
    }
    $harmless = "failed to locate sequence file|room_type not found|exec maps/aphelion_load\.cfg|exec listip\.cfg|exec banned\.cfg|Can't init info_texlights"
    $bad = @($lines | Where-Object { $_ -match "error|fell out|can't|couldn't|missing|not found|bad |overflow" -and $_ -notmatch $harmless })
    if (-not ($lines -match "entities inhibited")) { $bad += "the map did not finish loading" }
    if ($bad.Count) { $bad | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }; throw "The game server reported problems loading aphelion" }
    Write-Host "Game server: aphelion loads without errors" -ForegroundColor Green
}

function New-ReleaseZip {
    $tag = @(& git tag --points-at HEAD) -match '^v\d+\.\d+\.\d+$' | Select-Object -First 1
    if (-not $tag) { throw "HEAD has no vX.Y.Z tag: a release zip is made from its tag" }
    if (& git status --porcelain) { throw "The working tree has changes: a release zip is made from a clean tag" }
    $check = @("src\check_bsp.py", "dist\valve\maps\aphelion.bsp")
    if ($Game) { $check += $Game }
    Run $py $check
    New-Item -ItemType Directory -Force build | Out-Null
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

$py = if (Get-Command py -ErrorAction SilentlyContinue) { "py" } else { "python" }
if (-not $Game) { $Game = Find-Game }
if ($Package) { New-ReleaseZip; exit 0 }
New-Item -ItemType Directory -Force build\tex, dist\valve\maps, dist\valve\gfx\env | Out-Null

Run $py @("src\textures.py", "build\aphelion.wad", "build\tex")
Run $py @("src\build_map.py", "build\aphelion.map")
Copy-Item build\aphelion.map, build\aphelion.wad . -Force
Build-Cpp src\check.cpp build\check.exe
Run build\check.exe @("build\aphelion.map", "build\tex")

if ($Sky) {
    Build-Cpp src\sky.cpp build\sky.exe
    Run build\sky.exe @("dist\valve\gfx\env\aphelion")
}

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
} finally { Pop-Location }

$check = @("src\check_bsp.py", "build\aphelion.bsp")
if ($Game) { $check += $Game } else { Write-Host "Half-Life not found: sounds and sprites are not checked." -ForegroundColor Yellow }
Run $py $check
Copy-Item build\aphelion.bsp dist\valve\maps\ -Force

if ($Previews) {
    New-Item -ItemType Directory -Force build\previews, previews | Out-Null
    Run build\check.exe @("build\aphelion.map", "build\tex", "dist\valve\gfx\env\aphelion", "build\previews", "800", "4", "12")
    Get-ChildItem build\previews -Filter *.ppm | ForEach-Object { Save-Jpeg $_.FullName "previews\$($_.BaseName).jpg" }
}

if ($Install) {
    if (-not $Game) { throw "Half-Life not found, give its valve folder with -Game" }
    Copy-Item dist\valve\* $Game -Recurse -Force
    Write-Host "Installed into $Game" -ForegroundColor Green
    Test-ServerLoad $Game
}
