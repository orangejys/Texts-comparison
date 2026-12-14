param(
    [string]$Compiler = "g++",
    [switch]$Release
)

$ErrorActionPreference = "Stop"
$projectRoot = $PSScriptRoot

if (
    $Compiler -eq "g++" -and
    -not (Get-Command g++ -ErrorAction SilentlyContinue)
) {
    if (Test-Path "D:\mingw64\bin\g++.exe") {
        $Compiler = "D:\mingw64\bin\g++.exe"
    }
    else {
        throw 'g++ was not found. Specify its path with -Compiler.'
    }
}

$binDirectory = Join-Path $projectRoot "bin"

New-Item -ItemType Directory -Force -Path $binDirectory |
    Out-Null

$compilerFlags = @(
    "-std=c++17",
    "-Wall",
    "-Wextra",
    "-Wpedantic",
    "-pthread",
    "-I",
    (Join-Path $projectRoot "src")
)

if ($Release) {
    $compilerFlags += "-O2"
}
else {
    $compilerFlags += @("-O0", "-g")
}

$sourceFiles = @(
    "Logger.cpp",
    "FileReader.cpp",
    "TextProcessor.cpp",
    "Similarity.cpp",
    "SequentialComparator.cpp",
    "ParallelComparator.cpp",
    "DocumentGenerator.cpp"
) | ForEach-Object {
    Join-Path $projectRoot "src\$_"
}

$applicationPath = Join-Path $binDirectory "Texts_comparison.exe"

Write-Host "Building application..."

& $Compiler `
    @compilerFlags `
    @sourceFiles `
    (Join-Path $projectRoot "src\main.cpp") `
    -o $applicationPath

if ($LASTEXITCODE -ne 0) {
    throw "Application build failed."
}

Write-Host "Build completed."
Write-Host "Run: .\bin\Texts_comparison.exe"