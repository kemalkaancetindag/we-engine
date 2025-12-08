$buildDir = "build"
$cacheFile = Join-Path $buildDir "CMakeCache.txt"

if (-not (Test-Path $cacheFile)) {
    if (-not (Test-Path $buildDir)) {
        mkdir $buildDir | Out-Null
    }
    Push-Location $buildDir
    cmake -DCMAKE_POLICY_VERSION_MINIMUM="3.5" ..
    Pop-Location
}

cmake --build $buildDir

if ($LASTEXITCODE -eq 0) {
    Write-Host "=== Build OK, running editor ==="
    & ".\build\editor\Debug\we_engine_editor.exe"
} else {
    Write-Host "=== Build FAILED ==="
}
