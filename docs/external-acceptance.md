# External Acceptance Checklist

This checklist covers the remaining AGENTS.md evidence that cannot be proven on a machine without serial-loopback ports, installer compilers, MSVC tools, or a human UI pass.

## Current Evidence

- `COM_ASSISTANT_LOOPBACK_RX=CNCA0` and `COM_ASSISTANT_LOOPBACK_TX=CNCB0` were verified on this machine; `scripts\run-loopback-test.ps1 -BuildDir E:\tmp\comassistant-script-build` reports `LOOPBACK_STATUS=ok`.
- NSIS `makensis` is available at `E:\tmp\msys2-nsis\mingw32\bin\makensis.exe`; `dist\ComAssistantSetup.exe` was compiled from the portable package.
- `scripts\verify-release.ps1 -BuildDir E:\tmp\comassistant-script-build -PackageDir dist\ComAssistant` reports `VERIFY_STATUS=ok`, `INSTALLER_TOOL_STATUS=found`, `INSTALLER_ARTIFACT_STATUS=ok`, `LOOPBACK_TEST_STATUS=ok`, and `PACKAGED_SMOKE_STATUS=ok` when the loopback environment variables above are set.
- MSVC 2022 local build evidence is still missing: `cl.exe` is not on `PATH`, and CMake cannot find a `Visual Studio 17 2022` instance.

## 1. Real Serial Loopback

Purpose: prove the Phase 1 requirement that a paired serial link transfers 100 bytes without corruption.

Prerequisites:

- A paired virtual or physical serial link, for example com0com `CNCA0` to `CNCB0`.
- A completed build directory, for example `E:\tmp\comassistant-script-build`.

Command:

```powershell
$env:COM_ASSISTANT_LOOPBACK_RX = "CNCA0"
$env:COM_ASSISTANT_LOOPBACK_TX = "CNCB0"
.\scripts\run-loopback-test.ps1 -BuildDir E:\tmp\comassistant-script-build
```

Passing evidence:

- The script prints `LOOPBACK_STATUS=ok`.
- The underlying `test_serial_loopback` CTest case passes.

Failure evidence:

- `LOOPBACK_STATUS=missing-env` means the ports were not configured.
- Any non-zero exit code means the hardware-transfer gate is not accepted.

## 2. Release Verifier With External Gates

Purpose: prove local gates plus external installer and loopback readiness in one command.

Command:

```powershell
$env:COM_ASSISTANT_LOOPBACK_RX = "CNCA0"
$env:COM_ASSISTANT_LOOPBACK_TX = "CNCB0"
.\scripts\verify-release.ps1 -BuildDir E:\tmp\comassistant-script-build -PackageDir dist\ComAssistant -RequireExternal
```

Passing evidence:

- `VERIFY_STATUS=ok`
- `INSTALLER_TOOL_STATUS=found`
- `INSTALLER_ARTIFACT_STATUS=ok`
- `LOOPBACK_ENV_STATUS=configured`
- `LOOPBACK_TEST_STATUS=ok`
- `PACKAGED_SMOKE_STATUS=ok`

## 3. Installer Compilation

Purpose: prove the NSIS/Inno Setup templates produce an installable package.

Prerequisites:

- Either Inno Setup `iscc` or NSIS `makensis` on `PATH`.
- A refreshed portable package at `dist\ComAssistant`.

Commands:

```powershell
.\scripts\package.ps1 -BuildDir E:\tmp\comassistant-script-build -Configuration Release -OutDir dist\ComAssistant -Installer Auto
```

or force a specific compiler:

```powershell
.\scripts\package.ps1 -BuildDir E:\tmp\comassistant-script-build -Configuration Release -OutDir dist\ComAssistant -Installer Inno
.\scripts\package.ps1 -BuildDir E:\tmp\comassistant-script-build -Configuration Release -OutDir dist\ComAssistant -Installer NSIS
```

Passing evidence:

- Inno: `dist\ComAssistantSetup.exe` exists.
- NSIS: `dist\ComAssistantSetup.exe` exists.
- Installing on a clean Windows user profile launches `ComAssistant.exe` successfully.
- Uninstall removes the installed files and Start Menu shortcut.

## 4. MSVC Build

Purpose: prove the primary AGENTS.md compiler target.

Prerequisites:

- Visual Studio 2022 C++ x64 tools installed.
- Qt 6.11.0 MSVC kit with Widgets, SerialPort, and Qml modules.

Commands:

```powershell
.\scripts\check-msvc.ps1 -QtPrefix E:\qt\6.11.0\msvc2022_64 -ConfigureProbe
.\scripts\build.ps1 -Generator "Visual Studio 17 2022" -Architecture x64 -BuildDir build\msvc -Configuration Release -PrefixPath E:\qt\6.11.0\msvc2022_64
```

Passing evidence:

- `check-msvc.ps1` reports the Qt kit and compiler are usable.
- `MSVC_TOOLCHAIN_STATUS=ok`
- `MSVC_QT_KIT_STATUS=ok`
- `MSVC_CONFIGURE_STATUS=ok`
- CMake configure succeeds with the Visual Studio 17 2022 generator.
- Build succeeds.
- CTest passes all available tests.

## 5. Manual Packaged UI Pass

Purpose: supplement the automated packaged `--smoke-test` with human interaction coverage.

Start command:

```powershell
.\dist\ComAssistant\ComAssistant.exe
```

Steps and passing evidence:

- Launch: the main window opens with dark theme, minimum 800x600 behavior, toolbar, status bar, and one session tab.
- Serial settings: port, baud rate, data bits, stop bits, parity, and flow control controls are visible and can be changed without layout overlap.
- Send/receive offline behavior: Send is disabled while the port is closed; after opening a loopback port, sending `Hello` displays matching RX/TX data.
- HEX/ASCII: `Ctrl+H` toggles display mode; `Hello` becomes `48 65 6C 6C 6F` in HEX mode.
- Timestamp: `Ctrl+T` toggles timestamp visibility without losing receive history.
- Save: `Ctrl+S` can save receive content as `.txt`; `.hex` export contains HEX bytes.
- Quick send: `Ctrl+1` through `Ctrl+9` trigger the visible quick-send slots.
- Timed send: 50 ms and 60000 ms are accepted bounds; timed send can start and stop without freezing the UI.
- Protocol: valid and invalid protocol frames populate Valid, Errors, and Raw panes.
- Waveform: sample bytes produce visible curve data; wheel zoom and mouse drag pan the view.
- Macro: `Load Example`, `Run`, and `Stop` work; invalid script syntax reports an error instead of closing the app.
- Multi-session: at least four session tabs can be created; tabs can be reordered, closed, and detached by double-click.
- Reconnect: unplugging an open serial device shows disconnected state, disables sending, and reconnects automatically when the device returns.
- Packaging: closing and reopening the packaged app preserves window geometry and serial settings in `ComAssistant.json`.

Failing evidence:

- Any crash, freeze, modal error loop, missing tooltip, overlapping text, broken shortcut, or corrupted saved file blocks acceptance.
