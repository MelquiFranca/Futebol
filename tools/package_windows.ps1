param([string]$Build = "build/release", [string]$Output = "packages")
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root
$stage = Join-Path $Output "Futebol2-0.1.6-Windows"
New-Item -ItemType Directory -Force -Path $stage | Out-Null
Copy-Item "$Build/futebol_desktop.exe" $stage
Copy-Item "$Build/SDL3.dll" $stage
Copy-Item "$Build/config" $stage -Recurse -Force
Copy-Item "docs/WINDOWS.txt" $stage
Copy-Item "README.md" $stage
$license = Get-ChildItem "$Build/_deps/sdl3-src" -Filter "LICENSE*" -File | Select-Object -First 1
if (-not $license) { throw "SDL3 license missing" }
Copy-Item $license.FullName "$stage/SDL3-LICENSE.txt"
$zip = Join-Path $Output "Futebol2-0.1.6-Windows.zip"
Compress-Archive -Path "$stage/*" -DestinationPath $zip -Force
Get-FileHash $zip -Algorithm SHA256 | Format-List
