param(
    [string]$BuildDir = "build/msvc",
    [string]$Configuration = "Release",
    [string]$OutDir = "dist/ComAssistant",
    [ValidateSet("Auto", "None", "Inno", "NSIS")]
    [string]$Installer = "Auto"
)

$ErrorActionPreference = "Stop"

$projectRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$buildPath = if ([System.IO.Path]::IsPathRooted($BuildDir)) {
    $BuildDir
} else {
    Join-Path $projectRoot $BuildDir
}
$outPath = Join-Path $projectRoot $OutDir
$exePath = Join-Path $buildPath "$Configuration/ComAssistant.exe"

if (!(Test-Path -LiteralPath $exePath)) {
    $exePath = Join-Path $buildPath "ComAssistant.exe"
}

if (!(Test-Path -LiteralPath $exePath)) {
    throw "ComAssistant.exe was not found. Build the project before packaging."
}

if (Test-Path -LiteralPath $outPath) {
    Remove-Item -LiteralPath $outPath -Recurse -Force
}

New-Item -ItemType Directory -Force -Path $outPath | Out-Null
Copy-Item -LiteralPath $exePath -Destination $outPath

$scriptSource = Join-Path $projectRoot "scripts"
$scriptTarget = Join-Path $outPath "scripts"
if (Test-Path -LiteralPath $scriptSource) {
    New-Item -ItemType Directory -Force -Path $scriptTarget | Out-Null
    Copy-Item -LiteralPath (Join-Path $scriptSource "example.js") -Destination $scriptTarget
}

$deployTool = Get-Command windeployqt.exe -ErrorAction Stop
& $deployTool.Source --release --compiler-runtime (Join-Path $outPath "ComAssistant.exe")

$readmeSource = Join-Path $projectRoot "packaging/README-portable.txt"
Copy-Item -LiteralPath $readmeSource -Destination (Join-Path $outPath "README.txt")

$manifestFiles = @(
    "ComAssistant.exe",
    "Qt6Core.dll",
    "Qt6Widgets.dll",
    "Qt6Qml.dll",
    "Qt6SerialPort.dll",
    "scripts\example.js",
    "README.txt"
)
$manifestEntries = @()
foreach ($file in $manifestFiles) {
    $path = Join-Path $outPath $file
    if (Test-Path -LiteralPath $path) {
        $item = Get-Item -LiteralPath $path
        $hash = Get-FileHash -LiteralPath $path -Algorithm SHA256
        $manifestEntries += [PSCustomObject]@{
            path = $file.Replace('\', '/')
            bytes = $item.Length
            sha256 = $hash.Hash
        }
    }
}
$manifest = [PSCustomObject]@{
    name = "ComAssistant"
    createdUtc = [DateTime]::UtcNow.ToString("o")
    buildDir = $buildPath
    files = $manifestEntries
}
$manifest | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $outPath "manifest.json") -Encoding UTF8
Write-Output "Package created: $outPath"

function Invoke-InnoSetup {
    $tool = Get-Command iscc.exe -ErrorAction SilentlyContinue
    if ($null -eq $tool) {
        $tool = Get-Command iscc -ErrorAction SilentlyContinue
    }
    if ($null -eq $tool) {
        return $false
    }

    & $tool.Source (Join-Path $projectRoot "packaging/ComAssistant.iss")
    Write-Output "Inno Setup installer created under dist."
    return $true
}

function Invoke-Nsis {
    $tool = Get-Command makensis.exe -ErrorAction SilentlyContinue
    if ($null -eq $tool) {
        $tool = Get-Command makensis -ErrorAction SilentlyContinue
    }
    if ($null -eq $tool) {
        return $false
    }

    & $tool.Source (Join-Path $projectRoot "packaging/ComAssistant.nsi")
    Write-Output "NSIS installer created under dist."
    return $true
}

switch ($Installer) {
    "None" {
        Write-Output "Installer build skipped."
    }
    "Inno" {
        if (!(Invoke-InnoSetup)) {
            throw "Inno Setup compiler is not available on PATH."
        }
    }
    "NSIS" {
        if (!(Invoke-Nsis)) {
            throw "NSIS compiler is not available on PATH."
        }
    }
    "Auto" {
        if (!(Invoke-InnoSetup) -and !(Invoke-Nsis)) {
            Write-Output "Installer build skipped: iscc and makensis were not found on PATH."
        }
    }
}
