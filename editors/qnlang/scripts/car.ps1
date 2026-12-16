param([string]$File)

$Compiler = if (Test-Path ".\compile.exe") { ".\compile.exe" } else { "$PSScriptRoot\compile.exe" }
$Runner   = if (Test-Path ".\run.exe")     { ".\run.exe" }     else { "$PSScriptRoot\run.exe" }

$Directory = [System.IO.Path]::GetFileNameWithoutExtension($File) + ".minsky"

try {
    & $Compiler $File
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }

    & $Runner "$Directory/"
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}
finally {
    if (Test-Path $Directory) {
        Remove-Item -Path $Directory -Recurse -Force
    }
}