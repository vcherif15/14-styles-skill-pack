# Builds the joiner. Use:  powershell -ExecutionPolicy Bypass -File tools\build.ps1 path\to\join.exe
param([string]$Out = "join.exe")
$cc = @("g++","clang++") | Where-Object { Get-Command $_ -ErrorAction SilentlyContinue } | Select-Object -First 1
if (-not $cc) { Write-Host "No C++ compiler found. Run tools\check_setup.ps1"; exit 1 }
$flags = @("-std=c++17","-O2","-w"); if ($cc -eq "g++") { $flags += "-static" }
& $cc @flags (Join-Path $PSScriptRoot "join.cpp") -o $Out
if ($LASTEXITCODE -eq 0) { Write-Host "Built: $Out" } else { exit 1 }
