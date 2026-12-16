param([string]$File)

$Directory = [System.IO.Path]::GetFileNameWithoutExtension($File) + ".minsky"

try {
    ./compile $File
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }

    ./run "$Directory/"
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}
finally {
    if (Test-Path $Directory) {
        Remove-Item -Path $Directory -Recurse -Force
    }
}