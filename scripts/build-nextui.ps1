$ErrorActionPreference = 'Stop'
$ProjectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if (-not (Get-Command docker -ErrorAction SilentlyContinue)) {
    throw 'Install Docker Desktop and start it before building.'
}
$Image = 'ghcr.io/loveretro/tg5040-toolchain:latest'
docker pull $Image
if ($LASTEXITCODE -ne 0) { throw 'Toolchain image download failed.' }
docker run --rm -v "${ProjectRoot}:/root/workspace/game" -w /root/workspace/game $Image make handheld
if ($LASTEXITCODE -ne 0) { throw 'Cross compilation failed.' }
Write-Host "Pak: $ProjectRoot\build\Brick Mines.pak"
