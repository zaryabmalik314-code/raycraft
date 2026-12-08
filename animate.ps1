# Render a video: the camera flies once around the scene.
#
#   .\animate.ps1                                   -> renders\lahore.mp4 (144 frames, about 6 s of video)
#   .\animate.ps1 scenes\shapes.txt shapes 96 40    -> scene, name, frames, rays per pixel
#
# Needs ffmpeg to join the frames into an MP4.
param(
    [string]$scene = "scenes\lahore.txt",
    [string]$name = "",
    [int]$frames = 144,
    [int]$samples = 40,
    [int]$width = 960,
    [double]$degrees = 360
)
Set-Location $PSScriptRoot
if ($name -eq "") { $name = [IO.Path]::GetFileNameWithoutExtension($scene) }
New-Item -ItemType Directory -Force build, renders, renders\frames | Out-Null
Remove-Item "renders\frames\$($name)_*.bmp" -ErrorAction SilentlyContinue

if (-not (Get-Command g++ -ErrorAction SilentlyContinue)) { Write-Host "g++ not found" -ForegroundColor Red; exit 1 }
if (-not (Get-Command ffmpeg -ErrorAction SilentlyContinue)) { Write-Host "ffmpeg not found: install with  winget install ffmpeg" -ForegroundColor Red; exit 1 }

g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp -o build/raycraft.exe
if ($LASTEXITCODE -ne 0) { Write-Host "Compile failed" -ForegroundColor Red; exit 1 }

Write-Host "Rendering $frames frames of $scene ..."
.\build\raycraft.exe $scene "renders\frames\$name" --orbit $frames $degrees $samples $width
if ($LASTEXITCODE -ne 0) { Write-Host "Render failed" -ForegroundColor Red; exit 1 }

ffmpeg -y -loglevel error -framerate 24 -i "renders\frames\$($name)_%03d.bmp" -c:v libx264 -pix_fmt yuv420p -crf 18 "renders\$name.mp4"
if ($LASTEXITCODE -ne 0) { Write-Host "Could not make the video" -ForegroundColor Red; exit 1 }
Write-Host "Saved renders\$name.mp4" -ForegroundColor Green
Start-Process "renders\$name.mp4"
