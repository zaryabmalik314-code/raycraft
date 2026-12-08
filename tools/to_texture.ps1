# Turn any picture (.png, .jpg, ...) into a .ppm texture RayCraft can read.
#
#   .\tools\to_texture.ps1 C:\path\to\logo.png            -> textures\logo.ppm
#   then in a scene file:   texture logo image textures/logo.ppm
param([Parameter(Mandatory = $true)][string]$picture)
Set-Location (Split-Path $PSScriptRoot -Parent)
New-Item -ItemType Directory -Force textures | Out-Null
$name = [IO.Path]::GetFileNameWithoutExtension($picture)
ffmpeg -y -loglevel error -i $picture -vf "scale='min(1024,iw)':-1" -pix_fmt rgb24 "textures\$name.ppm"
if ($LASTEXITCODE -eq 0) { Write-Host "Saved textures\$name.ppm" -ForegroundColor Green }
else { Write-Host "Could not convert $picture (is ffmpeg installed?)" -ForegroundColor Red }
