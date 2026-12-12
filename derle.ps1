# aphelion: generates the map, compiles it and fills dist\ (Windows).
# Usage:  powershell -ExecutionPolicy Bypass -File derle.ps1 -Tools C:\sdhlt\tools\Win64
# Without -Tools only aphelion.map and aphelion.wad are generated.
param([string]$Tools = "")
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

function Run([string]$exe, [string[]]$params) {
    Write-Host "> $exe $params" -ForegroundColor Cyan
    & $exe @params
    if ($LASTEXITCODE -ne 0) { throw "$exe failed (exit code $LASTEXITCODE)" }
}
function Tool([string]$name) {
    foreach ($f in "${name}_x64.exe", "$name.exe") {
        $p = Join-Path $script:Tools $f
        if (Test-Path $p) { return $p }
    }
    throw "$name not found in $script:Tools"
}

$py = if (Get-Command py -ErrorAction SilentlyContinue) { "py" } else { "python" }
New-Item -ItemType Directory -Force build\tex, dist\valve\maps | Out-Null
Run $py @("src\textures.py", "build\aphelion.wad", "build\tex")
Run $py @("src\build_map.py", "build\aphelion.map")
Copy-Item build\aphelion.map, build\aphelion.wad . -Force
if (-not $Tools) { Write-Host "No -Tools folder given: .bsp was not built."; exit 0 }

$Tools = (Resolve-Path $Tools).Path
$csg = Tool "sdHLCSG"; $bsp = Tool "sdHLBSP"; $vis = Tool "sdHLVIS"; $rad = Tool "sdHLRAD"
Push-Location build
try {
    Remove-Item aphelion.bsp, aphelion.pts, aphelion.lin, aphelion.err -ErrorAction SilentlyContinue
    Run $csg @("-wadinclude", "aphelion.wad", "aphelion")
    Run $bsp @("aphelion")
    Run $vis @("-full", "aphelion")
    Run $rad @("-extra", "-bounce", "8", "aphelion")
    foreach ($f in "aphelion.pts", "aphelion.lin") {
        if ((Test-Path $f) -and (Get-Item $f).Length -gt 0) { throw "The map leaks, see build\$f" }
    }
    if (-not (Test-Path aphelion.bsp)) { throw "aphelion.bsp was not produced, see build\aphelion.log" }
    Copy-Item aphelion.bsp ..\dist\valve\maps\ -Force
} finally { Pop-Location }
Get-ChildItem dist\valve\maps
