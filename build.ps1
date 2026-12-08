# Build RayCraft and render a scene.
#
#   .\build.ps1                                   -> renders scenes\hero.txt to renders\hero.bmp
#   .\build.ps1 scenes\cover.txt renders\cover    -> any scene, any output name
#
# Note: no "$ErrorActionPreference = Stop" here. Windows PowerShell 5.1 would treat the progress
# text the renderer prints on stderr as an error. Exit codes are checked instead.
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build, renders | Out-Null

$scene = if ($args.Count -ge 1) { $args[0] } else { "scenes\hero.txt" }
$out   = if ($args.Count -ge 2) { $args[1] } else { "renders\" + [IO.Path]::GetFileNameWithoutExtension($scene) }

if (-not (Get-Command g++ -ErrorAction SilentlyContinue)) {
    Write-Host "g++ not found. Install it with:  winget install -e --id BrechtSanders.WinLibs.POSIX.UCRT  then open a new terminal." -ForegroundColor Red
    exit 1
}

g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp -o build/raycraft.exe
if ($LASTEXITCODE -ne 0) { Write-Host "Compile failed" -ForegroundColor Red; exit 1 }

.\build\raycraft.exe $scene $out
if ($LASTEXITCODE -ne 0) { Write-Host "Render failed" -ForegroundColor Red; exit 1 }

# Optional: also save a PNG if ffmpeg is installed.
if (Get-Command ffmpeg -ErrorAction SilentlyContinue) {
    ffmpeg -y -loglevel error -i "$out.bmp" "$out.png"
    if ($LASTEXITCODE -eq 0) { Write-Host "Also saved $out.png" }
    else { Write-Host "Could not write $out.png (is it open in Photos?). The .bmp is saved." -ForegroundColor Yellow }
}
