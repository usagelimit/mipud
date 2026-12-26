$ErrorActionPreference="Stop"
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force out,dist | Out-Null
$v=(Get-Content VERSION -Raw).Trim()
if ($v -notmatch '^\d+\.\d+\.\d+$') { throw "Expected a numeric release version" }
'#define MIPUD_VERSION "' + $v + '"' | Set-Content out/version.h -Encoding ascii
./compile.cmd
if ($LASTEXITCODE) { throw "compile failed" }
python test.py
if ($LASTEXITCODE) { throw "tests failed" }
$compiler="${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
if (!(Test-Path $compiler)) { $compiler="iscc.exe" }
& $compiler "/DReleaseVersion=$v" /Qp setup.iss
if ($LASTEXITCODE) { throw "installer failed" }
Compress-Archive -Path out/mipud.exe,out/player.exe,watchtower.mip,station.mip,README.md -DestinationPath dist/MIPUD-portable-x64.zip -Force
$work="out/package-$([guid]::NewGuid())"
New-Item -ItemType Directory $work | Out-Null
./out/mipud.exe build watchtower.mip "$work/Emberwatch"
if ($LASTEXITCODE) { throw "game packaging failed" }
./out/mipud.exe glb watchtower.mip "$work/Watchtower.glb"
if ($LASTEXITCODE) { throw "model packaging failed" }
Compress-Archive -Path "$work/Emberwatch" -DestinationPath dist/Emberwatch-x64.zip -Force
Compress-Archive -Path "$work/Watchtower.glb",watchtower.mip -DestinationPath dist/Watchtower-GLB.zip -Force
Get-FileHash dist/MIPUD-Setup-x64.exe,dist/MIPUD-portable-x64.zip,dist/Emberwatch-x64.zip,dist/Watchtower-GLB.zip | ForEach-Object {
    "$($_.Hash)  $(Split-Path $_.Path -Leaf)"
} | Set-Content dist/SHA256SUMS.txt -Encoding ascii
