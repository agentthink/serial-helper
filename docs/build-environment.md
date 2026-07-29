# Build Environment

This project targets Windows desktop builds with Qt and CMake.

## Required Toolchain

| Tool | Required version | Notes |
|---|---:|---|
| CMake | 3.28+ | Required for configure, build, test, and package scripts. |
| Qt | 6.11.0 preferred; Qt 5.15+ supported only when no partial Qt 6 kit is selected | Must include Widgets, SerialPort, and Qml modules. |
| Compiler | MSVC 2022 x64 preferred; MinGW 13.1 x64 supported when Qt was built for MinGW | The compiler ABI must match the installed Qt package. |
| Test runner | GoogleTest + CTest | CMake uses GoogleTest by default for MSVC builds and falls back to assert-based CTest executables otherwise. Set `COM_ASSISTANT_ENABLE_GTEST=ON` to force GoogleTest. |
| Deployer | windeployqt | Used by `scripts/package.ps1`. |
| Installer | Inno Setup or NSIS | Optional, used to compile `packaging/ComAssistant.iss` or `packaging/ComAssistant.nsi`. |

## Verified Commands

```powershell
.\scripts\build.ps1 -Generator "Visual Studio 17 2022" -Architecture x64 -BuildDir build/msvc -Configuration Release
```

For a MinGW Qt kit built with the same MinGW compiler:

```powershell
.\scripts\build.ps1 -Generator Ninja -BuildDir build/mingw -Configuration Release -PrefixPath C:\Qt\6.5.3\mingw_64 -CCompiler C:\Qt\Tools\mingw1120_64\bin\gcc.exe -CxxCompiler C:\Qt\Tools\mingw1120_64\bin\g++.exe
```

When the project path contains Chinese characters, prefer an ASCII-only build directory because Qt 6.11 `moc` can fail to create generated files under non-ASCII build paths:

```powershell
.\scripts\build.ps1 -Generator Ninja -BuildDir E:\tmp\comassistant-build -Configuration Release -PrefixPath E:\qt\6.11.0\mingw_64 -CxxCompiler E:\qt\Tools\mingw1310_64\bin\g++.exe
```

Equivalent MSVC manual flow:

```powershell
cmake -S . -B build/msvc -G "Visual Studio 17 2022" -A x64
cmake --build build/msvc --config Release
ctest --test-dir build/msvc -C Release --output-on-failure
```

MSVC preflight:

```powershell
.\scripts\check-msvc.ps1 -QtPrefix E:\qt\6.11.0\msvc2022_64
.\scripts\check-msvc.ps1 -QtPrefix E:\qt\6.11.0\msvc2022_64 -ConfigureProbe
```

Release verification after build and package:

```powershell
.\scripts\verify-release.ps1 -BuildDir E:\tmp\comassistant-script-build -PackageDir dist\ComAssistant
```

Use strict external gating when installer compilers and loopback ports are expected to be available:

```powershell
$env:COM_ASSISTANT_LOOPBACK_RX = "CNCA0"
$env:COM_ASSISTANT_LOOPBACK_TX = "CNCB0"
.\scripts\verify-release.ps1 -BuildDir E:\tmp\comassistant-script-build -PackageDir dist\ComAssistant -RequireExternal
```

`verify-release.ps1` runs CTest, checks required portable-package files, runs `ComAssistant.exe --smoke-test`, validates the Inno Setup and NSIS template structure, detects Inno Setup/NSIS compilers, and checks the serial-loopback environment variables.

To run only the real serial loopback gate:

```powershell
$env:COM_ASSISTANT_LOOPBACK_RX = "CNCA0"
$env:COM_ASSISTANT_LOOPBACK_TX = "CNCB0"
.\scripts\run-loopback-test.ps1 -BuildDir E:\tmp\comassistant-script-build
```

`run-loopback-test.ps1` fails when the loopback environment variables are missing, so it should be used as the authoritative hardware-transfer check.

## Packaging

```powershell
.\scripts\package.ps1 -BuildDir build/msvc -Configuration Release -OutDir dist/ComAssistant -Installer Auto
```

`package.ps1` expects a successfully built executable first and accepts either relative or absolute `-BuildDir` values. It creates the portable package, runs `windeployqt`, and compiles an installer automatically when Inno Setup (`iscc`) or NSIS (`makensis`) is available.

## Local Environment Notes

The current machine can complete a MinGW release build after installing/building the missing Qt Serial Port module into the Qt 6.11 MinGW kit:

- `cmake` and `ninja` are now available from the Anaconda environment.
- The Qt MSVC kit `E:\qt\6.11.0\msvc2022_64` is installed, but this machine has no `cl.exe` on `PATH`, no `vswhere.exe`, and `cmake -G "Visual Studio 17 2022"` reports `could not find any instance of Visual Studio`.
- GitHub Actions uses Qt 6.10.3 with MSVC 2022 because the aqt mirror currently lists Qt 6.11.x but cannot download its `Updates.xml`.
- `E:\qt\6.11.0\mingw_64` and `E:\qt\6.11.0\msvc2022_64` are installed. The Qt Serial Port development module was missing from the MinGW kit, so it was built from `E:\qt\6.11.0\Src\qtserialport` in `E:\tmp\qtserialport-build` and installed into `E:\qt\6.11.0\mingw_64`.
- Building under the Chinese project path can break Qt 6.11 `moc`; `E:\tmp\comassistant-build` is the verified ASCII build directory.
- The detected MinGW compiler does not match the available Anaconda Qt 5 binaries, so configuring without the Qt 6.11 prefix can compile objects but fails at link time with Qt import unresolved symbols.
- `windeployqt` from the Qt 6.11 MinGW kit created the portable package under `dist\ComAssistant`; it emitted a warning about missing `dxcompiler.dll` and `dxil.dll`.
- NSIS `makensis` is available at `E:\tmp\msys2-nsis\mingw32\bin\makensis.exe`; Inno Setup `iscc` is not installed.
- `scripts\verify-release.ps1` passes the local CTest/package/smoke/template gates, detects the NSIS installer artifact, and reports the loopback gate as passed when `COM_ASSISTANT_LOOPBACK_RX=CNCA0` and `COM_ASSISTANT_LOOPBACK_TX=CNCB0` are set.
- `scripts\run-loopback-test.ps1` reports `LOOPBACK_STATUS=ok` with the local com0com pair `CNCA0`/`CNCB0`.
- MinGW cannot use the installed Anaconda MSVC GoogleTest libraries, so the current MinGW build uses assert-based fallback test executables.

Mixing MSVC Qt libraries with MinGW, or Anaconda Qt libraries with an unrelated MinGW toolchain, is not a valid build configuration.
