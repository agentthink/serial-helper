param(
    [string]$BuildDir = "E:\tmp\comassistant-script-build",
    [int]$TimeoutSeconds = 30
)

$ErrorActionPreference = "Stop"
$projectRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$buildPath = if ([System.IO.Path]::IsPathRooted($BuildDir)) {
    $BuildDir
} else {
    Join-Path $projectRoot $BuildDir
}

$rxPort = [Environment]::GetEnvironmentVariable("COM_ASSISTANT_LOOPBACK_RX")
$txPort = [Environment]::GetEnvironmentVariable("COM_ASSISTANT_LOOPBACK_TX")
if ([string]::IsNullOrWhiteSpace($rxPort) -or [string]::IsNullOrWhiteSpace($txPort)) {
    Write-Output "LOOPBACK_STATUS=missing-env"
    Write-Output "Set COM_ASSISTANT_LOOPBACK_RX and COM_ASSISTANT_LOOPBACK_TX to a paired virtual or physical serial link."
    exit 2
}

if (!(Test-Path -LiteralPath $buildPath)) {
    Write-Output "LOOPBACK_STATUS=missing-build-dir path=$buildPath"
    exit 1
}

$ctest = Get-Command ctest.exe -ErrorAction SilentlyContinue
if ($null -eq $ctest) {
    $ctest = Get-Command ctest -ErrorAction SilentlyContinue
}
if ($null -eq $ctest) {
    Write-Output "LOOPBACK_STATUS=missing-ctest"
    exit 1
}

Write-Output "LOOPBACK_STATUS=running rx=$rxPort tx=$txPort"
& $ctest.Source --test-dir $buildPath -R "^test_serial_loopback$" --output-on-failure --timeout $TimeoutSeconds
if ($LASTEXITCODE -ne 0) {
    Write-Output "LOOPBACK_STATUS=failed exit=$LASTEXITCODE"
    exit $LASTEXITCODE
}

Write-Output "LOOPBACK_STATUS=ok"
