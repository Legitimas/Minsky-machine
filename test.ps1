
param(
    [switch]$Record
)

$ProjectDir = $PSScriptRoot
$TestDir = Join-Path $ProjectDir "CP4dlojdarqi7NvT8w=="
$TestFile = Join-Path $TestDir "TEST.qn"

$ExpectedOutput = Join-Path $TestDir "expected.txt"
$ActualOutput = Join-Path $TestDir "actual.txt"

Push-Location $ProjectDir

try {
    g++ -std=c++17 -static -s -Os compiler.cpp -o compile
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    gcc -s -static -Os machine.c -o run
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    ./compile $TestFile
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    ./run "CP4dlojdarqi7NvT8w==/TEST/" > $ActualOutput
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    if ($Record) {
        Copy-Item $ActualOutput $ExpectedOutput -Force
        Write-Host "Expected output recorded."
        exit 0
    }

    if (!(Test-Path $ExpectedOutput)) {
        Write-Host "No expected output found. Run with -Record first."
        exit 1
    }

    fc.exe /b $ExpectedOutput $ActualOutput

    if ($LASTEXITCODE -ne 0) {
        Write-Host "TEST FAILED"
        exit 1
    }

    Write-Host "TEST PASSED"
}
finally {
    Pop-Location
}