# svad for Windows: .\build-svad-windows.ps1 [-Architecture x64] [-BuildType Release]  ->  libs\windows\<arch>\<release|debug>\svad.dll
param([string]$Architecture = "x64", [string]$BuildType = "Release")
$ErrorActionPreference = "Stop"
$Dir = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$BuildDir = Join-Path $Dir "build-windows-$Architecture"
cmake -S (Join-Path $Dir "sokol") -B $BuildDir -A $Architecture -DBUILD_SHARED_LIBS=ON
if ($LASTEXITCODE -ne 0) { exit 1 }
cmake --build $BuildDir --config $BuildType --target svad
if ($LASTEXITCODE -ne 0) { exit 1 }
$Dll = Get-ChildItem -Path $BuildDir -Recurse -Filter "svad.dll" | Select-Object -First 1
if (-not $Dll) { Write-Host "svad.dll not found"; exit 1 }
$Out = Join-Path $Dir "libs\windows\$Architecture\$($BuildType.ToLower())"
New-Item -ItemType Directory -Force -Path $Out | Out-Null
Copy-Item $Dll.FullName $Out -Force
Write-Host "Copied $($Dll.FullName) to $Out"
