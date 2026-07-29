# Packaging

## Build

```powershell
scripts/build.ps1
```

or:

```powershell
cmake --preset msvc-release
cmake --build --preset msvc-release
ctest --preset msvc-release
```

## Portable package

```powershell
powershell -ExecutionPolicy Bypass -File scripts/package.ps1 -BuildDir build/msvc -Configuration Release -Installer Auto
```

The script copies `ComAssistant.exe` and `scripts/example.js`, runs `windeployqt`,
writes `manifest.json` with SHA256 hashes for the required package files, writes
the portable package to `dist/ComAssistant`, and compiles an installer when Inno
Setup or NSIS is available.

To verify the portable package after packaging:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/verify-release.ps1 -BuildDir E:\tmp\comassistant-script-build -PackageDir dist/ComAssistant
```

The verifier checks required deployed files, verifies `manifest.json`, runs `ComAssistant.exe --smoke-test`, and validates the Inno Setup/NSIS templates before checking whether compiler tools are installed.

## Installer

The portable directory is the input for NSIS or Inno Setup. To force a specific installer:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/package.ps1 -Installer Inno
```

or:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/package.ps1 -Installer NSIS
```

Both templates expect `dist/ComAssistant` to already exist. To compile templates manually:

```powershell
iscc packaging/ComAssistant.iss
makensis packaging/ComAssistant.nsi
```
