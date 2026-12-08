# Type a sentence, get a ray traced picture.
#
#   .\raycraft "3 glass balls and 1 gold ball on a checker floor at sunset"
#   .\raycraft "many colourful balls on a mirror floor"
#   .\raycraft "a huge glowing orange ball and 5 small chrome balls at night"
#
# Compiles RayCraft if the code changed, renders the sentence, saves renders\gen_<time>.png and opens it.
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build, renders | Out-Null

if ($args.Count -lt 1) {
    Write-Host 'Usage: .\raycraft "3 glass balls and 1 gold ball on a checker floor at sunset"' -ForegroundColor Yellow
    exit 1
}
$prompt = $args -join " "

if (-not (Get-Command g++ -ErrorAction SilentlyContinue)) {
    Write-Host "g++ not found. Install it with:  winget install -e --id BrechtSanders.WinLibs.POSIX.UCRT  then open a new terminal." -ForegroundColor Red
    exit 1
}

# Rebuild only when a source file is newer than the program.
$exe = "build\raycraft.exe"
$newest = (Get-ChildItem src -File | Sort-Object LastWriteTime -Descending | Select-Object -First 1).LastWriteTime
if (-not (Test-Path $exe) -or (Get-Item $exe).LastWriteTime -lt $newest) {
    Write-Host "Compiling..."
    g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp -o $exe
    if ($LASTEXITCODE -ne 0) { Write-Host "Compile failed" -ForegroundColor Red; exit 1 }
}

# A new file name every time, so an image already open in Photos is never in the way.
$out = "renders\gen_" + (Get-Date -Format "HHmmss")
& .\$exe --prompt $prompt $out
if ($LASTEXITCODE -ne 0) { Write-Host "Render failed" -ForegroundColor Red; exit 1 }

$image = "$out.bmp"
if (Get-Command ffmpeg -ErrorAction SilentlyContinue) {
    ffmpeg -y -loglevel error -i "$out.bmp" "$out.png"
    if ($LASTEXITCODE -eq 0) { $image = "$out.png" }
}
Write-Host "Saved $image" -ForegroundColor Green
Start-Process $image
