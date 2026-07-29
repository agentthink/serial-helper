param(
    [string]$QtPrefix = "E:\qt\6.11.0\msvc2022_64",
    [string]$ProbeDir = "E:\tmp\comassistant-msvc-probe",
    [switch]$ConfigureProbe
)

$ErrorActionPreference = "Stop"

$projectRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"

if (Test-Path -LiteralPath $vswhere) {
    $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if ($LASTEXITCODE -ne 0 -or [string]::IsNullOrWhiteSpace($vsPath)) {
        Write-Output "MSVC_STATUS=missing-vc-tools"
    } else {
        Write-Output "MSVC_STATUS=vs-found"
        Write-Output "VS_PATH=$vsPath"
    }
} else {
    Write-Output "MSVC_STATUS=vswhere-missing"
}

$cl = Get-Command cl.exe -ErrorAction SilentlyContinue
if ($null -eq $cl) {
    Write-Output "CL_STATUS=missing"
} else {
    Write-Output "CL_STATUS=found"
    Write-Output "CL_PATH=$($cl.Source)"
}

if (Test-Path -LiteralPath (Join-Path $QtPrefix "lib\cmake\Qt6\Qt6Config.cmake")) {
    Write-Output "QT_MSVC_KIT=found"
    Write-Output "QT_PREFIX=$QtPrefix"
} else {
    Write-Output "QT_MSVC_KIT=missing"
    Write-Output "QT_PREFIX=$QtPrefix"
}

if ($ConfigureProbe) {
    cmake -S $projectRoot -B $ProbeDir -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=$QtPrefix
    if ($LASTEXITCODE -eq 0) {
        Write-Output "CMAKE_VS_GENERATOR=ok"
    } else {
        Write-Output "CMAKE_VS_GENERATOR=failed"
        exit $LASTEXITCODE
    }
}
