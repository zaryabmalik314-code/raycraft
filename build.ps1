# Build and run RayCraft.  Usage:  .\build.ps1
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build, renders | Out-Null

g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp -o build/raycraft.exe
if ($LASTEXITCODE -ne 0) { throw "Compile failed" }

.\build\raycraft.exe
