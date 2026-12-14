# Compile each executable directly with a C++17 compiler, then run the tests.
param([string]$Compiler = "g++")
$ErrorActionPreference = "Stop"
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    $flags = @("-std=c++17", "-Wall", "-Wextra", "-Wpedantic", "-Iinclude")
    $sources = @(Get-ChildItem src -Filter *.cpp |
        Where-Object { $_.Name -ne "main.cpp" } |
        ForEach-Object { $_.FullName })
    New-Item -ItemType Directory -Force build | Out-Null

    Write-Host "Building account demo with $Compiler"
    & $Compiler @flags @sources examples/accounts_demo.cpp -o build/finance_accounts_demo.exe
    if ($LASTEXITCODE -ne 0) { throw "Account demo compilation failed." }

    if (Test-Path src/main.cpp) {
        Write-Host "Building terminal application"
        & $Compiler @flags @sources src/main.cpp -o build/student_finance.exe
        if ($LASTEXITCODE -ne 0) { throw "Application compilation failed." }
    } else {
        Write-Host "Terminal application is not available yet (src/main.cpp is absent)."
    }

    foreach ($test in Get-ChildItem tests -Filter *Tests.cpp) {
        Write-Host "Building and running $($test.BaseName)"
        $outputPath = Join-Path build ($test.BaseName + ".exe")
        & $Compiler @flags @sources $test.FullName -o $outputPath
        if ($LASTEXITCODE -ne 0) { throw "Compilation failed: $($test.Name)" }
        & (Join-Path (Get-Location).Path $outputPath)
        if ($LASTEXITCODE -ne 0) { throw "Tests failed: $($test.Name)" }
    }
} finally {
    Pop-Location
}
