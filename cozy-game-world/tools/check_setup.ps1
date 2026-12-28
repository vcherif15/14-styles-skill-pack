# Checks what this skill needs and prints the exact install line for anything that is missing. It installs nothing by itself.
$ok = $true
$n = Get-Command node -ErrorAction SilentlyContinue
if ($n) { $v = (& node -v); if ([int]($v.TrimStart("v").Split(".")[0]) -ge 18) { Write-Host "Node: yes ($v)" } else { $ok = $false; Write-Host "Node: too old ($v), 18 or newer is needed"; Write-Host "  install:  winget install -e --id OpenJS.NodeJS.LTS   (then close and reopen Claude)" } } else { $ok = $false; Write-Host "Node: MISSING"; Write-Host "  install:  winget install -e --id OpenJS.NodeJS.LTS   (then close and reopen Claude)" }
if (Get-Command ffmpeg -ErrorAction SilentlyContinue) { Write-Host "ffmpeg: yes" } else { $ok = $false; Write-Host "ffmpeg: MISSING"; Write-Host "  install:  winget install -e --id Gyan.FFmpeg   (then close and reopen Claude)" }
$dirs = @($env:ProgramFiles, ${env:ProgramFiles(x86)}, $env:LOCALAPPDATA) | Where-Object { $_ }
$b = $dirs | ForEach-Object { "$_\Google\Chrome\Application\chrome.exe"; "$_\Microsoft\Edge\Application\msedge.exe" } | Where-Object { Test-Path $_ } | Select-Object -First 1
if ($env:COZY_CHROME) { $b = $env:COZY_CHROME }
if ($b) { Write-Host "Browser: yes ($b)" } else { $ok = $false; Write-Host "Browser: MISSING (Chrome or Edge)"; Write-Host "  install:  winget install -e --id Google.Chrome" }
$g = (Get-CimInstance Win32_VideoController -ErrorAction SilentlyContinue | ForEach-Object { $_.Name }) -join ", "
Write-Host "Graphics card: $g   ('check' prints which one the browser really uses)"
if ($ok) { Write-Host "Ready." } else { Write-Host "Not ready yet. Ask the user before installing anything." }
