param(
    [string]$Generator = "Visual Studio 17 2022",
    [string]$Architecture = "x64",
    [string]$BuildDir = "build/msvc",
    [string]$Configuration = "Release",
    [string]$PrefixPath = "",
    [string]$CCompiler = "",
    [string]$CxxCompiler = ""
)

$ErrorActionPreference = "Stop"

function Invoke-Native {
    param(
        [Parameter(Mandatory = $true)]
        [string]$FilePath,
        [Parameter(ValueFromRemainingArguments = $true)]
        [string[]]$Arguments
    )

    & $FilePath @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$FilePath exited with code $LASTEXITCODE."
    }
}

if (!(Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw "cmake was not found on PATH."
}

$projectRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$buildPath = if ([System.IO.Path]::IsPathRooted($BuildDir)) {
    $BuildDir
} else {
    Join-Path $projectRoot $BuildDir
}

$configureArgs = @("-S", $projectRoot, "-B", $buildPath, "-G", $Generator)
if ($Generator -like "Visual Studio*") {
    $configureArgs += @("-A", $Architecture)
}
if (![string]::IsNullOrWhiteSpace($PrefixPath)) {
    $configureArgs += "-DCMAKE_PREFIX_PATH=$PrefixPath"
}
if (![string]::IsNullOrWhiteSpace($CCompiler)) {
    $configureArgs += "-DCMAKE_C_COMPILER=$CCompiler"
}
if (![string]::IsNullOrWhiteSpace($CxxCompiler)) {
    $configureArgs += "-DCMAKE_CXX_COMPILER=$CxxCompiler"
}
if ($Generator -notlike "Visual Studio*") {
    $configureArgs += "-DCMAKE_BUILD_TYPE=$Configuration"
}

Invoke-Native cmake @configureArgs
Invoke-Native cmake --build $buildPath --config $Configuration
Invoke-Native ctest --test-dir $buildPath -C $Configuration --output-on-failure
