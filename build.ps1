# Build RayCraft and render a scene.
#
#   .\build.ps1                                   -> renders scenes\hero.txt to renders\hero.bmp
#   .\build.ps1 scenes\cover.txt renders\cover    -> any scene, any output name
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build, renders | Out-Null

$scene = if ($args.Count -ge 1) { $args[0] } else { "scenes\hero.txt" }
$out   = if ($args.Count -ge 2) { $args[1] } else { "renders\" + [IO.Path]::GetFileNameWithoutExtension($scene) }

if (-not (Get-Command g++ -ErrorAction SilentlyContinue)) {
    throw "g++ not found. Install it with:  winget install -e --id BrechtSanders.WinLibs.POSIX.UCRT  then open a new terminal."
}

g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp -o build/raycraft.exe
if ($LASTEXITCODE -ne 0) { throw "Compile failed" }

.\build\raycraft.exe $scene $out
if ($LASTEXITCODE -ne 0) { throw "Render failed" }

# Optional: also save a PNG if ffmpeg is installed.
if (Get-Command ffmpeg -ErrorAction SilentlyContinue) {
    ffmpeg -y -loglevel error -i "$out.bmp" "$out.png"
    Write-Host "Also saved $out.png"
}
