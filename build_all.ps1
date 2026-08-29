$ErrorActionPreference = "Continue"
$env:PATH = "C:\utils\vircon32\DevTools;$env:PATH"

$root = "C:\github\Playdate_Api_Vircon32"
$releaseDir = Join-Path $root "release"
if (-not (Test-Path $releaseDir)) { New-Item -ItemType Directory -Path $releaseDir | Out-Null }

$games = Get-ChildItem -Path (Join-Path $root "games") -Directory | Sort-Object Name

$results = @()

foreach ($g in $games) {
    $name = $g.Name
    $makeBat = Join-Path $g.FullName "Make.bat"
    Write-Host "`n=====================================================" -ForegroundColor Cyan
    Write-Host " Building: $name" -ForegroundColor Cyan
    Write-Host "=====================================================" -ForegroundColor Cyan

    if (-not (Test-Path $makeBat)) {
        Write-Host "SKIP (no Make.bat): $name" -ForegroundColor Yellow
        $results += [PSCustomObject]@{ Game = $name; Status = "NO_MAKE_BAT" }
        continue
    }

    Push-Location $g.FullName
    & cmd /c "`"$makeBat`"" 2>&1 | Tee-Object -Variable buildOutput | Out-Host
    $exitCode = $LASTEXITCODE
    Pop-Location

    if ($exitCode -ne 0) {
        Write-Host "BUILD FAILED: $name (exit $exitCode)" -ForegroundColor Red
        $results += [PSCustomObject]@{ Game = $name; Status = "BUILD_FAILED" }
        continue
    }

    $v32files = Get-ChildItem -Path (Join-Path $g.FullName "bin") -Filter "*.v32" -ErrorAction SilentlyContinue
    if (-not $v32files -or $v32files.Count -eq 0) {
        Write-Host "BUILD SUCCEEDED but no .v32 found in bin\: $name" -ForegroundColor Red
        $results += [PSCustomObject]@{ Game = $name; Status = "NO_V32_OUTPUT" }
        continue
    }

    foreach ($f in $v32files) {
        Copy-Item -Path $f.FullName -Destination $releaseDir -Force
        Write-Host "Copied $($f.Name) -> release\" -ForegroundColor Green
    }
    $results += [PSCustomObject]@{ Game = $name; Status = "OK" }
}

Write-Host "`n`n===================== SUMMARY =====================" -ForegroundColor Cyan
$results | Format-Table -AutoSize
$failCount = ($results | Where-Object { $_.Status -ne "OK" }).Count
Write-Host "Total: $($results.Count)  Failed/Issues: $failCount" -ForegroundColor $(if ($failCount -eq 0) { "Green" } else { "Red" })
