# Builds a Release engine_playtest and assembles a distributable zip at dist/HoldTheBlock.zip.
# Usage (from anywhere):  pwsh -File scripts/package.ps1
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

Write-Host "==> Building Release..."
cmake --build --preset windows-vs2022-release
if ($LASTEXITCODE -ne 0) { throw "Release build failed" }

$bin = Join-Path $root "build-vs2022\Release"
$exe = Join-Path $bin "engine_playtest.exe"
if (-not (Test-Path $exe)) { throw "engine_playtest.exe not found at $exe" }

$stage = Join-Path $root "dist\HoldTheBlock"
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
New-Item -ItemType Directory -Force -Path $stage | Out-Null

Write-Host "==> Staging files..."
Copy-Item $exe $stage
# Runtime DLLs the post-build step copied next to the exe (e.g. SDL2.dll).
Get-ChildItem $bin -Filter *.dll | ForEach-Object { Copy-Item $_.FullName $stage }
# Runtime assets and the player guide.
Copy-Item -Recurse (Join-Path $root "assets") (Join-Path $stage "assets")
Copy-Item (Join-Path $root "docs\how_to_play.md") (Join-Path $stage "HOW_TO_PLAY.md")

$zip = Join-Path $root "dist\HoldTheBlock.zip"
if (Test-Path $zip) { Remove-Item -Force $zip }
Write-Host "==> Zipping..."
Compress-Archive -Path (Join-Path $stage "*") -DestinationPath $zip

$sizeMB = [math]::Round((Get-Item $zip).Length / 1MB, 2)
Write-Host "==> Packaged: $zip ($sizeMB MB)"
Get-ChildItem $stage | Select-Object Name, Length | Format-Table | Out-String | Write-Host
