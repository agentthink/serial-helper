# ComAssistant Architecture

## Implemented

- CMake + Qt Widgets + QSerialPort project skeleton.
- Dark and light QSS resources.
- Main window, status bar, serial settings, receive view, send view, quick send area.
- Per-session serial object running QSerialPort in a worker QThread.
- `readyRead` coalescing with a 50 ms delay before draining the buffer.
- HEX and ASCII send/receive conversion with focused unit tests.
- JSON eager-save configuration via QSaveFile.
- Send history limited to the latest 50 entries.
- Editable quick-send buttons with Ctrl+1..9 shortcuts and JSON persistence.
- Daily data logging with 50 MB file rotation.
- Receive view trims long logs and switches to a per-second summary at very high frame rates.
- Memory watchdog checks private bytes every 30s and compacts receive buffers above 1 GB.
- Status bar shows total RX/TX bytes and current KB/s rates.
- Multi-session tabs; each session owns an independent serial port object.
- Tabs are movable and can be detached into independent windows by double-clicking.
- Protocol parsing panel with header/tail framing and CRC8/CRC16/CRC32 validation.
- Waveform view with 1-16 channels, UINT8/UINT16/UINT32/INT8/INT16/INT32/FLOAT parsing,
  little/big endian switching, auto Y scaling, wheel zoom, mouse panning, and five parser presets.
- Automatic reconnect after QSerialPort ResourceError, with 1s to 30s exponential backoff.
- QJSEngine script panel with serial, logger, timer, sys, plot and console APIs running inside a dedicated script QThread.
- Script APIs are explicit QObject wrappers only; no QFile, QProcess, QTcpSocket or QSettings API is exposed to JavaScript.
- Portable packaging script based on windeployqt.
- Inno Setup and NSIS installer templates.

## Still Pending

- Full build/package verification on a machine with CMake and an installer compiler.
