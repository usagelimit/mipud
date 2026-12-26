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
Compress-Archive -Path out/mipud.exe,station.mip,README.md -DestinationPath dist/MIPUD-portable-x64.zip -Force
Get-FileHash dist/MIPUD-Setup-x64.exe,dist/MIPUD-portable-x64.zip | ForEach-Object {
    "$($_.Hash)  $(Split-Path $_.Path -Leaf)"
} | Set-Content dist/SHA256SUMS.txt -Encoding ascii
