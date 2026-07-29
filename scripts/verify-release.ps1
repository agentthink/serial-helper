param(
    [string]$BuildDir = "E:\tmp\comassistant-script-build",
    [string]$PackageDir = "dist/ComAssistant",
    [string]$MsvcQtPrefix = "E:\qt\6.11.0\msvc2022_64",
    [switch]$RequireExternal
)

$ErrorActionPreference = "Stop"
$projectRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$buildPath = if ([System.IO.Path]::IsPathRooted($BuildDir)) {
    $BuildDir
} else {
    Join-Path $projectRoot $BuildDir
}
$packagePath = if ([System.IO.Path]::IsPathRooted($PackageDir)) {
    $PackageDir
} else {
    Join-Path $projectRoot $PackageDir
}

$failures = New-Object System.Collections.Generic.List[string]
$externalMissing = New-Object System.Collections.Generic.List[string]

function Write-Status {
    param(
        [string]$Name,
        [string]$Status,
        [string]$Detail = ""
    )
    if ([string]::IsNullOrWhiteSpace($Detail)) {
        Write-Output "$Name=$Status"
    } else {
        Write-Output "$Name=$Status $Detail"
    }
}

function Add-Failure {
    param([string]$Message)
    $failures.Add($Message) | Out-Null
}

function Add-ExternalMissing {
    param([string]$Message)
    $externalMissing.Add($Message) | Out-Null
}

function Test-ContentPattern {
    param(
        [string]$Content,
        [string]$Pattern,
        [string]$FailureMessage
    )
    if ($Content -notmatch $Pattern) {
        Add-Failure $FailureMessage
        return $false
    }
    return $true
}

function Test-SourcePatternAbsent {
    param(
        [string]$Name,
        [string]$Pattern,
        [string]$FailureMessage
    )

    $matches = Get-ChildItem -LiteralPath (Join-Path $projectRoot "src") -Recurse -File -Include *.cpp,*.h |
        Select-String -Pattern $Pattern
    if ($null -eq $matches) {
        Write-Status $Name "ok"
        return
    }

    Write-Status $Name "failed"
    foreach ($match in $matches) {
        Write-Output "$Name`_MATCH=$($match.Path):$($match.LineNumber):$($match.Line.Trim())"
    }
    Add-Failure $FailureMessage
}

function Get-SourceFiles {
    Get-ChildItem -LiteralPath (Join-Path $projectRoot "src") -Recurse -File |
        Where-Object { $_.Extension -in @(".cpp", ".h") }
}

function Get-HeaderFiles {
    Get-ChildItem -LiteralPath (Join-Path $projectRoot "src") -Recurse -File |
        Where-Object { $_.Extension -eq ".h" }
}

function Test-HeaderPragmaOnce {
    $missing = @(Get-HeaderFiles | Where-Object {
        $firstLine = Get-Content -LiteralPath $_.FullName -TotalCount 1
        $firstLine -ne "#pragma once"
    })

    if ($missing.Count -eq 0) {
        Write-Status "HEADER_PRAGMA_ONCE_STATUS" "ok"
        return
    }

    Write-Status "HEADER_PRAGMA_ONCE_STATUS" "failed"
    foreach ($file in $missing) {
        Write-Output "HEADER_PRAGMA_ONCE_MATCH=$($file.FullName)"
    }
    Add-Failure "headers must start with #pragma once"
}

function Test-HeaderUsingNamespace {
    $matches = Get-HeaderFiles | Select-String -Pattern '^\s*using\s+namespace\b'
    if ($null -eq $matches) {
        Write-Status "HEADER_USING_NAMESPACE_STATUS" "ok"
        return
    }

    Write-Status "HEADER_USING_NAMESPACE_STATUS" "failed"
    foreach ($match in $matches) {
        Write-Output "HEADER_USING_NAMESPACE_MATCH=$($match.Path):$($match.LineNumber):$($match.Line.Trim())"
    }
    Add-Failure "headers must not contain using namespace"
}

function Test-CMakeSourceManifest {
    $cmakePath = Join-Path $projectRoot "CMakeLists.txt"
    if (!(Test-Path -LiteralPath $cmakePath)) {
        Write-Status "CMAKE_SOURCE_MANIFEST_STATUS" "missing-cmake"
        Add-Failure "root CMakeLists.txt is missing"
        return
    }

    $cmakeText = Get-Content -LiteralPath $cmakePath -Raw
    $rootPrefix = $projectRoot.Path.TrimEnd('\') + '\'
    $missing = @(Get-SourceFiles | Where-Object {
        $relative = $_.FullName.Substring($rootPrefix.Length).Replace('\', '/')
        $cmakeText -notmatch [regex]::Escape($relative)
    })

    if ($missing.Count -eq 0) {
        Write-Status "CMAKE_SOURCE_MANIFEST_STATUS" "ok"
        return
    }

    Write-Status "CMAKE_SOURCE_MANIFEST_STATUS" "failed"
    foreach ($file in $missing) {
        Write-Output "CMAKE_SOURCE_MANIFEST_MATCH=$($file.FullName)"
    }
    Add-Failure "source files are missing from root CMakeLists.txt"
}

function Test-CMakeProjectConfig {
    $cmakePath = Join-Path $projectRoot "CMakeLists.txt"
    if (!(Test-Path -LiteralPath $cmakePath)) {
        Write-Status "CMAKE_PROJECT_CONFIG_STATUS" "missing-cmake"
        Add-Failure "root CMakeLists.txt is missing"
        return
    }

    $cmakeText = Get-Content -LiteralPath $cmakePath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $cmakeText 'cmake_minimum_required\s*\(\s*VERSION\s+3\.28' "CMake minimum version must be 3.28+") -and $ok
    $ok = (Test-ContentPattern $cmakeText 'project\s*\(\s*ComAssistant\b' "CMake project must be ComAssistant") -and $ok
    $ok = (Test-ContentPattern $cmakeText 'set\s*\(\s*CMAKE_CXX_STANDARD\s+17\s*\)' "CMake C++ standard must be 17") -and $ok
    $ok = (Test-ContentPattern $cmakeText 'set\s*\(\s*CMAKE_AUTOMOC\s+ON\s*\)' "CMake AUTOMOC must be enabled") -and $ok
    $ok = (Test-ContentPattern $cmakeText 'set\s*\(\s*CMAKE_AUTORCC\s+ON\s*\)' "CMake AUTORCC must be enabled") -and $ok
    $ok = (Test-ContentPattern $cmakeText 'set\s*\(\s*CMAKE_AUTOUIC\s+ON\s*\)' "CMake AUTOUIC must be enabled") -and $ok
    $ok = (Test-ContentPattern $cmakeText 'find_package\s*\(\s*Qt6\s+QUIET\s+COMPONENTS\s+Core\s+Widgets\s+SerialPort\s+Qml\s*\)' "CMake must search required Qt6 modules") -and $ok
    $ok = (Test-ContentPattern $cmakeText 'target_link_libraries\s*\(\s*ComAssistant\s+PRIVATE\s+\$\{QT_PACKAGE\}::Widgets\s+\$\{QT_PACKAGE\}::SerialPort\s+\$\{QT_PACKAGE\}::Qml\s*\)' "ComAssistant must link required Qt modules") -and $ok
    $ok = (Test-ContentPattern $cmakeText 'enable_testing\s*\(\s*\)' "CMake must enable testing") -and $ok
    $ok = (Test-ContentPattern $cmakeText 'add_subdirectory\s*\(\s*tests\s*\)' "CMake must add tests subdirectory") -and $ok

    Write-Status "CMAKE_PROJECT_CONFIG_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Get-TestSourceFiles {
    Get-ChildItem -LiteralPath (Join-Path $projectRoot "tests") -File |
        Where-Object { $_.Name -like "test_*.cpp" -or $_.Name -like "gtest_*.cpp" }
}

function Test-TestSourceManifest {
    $cmakePath = Join-Path $projectRoot "tests\CMakeLists.txt"
    if (!(Test-Path -LiteralPath $cmakePath)) {
        Write-Status "TEST_SOURCE_MANIFEST_STATUS" "missing-cmake"
        Add-Failure "tests CMakeLists.txt is missing"
        return
    }

    $cmakeText = Get-Content -LiteralPath $cmakePath -Raw
    $missing = @(Get-TestSourceFiles | Where-Object {
        $cmakeText -notmatch [regex]::Escape($_.Name)
    })

    if ($missing.Count -eq 0) {
        Write-Status "TEST_SOURCE_MANIFEST_STATUS" "ok"
        return
    }

    Write-Status "TEST_SOURCE_MANIFEST_STATUS" "failed"
    foreach ($file in $missing) {
        Write-Output "TEST_SOURCE_MANIFEST_MATCH=$($file.FullName)"
    }
    Add-Failure "test source files are missing from tests/CMakeLists.txt"
}

function Test-CompletionAudit {
    $auditPath = Join-Path $projectRoot "docs\completion-audit.md"
    if (!(Test-Path -LiteralPath $auditPath)) {
        Write-Status "COMPLETION_AUDIT_STATUS" "missing"
        Add-Failure "completion audit document is missing"
        return
    }

    $auditText = Get-Content -LiteralPath $auditPath -Raw
    $ok = $true
    foreach ($pattern in @(
        "Objective: build the serial-port debugging assistant described by",
        "AGENTS.md",
        "## Evidence",
        "## Blocking Gaps",
        "## Current Status",
        "PACKAGED_SMOKE_POLICY_STATUS",
        "PACKAGE_FRESHNESS_STATUS=ok",
        "PACKAGE_MANIFEST_STATUS=ok",
        "PACKAGED_RUNTIME_ARTIFACT_STATUS",
        "EXTERNAL_ACCEPTANCE_DOC_STATUS",
        "QUICK_SEND_POLICY_STATUS",
        "MACRO_SAFETY_POLICY_STATUS",
        "INSTALLER_TOOL_STATUS=found",
        "LOOPBACK_ENV_STATUS=configured",
        "LOOPBACK_TEST_STATUS=ok",
        "Real com0com loopback transfer was verified",
        "NSIS installer compilation was verified"
    )) {
        $ok = (Test-ContentPattern $auditText ([regex]::Escape($pattern)) "completion audit must document: $pattern") -and $ok
    }

    Write-Status "COMPLETION_AUDIT_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-PackagedSmokePolicy {
    $mainPath = Join-Path $projectRoot "src\main.cpp"
    if (!(Test-Path -LiteralPath $mainPath)) {
        Write-Status "PACKAGED_SMOKE_POLICY_STATUS" "missing"
        Add-Failure "main.cpp is missing"
        return
    }

    $mainText = Get-Content -LiteralPath $mainPath -Raw
    $ok = $true
    foreach ($pattern in @(
        "--smoke-test",
        "smokeMainShell",
        "smokeSessionPanels",
        "smokeOfflineWorkflow",
        "findChild<ReceiveView *>",
        "findChild<SendView *>",
        "findChild<ProtocolView *>",
        "findChild<MacroEditView *>",
        "findChild<WaveformView *>",
        "sendView->sendCurrent",
        "receiveView->appendReceivedFrame",
        "protocolView->appendData",
        "waveformView->appendPoint",
        "macroView->loadScriptFile"
    )) {
        $ok = (Test-ContentPattern $mainText ([regex]::Escape($pattern)) "packaged smoke must cover: $pattern") -and $ok
    }

    Write-Status "PACKAGED_SMOKE_POLICY_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-ExternalAcceptanceDocs {
    $docPath = Join-Path $projectRoot "docs\external-acceptance.md"
    if (!(Test-Path -LiteralPath $docPath)) {
        Write-Status "EXTERNAL_ACCEPTANCE_DOC_STATUS" "missing"
        Add-Failure "external acceptance checklist is missing"
        return
    }

    $docText = Get-Content -LiteralPath $docPath -Raw
    $ok = $true
    foreach ($pattern in @(
        "# External Acceptance Checklist",
        "COM_ASSISTANT_LOOPBACK_RX",
        "COM_ASSISTANT_LOOPBACK_TX",
        "run-loopback-test.ps1",
        "LOOPBACK_STATUS=ok",
        "-RequireExternal",
        "INSTALLER_TOOL_STATUS=found",
        "INSTALLER_ARTIFACT_STATUS=ok",
        "package.ps1",
        "-Installer Auto",
        "LOOPBACK_TEST_STATUS=ok",
        "check-msvc.ps1",
        "MSVC_TOOLCHAIN_STATUS=ok",
        "MSVC_QT_KIT_STATUS=ok",
        "MSVC_CONFIGURE_STATUS=ok",
        "Visual Studio 17 2022",
        "Manual Packaged UI Pass",
        "Ctrl+H",
        "Ctrl+T",
        "Ctrl+S",
        "Ctrl+1",
        "Multi-session",
        "Reconnect"
    )) {
        $ok = (Test-ContentPattern $docText ([regex]::Escape($pattern)) "external acceptance checklist must document: $pattern") -and $ok
    }

    Write-Status "EXTERNAL_ACCEPTANCE_DOC_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-ThemeResources {
    $resourcePath = Join-Path $projectRoot "res\resources.qrc"
    $darkThemePath = Join-Path $projectRoot "res\theme\dark.qss"
    $lightThemePath = Join-Path $projectRoot "res\theme\light.qss"
    $cmakePath = Join-Path $projectRoot "CMakeLists.txt"

    if (!(Test-Path -LiteralPath $resourcePath) -or
        !(Test-Path -LiteralPath $darkThemePath) -or
        !(Test-Path -LiteralPath $lightThemePath)) {
        Write-Status "RESOURCE_THEME_STATUS" "missing"
        Add-Failure "theme resource files are missing"
        return
    }

    $resourceText = Get-Content -LiteralPath $resourcePath -Raw
    $cmakeText = Get-Content -LiteralPath $cmakePath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $resourceText 'theme/dark\.qss' "resources.qrc does not include dark.qss") -and $ok
    $ok = (Test-ContentPattern $resourceText 'theme/light\.qss' "resources.qrc does not include light.qss") -and $ok
    $ok = (Test-ContentPattern $cmakeText 'res/resources\.qrc' "root CMakeLists.txt does not include res/resources.qrc") -and $ok

    Write-Status "RESOURCE_THEME_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-ThemePolicy {
    $themeManagerPath = Join-Path $projectRoot "src\app\ThemeManager.cpp"
    $darkThemePath = Join-Path $projectRoot "res\theme\dark.qss"
    $lightThemePath = Join-Path $projectRoot "res\theme\light.qss"
    if (!(Test-Path -LiteralPath $themeManagerPath) -or
        !(Test-Path -LiteralPath $darkThemePath) -or
        !(Test-Path -LiteralPath $lightThemePath)) {
        Write-Status "THEME_POLICY_STATUS" "missing"
        Add-Failure "ThemeManager.cpp or theme QSS files are missing"
        return
    }

    $themeManagerText = Get-Content -LiteralPath $themeManagerPath -Raw
    $darkText = Get-Content -LiteralPath $darkThemePath -Raw
    $lightText = Get-Content -LiteralPath $lightThemePath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $themeManagerText ':/theme/dark\.qss' "ThemeManager must load embedded dark theme") -and $ok
    $ok = (Test-ContentPattern $themeManagerText ':/theme/light\.qss' "ThemeManager must load embedded light theme") -and $ok
    $ok = (Test-ContentPattern $themeManagerText 'setStyleSheet\s*\(\s*QString::fromUtf8\s*\(\s*file\.readAll\s*\(\s*\)\s*\)\s*\)' "ThemeManager must apply QSS from resources") -and $ok
    foreach ($color in @("#1e1e2e", "#181825", "#313244", "#cdd6f4", "#a6adc8", "#89b4fa", "#f38ba8", "#a6e3a1", "#fab387", "#45475a", "#585b70")) {
        $ok = (Test-ContentPattern $darkText ([regex]::Escape($color)) "dark theme must include color $color") -and $ok
    }
    foreach ($selector in @("QPushButton", "QPushButton:hover", "QPushButton:pressed", "QComboBox", "QLineEdit:focus", "QPlainTextEdit", "QGroupBox", "QCheckBox::indicator", "QRadioButton::indicator", "QTabWidget::pane", "QTabBar::tab:selected", "QScrollBar:vertical", "QScrollBar:horizontal", "QToolBar", "QStatusBar", "QMenu::item:selected")) {
        $ok = (Test-ContentPattern $darkText ([regex]::Escape($selector)) "dark theme must style $selector") -and $ok
    }
    $ok = (Test-ContentPattern $darkText 'font-family:\s*"Microsoft YaHei"' "dark theme must use Microsoft YaHei for UI text") -and $ok
    $ok = (Test-ContentPattern $darkText 'font-family:[^;]*"Consolas"[^;]*"Cascadia' "dark theme must use monospace fonts for data text") -and $ok
    $ok = (Test-ContentPattern $darkText 'font-size:\s*10pt' "dark theme data area font must be 10pt") -and $ok
    $ok = (Test-ContentPattern $darkText 'font-size:\s*8pt' "dark theme status bar font must be 8pt") -and $ok
    $ok = (Test-ContentPattern $lightText 'QWidget' "light theme must define a QWidget base style") -and $ok

    Write-Status "THEME_POLICY_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-QMakeProjectAbsent {
    $rootPrefix = $projectRoot.Path.TrimEnd('\') + '\'
    $matches = @(Get-ChildItem -LiteralPath $projectRoot -Recurse -File |
        Where-Object { $_.Extension -in @(".pro", ".pri", ".prf") } |
        Where-Object {
            $relative = $_.FullName.Substring($rootPrefix.Length).Replace('\', '/')
            $relative -notlike "example/*"
        })

    if ($matches.Count -eq 0) {
        Write-Status "QMAKE_PROJECT_STATUS" "ok"
        return
    }

    Write-Status "QMAKE_PROJECT_STATUS" "failed"
    foreach ($file in $matches) {
        Write-Output "QMAKE_PROJECT_MATCH=$($file.FullName)"
    }
    Add-Failure "qmake project files are not allowed outside example references"
}

function Test-MacroForbiddenApi {
    $macroFiles = @(
        (Join-Path $projectRoot "src\core\MacroEngine.cpp"),
        (Join-Path $projectRoot "src\core\MacroEngine.h")
    )
    $matches = $macroFiles | Select-String -Pattern '\b(QFile|QProcess|QTcpSocket|QSettings)\b'
    if ($null -eq $matches) {
        Write-Status "MACRO_FORBIDDEN_API_STATUS" "ok"
        return
    }

    Write-Status "MACRO_FORBIDDEN_API_STATUS" "failed"
    foreach ($match in $matches) {
        Write-Output "MACRO_FORBIDDEN_API_MATCH=$($match.Path):$($match.LineNumber):$($match.Line.Trim())"
    }
    Add-Failure "macro engine must not expose file, process, network, or settings APIs"
}

function Test-MacroSafetyPolicy {
    $macroPath = Join-Path $projectRoot "src\core\MacroEngine.cpp"
    $macroHeaderPath = Join-Path $projectRoot "src\core\MacroEngine.h"
    $macroViewPath = Join-Path $projectRoot "src\ui\MacroEditView.cpp"
    $testPath = Join-Path $projectRoot "tests\test_macro_engine.cpp"
    $viewTestPath = Join-Path $projectRoot "tests\test_send_receive_views.cpp"
    $gtestPath = Join-Path $projectRoot "tests\gtest_macro_engine.cpp"
    $gtestViewPath = Join-Path $projectRoot "tests\gtest_send_receive_views.cpp"
    if (!(Test-Path -LiteralPath $macroPath) -or
        !(Test-Path -LiteralPath $macroHeaderPath) -or
        !(Test-Path -LiteralPath $macroViewPath) -or
        !(Test-Path -LiteralPath $testPath) -or
        !(Test-Path -LiteralPath $viewTestPath) -or
        !(Test-Path -LiteralPath $gtestPath) -or
        !(Test-Path -LiteralPath $gtestViewPath)) {
        Write-Status "MACRO_SAFETY_POLICY_STATUS" "missing"
        Add-Failure "macro engine, macro editor, or macro tests are missing"
        return
    }

    $macroText = Get-Content -LiteralPath $macroPath -Raw
    $macroHeaderText = Get-Content -LiteralPath $macroHeaderPath -Raw
    $macroViewText = Get-Content -LiteralPath $macroViewPath -Raw
    $testText = Get-Content -LiteralPath $testPath -Raw
    $viewTestText = Get-Content -LiteralPath $viewTestPath -Raw
    $gtestText = Get-Content -LiteralPath $gtestPath -Raw
    $gtestViewText = Get-Content -LiteralPath $gtestViewPath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $macroHeaderText 'std::unique_ptr<QThread>\s+m_scriptThread' "MacroEngine must own a dedicated script thread") -and $ok
    $ok = (Test-ContentPattern $macroText 'm_runtime->moveToThread\s*\(\s*m_scriptThread\.get\s*\(\s*\)\s*\)' "Macro runtime must move to the script thread") -and $ok
    $ok = (Test-ContentPattern $macroText 'm_scriptThread->start\s*\(\s*\)' "Macro script thread must be started") -and $ok
    $ok = (Test-ContentPattern $macroText 'Qt::QueuedConnection' "MacroEngine must dispatch script work through queued connections") -and $ok
    $ok = (Test-ContentPattern $macroText 'SCRIPT_TIMEOUT_SECONDS\s*=\s*3' "Macro timeout constant must be 3 seconds") -and $ok
    $ok = (Test-ContentPattern $macroText 'std::chrono::seconds\s*\(\s*SCRIPT_TIMEOUT_SECONDS\s*\)' "Macro timeout must use the shared timeout constant") -and $ok
    $ok = (Test-ContentPattern $macroText 'setInterrupted\s*\(\s*true\s*\)' "Macro timeout/stop must interrupt QJSEngine evaluation") -and $ok
    $ok = (Test-ContentPattern $macroText 'QJSValue\s+callWithTimeout\s*\(\s*QJSEngine\s*\*engine' "Macro callbacks must use a shared timeout wrapper") -and $ok
    $ok = (Test-ContentPattern $macroText 'ScriptSerialApi::dispatchReceive[\s\S]*?callWithTimeout\s*\(\s*m_engine' "serial.onReceive callback must be timeout-guarded") -and $ok
    $ok = (Test-ContentPattern $macroText 'ScriptTimerApi::startTimer[\s\S]*?callWithTimeout\s*\(\s*m_engine' "timer callbacks must be timeout-guarded") -and $ok
    $ok = (Test-ContentPattern $macroText 'ScriptSysApi::taskInit[\s\S]*?callWithTimeout\s*\(\s*m_engine' "sys.taskInit callbacks must be timeout-guarded") -and $ok
    $ok = (Test-ContentPattern $macroText 'ScriptSysApi::publish[\s\S]*?callWithTimeout\s*\(\s*m_engine' "sys.subscribe callbacks must be timeout-guarded") -and $ok
    foreach ($objectName in @("serial", "logger", "timer", "plot", "console", "sys")) {
        $ok = (Test-ContentPattern $macroText "setProperty\s*\(\s*QStringLiteral\s*\(\s*`"$objectName`"\s*\)" "MacroEngine must expose whitelisted script object: $objectName") -and $ok
    }
    foreach ($apiName in @("sendHex", "onReceive", "once", "loop", "isActive", "taskInit", "waitUntil", "publish", "subscribe", "addPoint", "clear")) {
        $ok = (Test-ContentPattern $macroHeaderText "\b$apiName\s*\(" "Macro script API must include $apiName") -and $ok
    }
    $ok = (Test-ContentPattern $macroViewText 'QCoreApplication::applicationDirPath\s*\(\s*\).*scripts' "Macro scripts must resolve under the executable scripts directory") -and $ok
    $ok = (Test-ContentPattern $macroViewText 'requested\.isAbsolute\s*\(\s*\)' "Macro script loader must reject absolute paths") -and $ok
    $ok = (Test-ContentPattern $macroViewText 'cleanName\.startsWith\s*\(\s*QStringLiteral\s*\(\s*"\.\./"\s*\)\s*\)' "Macro script loader must reject parent traversal") -and $ok
    foreach ($pattern in @("while (true) {}", "sendHex('not hex')", "serial.onReceive", "sys.waitUntil", "timer.once", "timer.loop", "plot.addPoint", "plot.clear")) {
        $ok = (Test-ContentPattern $testText ([regex]::Escape($pattern)) "Fallback macro test must cover script behavior: $pattern") -and $ok
        $ok = (Test-ContentPattern $gtestText ([regex]::Escape($pattern)) "GTest macro test must cover script behavior: $pattern") -and $ok
    }
    foreach ($pattern in @("timerErrorCountBeforeLoop", "after: timer")) {
        $ok = (Test-ContentPattern $testText ([regex]::Escape($pattern)) "Fallback macro test must cover callback timeout recovery: $pattern") -and $ok
        $ok = (Test-ContentPattern $gtestText ([regex]::Escape($pattern)) "GTest macro test must cover callback timeout recovery: $pattern") -and $ok
    }
    foreach ($pattern in @("../example.js", "scriptFile.fileName()")) {
        $ok = (Test-ContentPattern $viewTestText ([regex]::Escape($pattern)) "Fallback UI test must cover macro script path sandbox: $pattern") -and $ok
        $ok = (Test-ContentPattern $gtestViewText ([regex]::Escape($pattern)) "GTest UI test must cover macro script path sandbox: $pattern") -and $ok
    }
    $ok = (Test-ContentPattern $gtestViewText 'MacroScriptsLoadOnlyFromScriptsDirectory' "GTest UI test must name the macro script path sandbox case") -and $ok

    Write-Status "MACRO_SAFETY_POLICY_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-ConfigurationPersistence {
    $configPath = Join-Path $projectRoot "src\core\Configuration.cpp"
    $testPath = Join-Path $projectRoot "tests\test_configuration.cpp"
    $gtestPath = Join-Path $projectRoot "tests\gtest_configuration.cpp"
    if (!(Test-Path -LiteralPath $configPath) -or !(Test-Path -LiteralPath $testPath) -or !(Test-Path -LiteralPath $gtestPath)) {
        Write-Status "CONFIGURATION_PERSISTENCE_STATUS" "missing"
        Add-Failure "Configuration.cpp or configuration tests are missing"
        return
    }

    $content = Get-Content -LiteralPath $configPath -Raw
    $testText = Get-Content -LiteralPath $testPath -Raw
    $gtestText = Get-Content -LiteralPath $gtestPath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $content '#include\s+<QJsonDocument>' "Configuration must use QJsonDocument") -and $ok
    $ok = (Test-ContentPattern $content '#include\s+<QSaveFile>' "Configuration must use QSaveFile") -and $ok
    $ok = (Test-ContentPattern $content 'QCoreApplication::applicationDirPath\s*\(\s*\)' "Configuration must live beside the executable") -and $ok
    $ok = (Test-ContentPattern $content 'ComAssistant\.json' "Configuration file must be ComAssistant.json") -and $ok
    $ok = (Test-ContentPattern $content 'QJsonDocument\s*\(\s*m_root\s*\)\.toJson\s*\(\s*QJsonDocument::Indented\s*\)' "Configuration must write JSON") -and $ok
    $ok = (Test-ContentPattern $content '\.commit\s*\(\s*\)' "Configuration must commit QSaveFile writes") -and $ok
    $ok = (Test-ContentPattern $content 'void\s+Configuration::setPortSettings[\s\S]*?save\s*\(\s*\)' "Configuration setters must eager-save") -and $ok
    $ok = (Test-ContentPattern $testText 'quickSendItem\.value\s*\(\s*QStringLiteral\s*\(\s*"name"\s*\)\s*\)' "Fallback configuration test must assert quick-send name JSON") -and $ok
    $ok = (Test-ContentPattern $testText 'quickSendItem\.value\s*\(\s*QStringLiteral\s*\(\s*"data"\s*\)\s*\)' "Fallback configuration test must assert quick-send data JSON") -and $ok
    $ok = (Test-ContentPattern $testText 'quickSendItem\.value\s*\(\s*QStringLiteral\s*\(\s*"hex"\s*\)\s*\)' "Fallback configuration test must assert quick-send hex JSON") -and $ok
    $ok = (Test-ContentPattern $testText 'configuration\.quickSendItems\s*\(\s*\)\.at\s*\(\s*0\s*\)\.name' "Fallback configuration test must assert loaded quick-send name") -and $ok
    $ok = (Test-ContentPattern $testText 'configuration\.quickSendItems\s*\(\s*\)\.at\s*\(\s*0\s*\)\.data' "Fallback configuration test must assert loaded quick-send data") -and $ok
    $ok = (Test-ContentPattern $gtestText 'quickSendItem\.value\s*\(\s*QStringLiteral\s*\(\s*"name"\s*\)\s*\)' "GTest configuration test must assert quick-send name JSON") -and $ok
    $ok = (Test-ContentPattern $gtestText 'quickSendItem\.value\s*\(\s*QStringLiteral\s*\(\s*"data"\s*\)\s*\)' "GTest configuration test must assert quick-send data JSON") -and $ok
    $ok = (Test-ContentPattern $gtestText 'quickSendItem\.value\s*\(\s*QStringLiteral\s*\(\s*"hex"\s*\)\s*\)' "GTest configuration test must assert quick-send hex JSON") -and $ok
    $ok = (Test-ContentPattern $gtestText 'configuration\.quickSendItems\s*\(\s*\)\.at\s*\(\s*0\s*\)\.name' "GTest configuration test must assert loaded quick-send name") -and $ok
    $ok = (Test-ContentPattern $gtestText 'configuration\.quickSendItems\s*\(\s*\)\.at\s*\(\s*0\s*\)\.data' "GTest configuration test must assert loaded quick-send data") -and $ok

    Write-Status "CONFIGURATION_PERSISTENCE_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-DataLoggerPolicy {
    $loggerPath = Join-Path $projectRoot "src\core\DataLogger.cpp"
    $constantsPath = Join-Path $projectRoot "src\util\Constants.h"
    if (!(Test-Path -LiteralPath $loggerPath) -or !(Test-Path -LiteralPath $constantsPath)) {
        Write-Status "DATA_LOGGER_POLICY_STATUS" "missing"
        Add-Failure "DataLogger.cpp or Constants.h is missing"
        return
    }

    $loggerText = Get-Content -LiteralPath $loggerPath -Raw
    $constantsText = Get-Content -LiteralPath $constantsPath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $constantsText 'LOG_ROTATE_BYTES\s*=\s*50LL\s*\*\s*1024LL\s*\*\s*1024LL' "log rotation must be 50 MB") -and $ok
    $ok = (Test-ContentPattern $constantsText 'LOG_ROTATE_COUNT\s*=\s*10' "log rotation count must be 10") -and $ok
    $ok = (Test-ContentPattern $constantsText 'DAILY_LOG_LIMIT_BYTES\s*=\s*500LL\s*\*\s*1024LL\s*\*\s*1024LL' "daily log limit must be 500 MB") -and $ok
    $ok = (Test-ContentPattern $loggerText 'logs/ComAssistant_%1\.log' "log file name must be date-based") -and $ok
    $ok = (Test-ContentPattern $loggerText 'yyyyMMdd' "log file name must include yyyyMMdd") -and $ok
    $ok = (Test-ContentPattern $loggerText '# Started: %1\\n' "new log files must include a started header") -and $ok
    $ok = (Test-ContentPattern $loggerText 'm_stream\.flush\s*\(\s*\)' "log writes must flush") -and $ok
    $ok = (Test-ContentPattern $loggerText 'Constants::LOG_ROTATE_BYTES' "DataLogger must enforce rotate bytes") -and $ok
    $ok = (Test-ContentPattern $loggerText 'Constants::LOG_ROTATE_COUNT' "DataLogger must enforce rotate count") -and $ok
    $ok = (Test-ContentPattern $loggerText 'Constants::DAILY_LOG_LIMIT_BYTES' "DataLogger must enforce daily limit") -and $ok
    $ok = (Test-ContentPattern $loggerText 'm_dailyLimitReached\s*=\s*true' "DataLogger must report daily limit pause") -and $ok

    Write-Status "DATA_LOGGER_POLICY_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-SendPolicy {
    $sendPath = Join-Path $projectRoot "src\ui\SendView.cpp"
    $configPath = Join-Path $projectRoot "src\core\Configuration.cpp"
    $constantsPath = Join-Path $projectRoot "src\util\Constants.h"
    $testPath = Join-Path $projectRoot "tests\test_send_receive_views.cpp"
    $gtestPath = Join-Path $projectRoot "tests\gtest_send_receive_views.cpp"
    if (!(Test-Path -LiteralPath $sendPath) -or
        !(Test-Path -LiteralPath $configPath) -or
        !(Test-Path -LiteralPath $constantsPath) -or
        !(Test-Path -LiteralPath $testPath) -or
        !(Test-Path -LiteralPath $gtestPath)) {
        Write-Status "SEND_POLICY_STATUS" "missing"
        Add-Failure "SendView.cpp, Configuration.cpp, Constants.h, or send/receive tests are missing"
        return
    }

    $sendText = Get-Content -LiteralPath $sendPath -Raw
    $configText = Get-Content -LiteralPath $configPath -Raw
    $constantsText = Get-Content -LiteralPath $constantsPath -Raw
    $testText = Get-Content -LiteralPath $testPath -Raw
    $gtestText = Get-Content -LiteralPath $gtestPath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $constantsText 'SEND_HISTORY_LIMIT\s*=\s*50' "send history limit must be 50") -and $ok
    $ok = (Test-ContentPattern $sendText 'QChronoTimer' "timed send must use QChronoTimer for sub-millisecond intervals") -and $ok
    $ok = (Test-ContentPattern $sendText 'std::chrono::microseconds' "timed send must apply microsecond intervals") -and $ok
    $ok = (Test-ContentPattern $sendText 'confirmTimedIntervalButton' "timed send interval changes must have a confirm button") -and $ok
    $ok = (Test-ContentPattern $sendText 'timedIntervalUnitCombo' "timed send must expose ms/us units") -and $ok
    $ok = (Test-ContentPattern $configText 'history\.size\s*\(\s*\)\s*>\s*Constants::SEND_HISTORY_LIMIT' "Configuration must enforce send history limit") -and $ok
    foreach ($pattern in @("findCheckBox", "timedIntervalEdit", "timedIntervalUnitCombo", "confirmTimedIntervalButton", "timer->isActive", "setSendingEnabled(false)")) {
        $ok = (Test-ContentPattern $testText ([regex]::Escape($pattern)) "fallback send/receive test must cover timed send behavior: $pattern") -and $ok
        $ok = (Test-ContentPattern $gtestText ([regex]::Escape($pattern)) "GoogleTest send/receive test must cover timed send behavior: $pattern") -and $ok
    }

    Write-Status "SEND_POLICY_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-QuickSendPolicy {
    $sendPath = Join-Path $projectRoot "src\ui\SendView.cpp"
    $configPath = Join-Path $projectRoot "src\core\Configuration.cpp"
    $testPath = Join-Path $projectRoot "tests\test_send_receive_views.cpp"
    $gtestPath = Join-Path $projectRoot "tests\gtest_send_receive_views.cpp"
    if (!(Test-Path -LiteralPath $sendPath) -or
        !(Test-Path -LiteralPath $configPath) -or
        !(Test-Path -LiteralPath $testPath) -or
        !(Test-Path -LiteralPath $gtestPath)) {
        Write-Status "QUICK_SEND_POLICY_STATUS" "missing"
        Add-Failure "SendView.cpp, Configuration.cpp, or send/receive tests are missing"
        return
    }

    $sendText = Get-Content -LiteralPath $sendPath -Raw
    $configText = Get-Content -LiteralPath $configPath -Raw
    $testText = Get-Content -LiteralPath $testPath -Raw
    $gtestText = Get-Content -LiteralPath $gtestPath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $configText 'QStringLiteral\s*\(\s*"ping"\s*\)' "Configuration must provide default quick-send slots") -and $ok
    $ok = (Test-ContentPattern $configText 'object\.insert\s*\(\s*QStringLiteral\s*\(\s*"name"\s*\)\s*,\s*item\.name\s*\)' "Configuration must persist quick-send names") -and $ok
    $ok = (Test-ContentPattern $configText 'object\.insert\s*\(\s*QStringLiteral\s*\(\s*"data"\s*\)\s*,\s*item\.data\s*\)' "Configuration must persist quick-send data") -and $ok
    $ok = (Test-ContentPattern $configText 'object\.insert\s*\(\s*QStringLiteral\s*\(\s*"hex"\s*\)\s*,\s*item\.isHex\s*\)' "Configuration must persist quick-send HEX flags") -and $ok
    $ok = (Test-ContentPattern $sendText 'setContextMenuPolicy\s*\(\s*Qt::CustomContextMenu\s*\)' "Quick-send buttons must expose an edit context menu") -and $ok
    $ok = (Test-ContentPattern $sendText 'customContextMenuRequested' "Quick-send buttons must wire context menu editing") -and $ok
    $ok = (Test-ContentPattern $sendText 'Configuration::instance\s*\(\s*\)\.setQuickSendItems\s*\(\s*m_quickItems\s*\)' "Quick-send edits must eager-save through Configuration") -and $ok
    foreach ($pattern in @("findQuickButtons", "quickButtons.size()", "Ctrl+1", "Ctrl+9", "triggerQuickSend(1)", "0D 0A")) {
        $ok = (Test-ContentPattern $testText ([regex]::Escape($pattern)) "Fallback send/receive test must cover quick-send behavior: $pattern") -and $ok
        $ok = (Test-ContentPattern $gtestText ([regex]::Escape($pattern)) "GTest send/receive test must cover quick-send behavior: $pattern") -and $ok
    }

    Write-Status "QUICK_SEND_POLICY_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-ReceivePolicy {
    $receivePath = Join-Path $projectRoot "src\ui\ReceiveView.cpp"
    $receiveHeaderPath = Join-Path $projectRoot "src\ui\ReceiveView.h"
    $constantsPath = Join-Path $projectRoot "src\util\Constants.h"
    $testPath = Join-Path $projectRoot "tests\test_send_receive_views.cpp"
    $gtestPath = Join-Path $projectRoot "tests\gtest_send_receive_views.cpp"
    if (!(Test-Path -LiteralPath $receivePath) -or
        !(Test-Path -LiteralPath $receiveHeaderPath) -or
        !(Test-Path -LiteralPath $constantsPath) -or
        !(Test-Path -LiteralPath $testPath) -or
        !(Test-Path -LiteralPath $gtestPath)) {
        Write-Status "RECEIVE_POLICY_STATUS" "missing"
        Add-Failure "ReceiveView.cpp, ReceiveView.h, Constants.h, or send/receive tests are missing"
        return
    }

    $receiveText = Get-Content -LiteralPath $receivePath -Raw
    $receiveHeaderText = Get-Content -LiteralPath $receiveHeaderPath -Raw
    $constantsText = Get-Content -LiteralPath $constantsPath -Raw
    $testText = Get-Content -LiteralPath $testPath -Raw
    $gtestText = Get-Content -LiteralPath $gtestPath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $constantsText 'MAX_RECEIVE_LINES\s*=\s*100000' "receive line cap must be 100000") -and $ok
    $ok = (Test-ContentPattern $constantsText 'TRIM_RECEIVE_LINES\s*=\s*30000' "receive trim count must be 30000") -and $ok
    $ok = (Test-ContentPattern $receiveHeaderText 'QPlainTextEdit\s*\*m_editor' "ReceiveView must use QPlainTextEdit") -and $ok
    $ok = (Test-ContentPattern $receiveText 'setMaximumBlockCount\s*\(\s*Constants::MAX_RECEIVE_LINES\s*\)' "ReceiveView must cap document block count") -and $ok
    $ok = (Test-ContentPattern $receiveText 'Constants::TRIM_RECEIVE_LINES' "ReceiveView must trim long receive history") -and $ok
    $ok = (Test-ContentPattern $receiveText 'framesPerSecond\s*>\s*1000' "ReceiveView must auto-enter summary above 1000 fps") -and $ok
    $ok = (Test-ContentPattern $receiveText 'framesPerSecond\s*>\s*2000' "ReceiveView must force summary above 2000 fps") -and $ok
    $ok = (Test-ContentPattern $receiveText 'framesPerSecond\s*<\s*500' "ReceiveView must recover below 500 fps") -and $ok
    $ok = (Test-ContentPattern $receiveText 'now\s*-\s*m_lowRateSinceMs\s*>\s*3000' "ReceiveView must require 3s low rate before recovery") -and $ok
    $ok = (Test-ContentPattern $receiveText 'm_recentSummaryLines\.size\s*\(\s*\)\s*>\s*5' "ReceiveView must keep five summary previews") -and $ok
    $ok = (Test-ContentPattern $receiveText 'data\.left\s*\(\s*40\s*\)' "HEX summary preview must cap at 40 bytes") -and $ok
    $ok = (Test-ContentPattern $receiveText 'data\.left\s*\(\s*80\s*\)' "ASCII summary preview must cap at 80 characters") -and $ok
    $ok = (Test-ContentPattern $receiveHeaderText 'bool\s+saveToPath\s*\(\s*const\s+QString\s*&path\s*\)\s*const' "ReceiveView must expose testable saveToPath") -and $ok
    $ok = (Test-ContentPattern $receiveText 'path\.endsWith\s*\(\s*QStringLiteral\s*\(\s*"\.hex"\s*\)\s*,\s*Qt::CaseInsensitive\s*\)' "ReceiveView must support .hex saving") -and $ok
    $ok = (Test-ContentPattern $receiveText 'stream\s*<<\s*m_editor->toPlainText\s*\(\s*\)' "ReceiveView must support .txt/display saving") -and $ok
    foreach ($pattern in @("receive.txt", "receive.hex", "saveToPath", "QTemporaryDir")) {
        $ok = (Test-ContentPattern $testText ([regex]::Escape($pattern)) "fallback send/receive test must cover receive saving: $pattern") -and $ok
        $ok = (Test-ContentPattern $gtestText ([regex]::Escape($pattern)) "GoogleTest send/receive test must cover receive saving: $pattern") -and $ok
    }

    Write-Status "RECEIVE_POLICY_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-WaveformPolicy {
    $wavePath = Join-Path $projectRoot "src\ui\WaveformView.cpp"
    $waveHeaderPath = Join-Path $projectRoot "src\ui\WaveformView.h"
    $testPath = Join-Path $projectRoot "tests\test_waveform_view.cpp"
    $gtestPath = Join-Path $projectRoot "tests\gtest_waveform_view.cpp"
    if (!(Test-Path -LiteralPath $wavePath) -or
        !(Test-Path -LiteralPath $waveHeaderPath) -or
        !(Test-Path -LiteralPath $testPath) -or
        !(Test-Path -LiteralPath $gtestPath)) {
        Write-Status "WAVEFORM_POLICY_STATUS" "missing"
        Add-Failure "WaveformView or waveform tests are missing"
        return
    }

    $waveText = Get-Content -LiteralPath $wavePath -Raw -Encoding UTF8
    $waveHeaderText = Get-Content -LiteralPath $waveHeaderPath -Raw
    $testText = Get-Content -LiteralPath $testPath -Raw
    $gtestText = Get-Content -LiteralPath $gtestPath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $waveHeaderText 'enum class WaveformDataType[\s\S]*UInt8[\s\S]*UInt16[\s\S]*UInt32[\s\S]*Int8[\s\S]*Int16[\s\S]*Int32[\s\S]*Float32' "WaveformView must define all seven data types") -and $ok
    $ok = (Test-ContentPattern $waveText 'm_channels\s*\(\s*16\s*\)' "WaveformView must support 16 channels") -and $ok
    $ok = (Test-ContentPattern $waveText 'm_channelSpin->setRange\s*\(\s*1\s*,\s*16\s*\)' "WaveformView channel control must allow 1-16 channels") -and $ok
    $ok = (Test-ContentPattern $waveText 'm_presetCombo->addItems[\s\S]*UINT8 x1[\s\S]*UINT16 x2[\s\S]*INT16 x4[\s\S]*FLOAT x3[\s\S]*UINT32 x1' "WaveformView must provide five parser presets") -and $ok
    $ok = (Test-ContentPattern $waveText '#include\s+<QPainter>' "WaveformView must use QPainter rendering") -and $ok
    $ok = (Test-ContentPattern $waveText 'drawPath\s*\(' "WaveformView must draw waveform paths") -and $ok
    $ok = (Test-ContentPattern $waveText 'wheelEvent' "WaveformView must support wheel zoom") -and $ok
    $ok = (Test-ContentPattern $waveText 'mouseMoveEvent' "WaveformView must support drag pan") -and $ok
    $ok = (Test-ContentPattern $waveHeaderText 'm_maxStoredSamples\s*=\s*5000' "WaveformView must cap stored samples") -and $ok
    if ($waveText -notmatch '\bQChart\b' -and
        $waveText -notmatch '\bQOpenGLWidget\b' -and
        $waveText -notmatch '\bQwt\b') {
        $ok = $true -and $ok
    } else {
        Add-Failure "WaveformView must not introduce QChart, QOpenGLWidget, or third-party chart dependencies"
    }
    foreach ($typeName in @("UInt8", "UInt16", "UInt32", "Int8", "Int16", "Int32", "Float32")) {
        $ok = (Test-ContentPattern $testText "WaveformDataType::$typeName" "fallback waveform test must cover $typeName") -and $ok
        $ok = (Test-ContentPattern $gtestText "WaveformDataType::$typeName" "GoogleTest waveform test must cover $typeName") -and $ok
    }
    $ok = (Test-ContentPattern $testText 'm_maxStoredSamples\s*=\s*3' "fallback waveform test must cover sample trimming") -and $ok
    $ok = (Test-ContentPattern $gtestText 'm_maxStoredSamples\s*=\s*3' "GoogleTest waveform test must cover sample trimming") -and $ok

    Write-Status "WAVEFORM_POLICY_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-ProtocolPolicy {
    $parserPath = Join-Path $projectRoot "src\core\ProtocolParser.cpp"
    $parserHeaderPath = Join-Path $projectRoot "src\core\ProtocolParser.h"
    $viewPath = Join-Path $projectRoot "src\ui\ProtocolView.cpp"
    $testPath = Join-Path $projectRoot "tests\test_protocol_parser.cpp"
    $gtestPath = Join-Path $projectRoot "tests\gtest_protocol_parser.cpp"
    $viewTestPath = Join-Path $projectRoot "tests\test_protocol_view.cpp"
    $viewGtestPath = Join-Path $projectRoot "tests\gtest_protocol_view.cpp"
    if (!(Test-Path -LiteralPath $parserPath) -or
        !(Test-Path -LiteralPath $parserHeaderPath) -or
        !(Test-Path -LiteralPath $viewPath) -or
        !(Test-Path -LiteralPath $testPath) -or
        !(Test-Path -LiteralPath $gtestPath) -or
        !(Test-Path -LiteralPath $viewTestPath) -or
        !(Test-Path -LiteralPath $viewGtestPath)) {
        Write-Status "PROTOCOL_POLICY_STATUS" "missing"
        Add-Failure "protocol parser, protocol view, or protocol tests are missing"
        return
    }

    $parserText = Get-Content -LiteralPath $parserPath -Raw
    $parserHeaderText = Get-Content -LiteralPath $parserHeaderPath -Raw
    $viewText = Get-Content -LiteralPath $viewPath -Raw
    $testText = Get-Content -LiteralPath $testPath -Raw
    $gtestText = Get-Content -LiteralPath $gtestPath -Raw
    $viewTestText = Get-Content -LiteralPath $viewTestPath -Raw
    $viewGtestText = Get-Content -LiteralPath $viewGtestPath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $parserHeaderText 'enum class ChecksumType[\s\S]*None[\s\S]*Crc8[\s\S]*Crc16Modbus[\s\S]*Crc32' "ProtocolParser must expose None, CRC8, CRC16, and CRC32 modes") -and $ok
    $ok = (Test-ContentPattern $parserHeaderText 'QByteArray header;[\s\S]*QByteArray tail;[\s\S]*int lengthOffset[\s\S]*int lengthSize[\s\S]*bool lengthIncludesHeader' "ProtocolConfig must support header, tail, length field, and full-frame length mode") -and $ok
    $ok = (Test-ContentPattern $parserText 'm_buffer\.indexOf\s*\(\s*m_config\.header\s*\)' "ProtocolParser must locate custom frame headers") -and $ok
    $ok = (Test-ContentPattern $parserText 'm_buffer\.indexOf\s*\(\s*m_config\.tail' "ProtocolParser must locate custom frame tails") -and $ok
    $ok = (Test-ContentPattern $parserText 'm_config\.lengthOffset\s*>=\s*0\s*&&\s*m_config\.lengthSize\s*>\s*0' "ProtocolParser must support length-field framing") -and $ok
    $ok = (Test-ContentPattern $parserText 'm_config\.lengthIncludesHeader' "ProtocolParser must support full-frame length mode") -and $ok
    $ok = (Test-ContentPattern $parserText 'quint8 ProtocolParser::crc8' "ProtocolParser must implement CRC8") -and $ok
    $ok = (Test-ContentPattern $parserText 'quint16 ProtocolParser::crc16Modbus' "ProtocolParser must implement CRC16 Modbus") -and $ok
    $ok = (Test-ContentPattern $parserText 'quint32 ProtocolParser::crc32' "ProtocolParser must implement CRC32") -and $ok
    $ok = (Test-ContentPattern $parserText 'ParsedFrameStatus::InvalidChecksum' "ProtocolParser must emit checksum error frames") -and $ok
    $ok = (Test-ContentPattern $viewText 'addTab\s*\(\s*m_validOutput\s*,\s*tr\s*\(' "ProtocolView must have a Valid pane") -and $ok
    $ok = (Test-ContentPattern $viewText 'addTab\s*\(\s*m_errorOutput\s*,\s*tr\s*\(' "ProtocolView must have an Errors pane") -and $ok
    $ok = (Test-ContentPattern $viewText 'addTab\s*\(\s*m_rawOutput\s*,\s*tr\s*\(' "ProtocolView must have a Raw pane") -and $ok
    $ok = (Test-ContentPattern $viewText '#f38ba8' "ProtocolView must color error frames red") -and $ok
    foreach ($pattern in @("ChecksumType::Crc8", "ChecksumType::Crc16Modbus", "ChecksumType::Crc32", "lengthOffset", "lengthIncludesHeader")) {
        $ok = (Test-ContentPattern $testText $pattern "fallback protocol parser test must cover $pattern") -and $ok
        $ok = (Test-ContentPattern $gtestText $pattern "GoogleTest protocol parser test must cover $pattern") -and $ok
    }
    foreach ($pattern in @("m_rawOutput", "m_validOutput", "m_errorOutput", "Crc16Modbus")) {
        $ok = (Test-ContentPattern $viewTestText $pattern "fallback protocol view test must cover $pattern") -and $ok
        $ok = (Test-ContentPattern $viewGtestText $pattern "GoogleTest protocol view test must cover $pattern") -and $ok
    }

    Write-Status "PROTOCOL_POLICY_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-SerialPolicy {
    $serialPath = Join-Path $projectRoot "src\core\SerialPort.cpp"
    $serialHeaderPath = Join-Path $projectRoot "src\core\SerialPort.h"
    $constantsPath = Join-Path $projectRoot "src\util\Constants.h"
    if (!(Test-Path -LiteralPath $serialPath) -or
        !(Test-Path -LiteralPath $serialHeaderPath) -or
        !(Test-Path -LiteralPath $constantsPath)) {
        Write-Status "SERIAL_POLICY_STATUS" "missing"
        Add-Failure "SerialPort.cpp, SerialPort.h, or Constants.h is missing"
        return
    }

    $serialText = Get-Content -LiteralPath $serialPath -Raw
    $serialHeaderText = Get-Content -LiteralPath $serialHeaderPath -Raw
    $constantsText = Get-Content -LiteralPath $constantsPath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $constantsText 'READ_COALESCE_MS\s*=\s*50' "serial read coalescing must be 50 ms") -and $ok
    $ok = (Test-ContentPattern $constantsText 'SERIAL_CLOSE_TIMEOUT_MS\s*=\s*3000' "serial close timeout must be 3000 ms") -and $ok
    $ok = (Test-ContentPattern $serialText 'new\s+QSerialPort\s*\(\s*this\s*\)' "SerialWorker must create a fresh QSerialPort per open") -and $ok
    $ok = (Test-ContentPattern $serialText 'deleteLater\s*\(\s*\)' "SerialWorker must destroy old QSerialPort instances with deleteLater") -and $ok
    $ok = (Test-ContentPattern $serialText 'QTimer::singleShot\s*\(\s*Constants::READ_COALESCE_MS\s*,\s*this\s*,\s*&SerialWorker::readPendingData\s*\)' "SerialWorker must coalesce readyRead before reading") -and $ok
    $ok = (Test-ContentPattern $serialText 'while\s*\(\s*m_serialPort->bytesAvailable\s*\(\s*\)\s*>\s*0\s*\)[\s\S]*readAll\s*\(\s*\)' "SerialWorker must read until the serial buffer is empty") -and $ok
    $ok = (Test-ContentPattern $serialText 'std::atomic<bool>\s+m_userClosed' "SerialWorker must use atomic user-close flag") -and $ok
    $ok = (Test-ContentPattern $serialText 'QSerialPort::ResourceError' "SerialWorker must handle ResourceError disconnects") -and $ok
    $ok = (Test-ContentPattern $serialText 'm_reconnectDelayMs\s*=\s*1000' "SerialWorker reconnect backoff must start at 1000 ms") -and $ok
    $ok = (Test-ContentPattern $serialText 'qMin\s*\(\s*m_reconnectDelayMs\s*\*\s*2\s*,\s*30000\s*\)' "SerialWorker reconnect backoff must double and cap at 30000 ms") -and $ok
    $ok = (Test-ContentPattern $serialText 'm_reconnectTimer->setSingleShot\s*\(\s*true\s*\)' "SerialWorker reconnect timer must be non-blocking single-shot") -and $ok
    $ok = (Test-ContentPattern $serialText 'emit\s+portDisconnected' "SerialWorker must emit disconnect status") -and $ok
    $ok = (Test-ContentPattern $serialText 'emit\s+portRecovered' "SerialWorker must emit recovery status") -and $ok
    $ok = (Test-ContentPattern $serialText 'Qt::QueuedConnection' "SerialPort must use queued cross-thread connections") -and $ok
    $ok = (Test-ContentPattern $serialText 'moveToThread\s*\(\s*&m_thread\s*\)' "SerialWorker must be moved to a QThread") -and $ok
    $ok = (Test-ContentPattern $serialText 'm_thread\.wait\s*\(\s*Constants::SERIAL_CLOSE_TIMEOUT_MS\s*\)' "SerialPort destructor must wait for worker thread shutdown") -and $ok
    $ok = (Test-ContentPattern $serialHeaderText 'SerialPort\s*\(\s*const\s+SerialPort\s*&\s*\)\s*=\s*delete' "SerialPort must forbid copying") -and $ok

    Write-Status "SERIAL_POLICY_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-ShortcutPolicy {
    $sessionPath = Join-Path $projectRoot "src\ui\SessionView.cpp"
    if (!(Test-Path -LiteralPath $sessionPath)) {
        Write-Status "SHORTCUT_POLICY_STATUS" "missing"
        Add-Failure "SessionView.cpp is missing"
        return
    }

    $sessionText = Get-Content -LiteralPath $sessionPath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $sessionText 'QShortcut\s*\(\s*QKeySequence\s*\(\s*QStringLiteral\s*\(\s*"Ctrl\+P"\s*\)\s*\)' "Ctrl+P must toggle port open/close") -and $ok
    $ok = (Test-ContentPattern $sessionText 'connect\s*\(\s*toggleShortcut[\s\S]*&SessionView::togglePort' "Ctrl+P must connect to togglePort") -and $ok
    $ok = (Test-ContentPattern $sessionText 'QShortcut\s*\(\s*QKeySequence\s*\(\s*QStringLiteral\s*\(\s*"Ctrl\+Return"\s*\)\s*\)' "Ctrl+Return must send current data") -and $ok
    $ok = (Test-ContentPattern $sessionText 'QShortcut\s*\(\s*QKeySequence\s*\(\s*QStringLiteral\s*\(\s*"Ctrl\+Enter"\s*\)\s*\)' "Ctrl+Enter must send current data") -and $ok
    $ok = (Test-ContentPattern $sessionText 'connect\s*\(\s*sendShortcut[\s\S]*&SendView::sendCurrent' "Ctrl+Return must connect to sendCurrent") -and $ok
    $ok = (Test-ContentPattern $sessionText 'connect\s*\(\s*sendEnterShortcut[\s\S]*&SendView::sendCurrent' "Ctrl+Enter must connect to sendCurrent") -and $ok
    $ok = (Test-ContentPattern $sessionText 'QShortcut\s*\(\s*QKeySequence\s*\(\s*QStringLiteral\s*\(\s*"Ctrl\+L"\s*\)\s*\)' "Ctrl+L must clear receive text") -and $ok
    $ok = (Test-ContentPattern $sessionText 'connect\s*\(\s*clearShortcut[\s\S]*&ReceiveView::clear' "Ctrl+L must connect to ReceiveView::clear") -and $ok
    $ok = (Test-ContentPattern $sessionText 'QShortcut\s*\(\s*QKeySequence\s*\(\s*QStringLiteral\s*\(\s*"Ctrl\+S"\s*\)\s*\)' "Ctrl+S must save receive text") -and $ok
    $ok = (Test-ContentPattern $sessionText 'connect\s*\(\s*saveShortcut[\s\S]*&ReceiveView::saveToFile' "Ctrl+S must connect to ReceiveView::saveToFile") -and $ok
    $ok = (Test-ContentPattern $sessionText 'QShortcut\s*\(\s*QKeySequence\s*\(\s*QStringLiteral\s*\(\s*"Ctrl\+H"\s*\)\s*\)' "Ctrl+H must toggle HEX display") -and $ok
    $ok = (Test-ContentPattern $sessionText 'connect\s*\(\s*hexShortcut[\s\S]*&ReceiveView::toggleHexMode' "Ctrl+H must connect to toggleHexMode") -and $ok
    $ok = (Test-ContentPattern $sessionText 'QShortcut\s*\(\s*QKeySequence\s*\(\s*QStringLiteral\s*\(\s*"Ctrl\+T"\s*\)\s*\)' "Ctrl+T must toggle timestamps") -and $ok
    $ok = (Test-ContentPattern $sessionText 'connect\s*\(\s*timestampShortcut[\s\S]*&ReceiveView::toggleTimestamp' "Ctrl+T must connect to toggleTimestamp") -and $ok
    $ok = (Test-ContentPattern $sessionText 'QShortcut\s*\(\s*QKeySequence\s*\(\s*QStringLiteral\s*\(\s*"Escape"\s*\)\s*\)' "Escape must clear focus") -and $ok
    $ok = (Test-ContentPattern $sessionText 'focused->clearFocus\s*\(\s*\)' "Escape shortcut must clear focused widget") -and $ok
    $ok = (Test-ContentPattern $sessionText 'for\s*\(\s*int\s+i\s*=\s*0;\s*i\s*<\s*9;\s*\+\+i\s*\)' "Ctrl+1 through Ctrl+9 quick-send loop must exist") -and $ok
    $ok = (Test-ContentPattern $sessionText 'QStringLiteral\s*\(\s*"Ctrl\+%1"\s*\)\.arg\s*\(\s*i\s*\+\s*1\s*\)' "quick-send shortcuts must map to Ctrl+1..9") -and $ok
    $ok = (Test-ContentPattern $sessionText 'm_sendView->triggerQuickSend\s*\(\s*i\s*\)' "Ctrl+1..9 must trigger quick-send slots") -and $ok

    Write-Status "SHORTCUT_POLICY_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-MemoryWatchdogPolicy {
    $watchdogPath = Join-Path $projectRoot "src\core\MemoryWatchdog.cpp"
    $watchdogHeaderPath = Join-Path $projectRoot "src\core\MemoryWatchdog.h"
    $mainWindowPath = Join-Path $projectRoot "src\ui\MainWindow.cpp"
    $tabManagerPath = Join-Path $projectRoot "src\ui\TabManager.cpp"
    $tabManagerHeaderPath = Join-Path $projectRoot "src\ui\TabManager.h"
    $sessionPath = Join-Path $projectRoot "src\ui\SessionView.cpp"
    $receivePath = Join-Path $projectRoot "src\ui\ReceiveView.cpp"
    $tabTestPath = Join-Path $projectRoot "tests\test_tab_manager.cpp"
    $tabGtestPath = Join-Path $projectRoot "tests\gtest_tab_manager.cpp"
    if (!(Test-Path -LiteralPath $watchdogPath) -or
        !(Test-Path -LiteralPath $watchdogHeaderPath) -or
        !(Test-Path -LiteralPath $mainWindowPath) -or
        !(Test-Path -LiteralPath $tabManagerPath) -or
        !(Test-Path -LiteralPath $tabManagerHeaderPath) -or
        !(Test-Path -LiteralPath $sessionPath) -or
        !(Test-Path -LiteralPath $receivePath) -or
        !(Test-Path -LiteralPath $tabTestPath) -or
        !(Test-Path -LiteralPath $tabGtestPath)) {
        Write-Status "MEMORY_WATCHDOG_POLICY_STATUS" "missing"
        Add-Failure "memory watchdog, UI compaction, or tab tests are missing"
        return
    }

    $watchdogText = Get-Content -LiteralPath $watchdogPath -Raw
    $watchdogHeaderText = Get-Content -LiteralPath $watchdogHeaderPath -Raw
    $mainWindowText = Get-Content -LiteralPath $mainWindowPath -Raw
    $tabManagerText = Get-Content -LiteralPath $tabManagerPath -Raw
    $tabManagerHeaderText = Get-Content -LiteralPath $tabManagerHeaderPath -Raw
    $sessionText = Get-Content -LiteralPath $sessionPath -Raw
    $receiveText = Get-Content -LiteralPath $receivePath -Raw
    $tabTestText = Get-Content -LiteralPath $tabTestPath -Raw
    $tabGtestText = Get-Content -LiteralPath $tabGtestPath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $watchdogHeaderText 'm_limitBytes\s*=\s*1024ULL\s*\*\s*1024ULL\s*\*\s*1024ULL' "MemoryWatchdog limit must be 1 GB") -and $ok
    $ok = (Test-ContentPattern $watchdogText 'm_timer->setInterval\s*\(\s*30000\s*\)' "MemoryWatchdog interval must be 30 seconds") -and $ok
    $ok = (Test-ContentPattern $watchdogText 'PROCESS_MEMORY_COUNTERS_EX' "MemoryWatchdog must use private memory counters on Windows") -and $ok
    $ok = (Test-ContentPattern $watchdogText 'counters\.PrivateUsage' "MemoryWatchdog must report PrivateUsage") -and $ok
    $ok = (Test-ContentPattern $watchdogText 'emit\s+memoryUsageChanged\s*\(\s*bytes\s*\)' "MemoryWatchdog must report usage") -and $ok
    $ok = (Test-ContentPattern $watchdogText 'emit\s+memoryLimitExceeded\s*\(\s*bytes\s*\)' "MemoryWatchdog must emit limit exceeded") -and $ok
    $ok = (Test-ContentPattern $mainWindowText 'memoryLimitExceeded[\s\S]*compactLargestSession\s*\(\s*\)' "MainWindow must compact the largest session when memory exceeds the limit") -and $ok
    $ok = (Test-ContentPattern $tabManagerHeaderText 'void\s+compactLargestSession\s*\(\s*\)' "TabManager must expose largest-session compaction") -and $ok
    $ok = (Test-ContentPattern $tabManagerText 'receiveTextLength\s*\(\s*\)' "TabManager must compare receive text lengths") -and $ok
    $ok = (Test-ContentPattern $tabManagerText 'largestSession->compactReceiveView\s*\(\s*\)' "TabManager must compact only the selected largest session") -and $ok
    $ok = (Test-ContentPattern $sessionText 'int\s+SessionView::receiveTextLength\s*\(\s*\)\s*const[\s\S]*m_receiveView->text\s*\(\s*\)\.size\s*\(\s*\)' "SessionView must expose receive text length") -and $ok
    $ok = (Test-ContentPattern $receiveText 'new\s+QPlainTextEdit\s*\(\s*this\s*\)' "ReceiveView compaction must rebuild its editor") -and $ok
    $ok = (Test-ContentPattern $receiveText 'replaceWidget\s*\(\s*m_editor\s*,\s*newEditor\s*\)' "ReceiveView compaction must replace the editor widget") -and $ok
    $ok = (Test-ContentPattern $receiveText 'm_editor->deleteLater\s*\(\s*\)' "ReceiveView compaction must release the old editor") -and $ok
    $ok = (Test-ContentPattern $receiveText 'compactLogEntries\s*\(\s*\)' "ReceiveView compaction must trim the display cache") -and $ok
    foreach ($pattern in @("compactLargestSession", "long long long long", "appendSystemLine")) {
        $ok = (Test-ContentPattern $tabTestText $pattern "fallback tab test must cover largest-session compaction") -and $ok
        $ok = (Test-ContentPattern $tabGtestText $pattern "GoogleTest tab test must cover largest-session compaction") -and $ok
    }

    Write-Status "MEMORY_WATCHDOG_POLICY_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-StatusBarPolicy {
    $statusPath = Join-Path $projectRoot "src\ui\StatusBar.cpp"
    $statusHeaderPath = Join-Path $projectRoot "src\ui\StatusBar.h"
    $sessionPath = Join-Path $projectRoot "src\ui\SessionView.cpp"
    $mainWindowPath = Join-Path $projectRoot "src\ui\MainWindow.cpp"
    $testPath = Join-Path $projectRoot "tests\test_status_bar.cpp"
    $gtestPath = Join-Path $projectRoot "tests\gtest_status_bar.cpp"
    if (!(Test-Path -LiteralPath $statusPath) -or
        !(Test-Path -LiteralPath $statusHeaderPath) -or
        !(Test-Path -LiteralPath $sessionPath) -or
        !(Test-Path -LiteralPath $mainWindowPath) -or
        !(Test-Path -LiteralPath $testPath) -or
        !(Test-Path -LiteralPath $gtestPath)) {
        Write-Status "STATUS_BAR_POLICY_STATUS" "missing"
        Add-Failure "StatusBar, session/main-window wiring, or status tests are missing"
        return
    }

    $statusText = Get-Content -LiteralPath $statusPath -Raw
    $statusHeaderText = Get-Content -LiteralPath $statusHeaderPath -Raw
    $sessionText = Get-Content -LiteralPath $sessionPath -Raw
    $mainWindowText = Get-Content -LiteralPath $mainWindowPath -Raw
    $testText = Get-Content -LiteralPath $testPath -Raw
    $gtestText = Get-Content -LiteralPath $gtestPath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $statusHeaderText 'QElapsedTimer\s+m_rateTimer' "StatusBar must track rate timing") -and $ok
    $ok = (Test-ContentPattern $statusText 'm_portLabel\s*=\s*new\s+QLabel\s*\(\s*tr\s*\(' "StatusBar must show disconnected by default") -and $ok
    $ok = (Test-ContentPattern $statusText 'm_counterLabel\s*=\s*new\s+QLabel\s*\(\s*tr\s*\(' "StatusBar must initialize RX/TX counters") -and $ok
    $ok = (Test-ContentPattern $statusText 'm_logLabel\s*=\s*new\s+QLabel\s*\(\s*tr\s*\(' "StatusBar must show log status") -and $ok
    $ok = (Test-ContentPattern $statusText '#a6e3a1' "StatusBar connected state must use success color") -and $ok
    $ok = (Test-ContentPattern $statusText '#f38ba8' "StatusBar disconnected/error state must use error color") -and $ok
    $ok = (Test-ContentPattern $statusText 'KB/s' "StatusBar must show RX/TX rates in KB/s") -and $ok
    $ok = (Test-ContentPattern $statusText 'receivedBytes\s*-\s*m_lastReceivedBytes' "StatusBar must compute RX delta rate") -and $ok
    $ok = (Test-ContentPattern $statusText 'sentBytes\s*-\s*m_lastSentBytes' "StatusBar must compute TX delta rate") -and $ok
    $ok = (Test-ContentPattern $statusText 'showMessage\s*\(\s*message\s*,\s*5000\s*\)' "StatusBar errors must be visible for 5 seconds") -and $ok
    $ok = (Test-ContentPattern $sessionText 'SerialPort::errorOccurred,\s*m_statusBar,\s*&StatusBar::showError' "SessionView must route serial errors to status bar") -and $ok
    $ok = (Test-ContentPattern $sessionText 'DataLogger::statusChanged,\s*m_statusBar,\s*&StatusBar::setLogStatus' "SessionView must route logger status to status bar") -and $ok
    $ok = (Test-ContentPattern $sessionText 'm_statusBar->setPortStatus\s*\(' "SessionView must update port status") -and $ok
    $ok = (Test-ContentPattern $sessionText 'm_statusBar->setCounters\s*\(\s*m_receivedBytes\s*,\s*m_sentBytes\s*\)' "SessionView must update RX/TX counters") -and $ok
    $ok = (Test-ContentPattern $mainWindowText 'setStatusBar\s*\(\s*m_statusBar\s*\)' "MainWindow must install StatusBar") -and $ok
    $ok = (Test-ContentPattern $mainWindowText 'memoryUsageChanged[\s\S]*setLogStatus' "MainWindow must show memory usage in the status bar") -and $ok
    $ok = (Test-ContentPattern $mainWindowText 'memoryLimitExceeded[\s\S]*compactLargestSession[\s\S]*setLogStatus' "MainWindow must show memory compaction status") -and $ok
    foreach ($pattern in @("COM7", "setCounters(1024, 2048)", "KB/s", "showError")) {
        $ok = (Test-ContentPattern $testText ([regex]::Escape($pattern)) "fallback status bar test must cover $pattern") -and $ok
        $ok = (Test-ContentPattern $gtestText ([regex]::Escape($pattern)) "GoogleTest status bar test must cover $pattern") -and $ok
    }

    Write-Status "STATUS_BAR_POLICY_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-MultiSessionPolicy {
    $tabManagerPath = Join-Path $projectRoot "src\ui\TabManager.cpp"
    $tabManagerHeaderPath = Join-Path $projectRoot "src\ui\TabManager.h"
    $testPath = Join-Path $projectRoot "tests\test_tab_manager.cpp"
    $gtestPath = Join-Path $projectRoot "tests\gtest_tab_manager.cpp"
    if (!(Test-Path -LiteralPath $tabManagerPath) -or
        !(Test-Path -LiteralPath $tabManagerHeaderPath) -or
        !(Test-Path -LiteralPath $testPath) -or
        !(Test-Path -LiteralPath $gtestPath)) {
        Write-Status "MULTI_SESSION_POLICY_STATUS" "missing"
        Add-Failure "TabManager or tab manager tests are missing"
        return
    }

    $tabManagerText = Get-Content -LiteralPath $tabManagerPath -Raw
    $tabManagerHeaderText = Get-Content -LiteralPath $tabManagerHeaderPath -Raw
    $testText = Get-Content -LiteralPath $testPath -Raw
    $gtestText = Get-Content -LiteralPath $gtestPath -Raw
    $ok = $true
    $ok = (Test-ContentPattern $tabManagerText 'setTabsClosable\s*\(\s*true\s*\)' "TabManager tabs must be closable") -and $ok
    $ok = (Test-ContentPattern $tabManagerText 'setMovable\s*\(\s*true\s*\)' "TabManager tabs must be draggable/reorderable") -and $ok
    $ok = (Test-ContentPattern $tabManagerText 'tabBarDoubleClicked[\s\S]*&TabManager::detachSession' "TabManager must detach tabs by double-click") -and $ok
    $ok = (Test-ContentPattern $tabManagerText 'new\s+SessionView\s*\(\s*m_statusBar\s*,\s*this\s*\)' "Each tab must create an independent SessionView") -and $ok
    $ok = (Test-ContentPattern $tabManagerText 'count\s*\(\s*\)\s*<=\s*1' "TabManager must protect the last remaining session") -and $ok
    $ok = (Test-ContentPattern $tabManagerText 'new\s+QMainWindow\s*\(\s*\)' "TabManager detach must create a standalone window") -and $ok
    $ok = (Test-ContentPattern $tabManagerText 'setCentralWidget\s*\(\s*page\s*\)' "Detached window must own the session widget") -and $ok
    $ok = (Test-ContentPattern $tabManagerHeaderText 'void\s+addSession\s*\(\s*\)' "TabManager must expose addSession") -and $ok
    foreach ($pattern in @("manager.addSession();", "assert(manager.count() == 5)", "manager.tabText(4)", "manager.detachSession(1)", "detachedWindow->centralWidget")) {
        $ok = (Test-ContentPattern $testText ([regex]::Escape($pattern)) "fallback tab test must cover multi-session behavior: $pattern") -and $ok
    }
    foreach ($pattern in @("manager.addSession();", "ASSERT_EQ(manager.count(), 5)", "manager.tabText(4)", "manager.detachSession(1)", "detachedWindow->centralWidget")) {
        $ok = (Test-ContentPattern $gtestText ([regex]::Escape($pattern)) "GoogleTest tab test must cover multi-session behavior: $pattern") -and $ok
    }

    Write-Status "MULTI_SESSION_POLICY_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
}

function Test-LayerIncludeBoundary {
    param(
        [string]$Name,
        [string]$Directory,
        [string]$Pattern,
        [string]$FailureMessage
    )

    $path = Join-Path $projectRoot $Directory
    $matches = Get-ChildItem -LiteralPath $path -Recurse -File |
        Where-Object { $_.Extension -in @(".cpp", ".h") } |
        Select-String -Pattern $Pattern
    if ($null -eq $matches) {
        Write-Status $Name "ok"
        return
    }

    Write-Status $Name "failed"
    foreach ($match in $matches) {
        Write-Output "$Name`_MATCH=$($match.Path):$($match.LineNumber):$($match.Line.Trim())"
    }
    Add-Failure $FailureMessage
}

function Test-SourceFileLength {
    $tooLong = @(Get-SourceFiles | ForEach-Object {
        $lineCount = (Get-Content -LiteralPath $_.FullName | Measure-Object -Line).Lines
        if ($lineCount -gt 800) {
            [PSCustomObject]@{ Path = $_.FullName; Lines = $lineCount }
        }
    })

    if ($tooLong.Count -eq 0) {
        Write-Status "SOURCE_FILE_LENGTH_STATUS" "ok"
        return
    }

    Write-Status "SOURCE_FILE_LENGTH_STATUS" "failed"
    foreach ($entry in $tooLong) {
        Write-Output "SOURCE_FILE_LENGTH_MATCH=$($entry.Path):$($entry.Lines)"
    }
    Add-Failure "source files exceed 800 lines"
}

function Test-SourceFunctionLength {
    $violations = New-Object System.Collections.Generic.List[object]
    foreach ($file in Get-SourceFiles) {
        $lines = Get-Content -LiteralPath $file.FullName
        for ($i = 0; $i -lt $lines.Count; ++$i) {
            $line = $lines[$i].Trim()
            if ($line -match '^(if|for|while|switch|catch|else)\b') {
                continue
            }
            if ($line -notmatch '\)\s*(const\s*)?(noexcept\s*)?(override\s*)?(final\s*)?(->\s*[^\{]+)?\s*(\{|$)') {
                continue
            }

            $openLine = $i
            if ($line -notmatch '\{\s*$') {
                if ($i + 1 -ge $lines.Count -or $lines[$i + 1].Trim() -ne "{") {
                    continue
                }
                $openLine = $i + 1
            }

            $depth = 0
            for ($j = $openLine; $j -lt $lines.Count; ++$j) {
                $text = $lines[$j]
                $depth += ([regex]::Matches($text, '\{')).Count
                $depth -= ([regex]::Matches($text, '\}')).Count
                if ($depth -eq 0 -and $j -gt $openLine) {
                    $length = $j - $openLine + 1
                    if ($length -gt 50) {
                        $violations.Add([PSCustomObject]@{
                            Path = $file.FullName
                            Line = $openLine + 1
                            Length = $length
                            Signature = $line
                        }) | Out-Null
                    }
                    break
                }
            }
        }
    }

    if ($violations.Count -eq 0) {
        Write-Status "SOURCE_FUNCTION_LENGTH_STATUS" "ok"
        return
    }

    Write-Status "SOURCE_FUNCTION_LENGTH_STATUS" "failed"
    foreach ($entry in $violations) {
        Write-Output "SOURCE_FUNCTION_LENGTH_MATCH=$($entry.Path):$($entry.Line):$($entry.Length):$($entry.Signature)"
    }
    Add-Failure "source functions exceed 50 lines"
}

function Test-SourceWhitespace {
    $matches = Get-SourceFiles | Select-String -Pattern "`t|\s+$"
    if ($null -eq $matches) {
        Write-Status "SOURCE_WHITESPACE_STATUS" "ok"
        return
    }

    Write-Status "SOURCE_WHITESPACE_STATUS" "failed"
    foreach ($match in $matches) {
        Write-Output "SOURCE_WHITESPACE_MATCH=$($match.Path):$($match.LineNumber)"
    }
    Add-Failure "source contains tabs or trailing whitespace"
}

function Test-SourceFinalNewline {
    $missing = @(Get-SourceFiles | Where-Object {
        $bytes = [System.IO.File]::ReadAllBytes($_.FullName)
        $bytes.Length -eq 0 -or $bytes[$bytes.Length - 1] -ne 10
    })

    if ($missing.Count -eq 0) {
        Write-Status "SOURCE_FINAL_NEWLINE_STATUS" "ok"
        return
    }

    Write-Status "SOURCE_FINAL_NEWLINE_STATUS" "failed"
    foreach ($file in $missing) {
        Write-Output "SOURCE_FINAL_NEWLINE_MATCH=$($file.FullName)"
    }
    Add-Failure "source files must end with a newline"
}

Test-HeaderPragmaOnce
Test-HeaderUsingNamespace
Test-CMakeSourceManifest
Test-CMakeProjectConfig
Test-TestSourceManifest
Test-CompletionAudit
Test-PackagedSmokePolicy
Test-ExternalAcceptanceDocs
Test-ThemeResources
Test-ThemePolicy
Test-QMakeProjectAbsent
Test-MacroForbiddenApi
Test-MacroSafetyPolicy
Test-ConfigurationPersistence
Test-DataLoggerPolicy
Test-SendPolicy
Test-QuickSendPolicy
Test-ReceivePolicy
Test-WaveformPolicy
Test-ProtocolPolicy
Test-SerialPolicy
Test-ShortcutPolicy
Test-MemoryWatchdogPolicy
Test-StatusBarPolicy
Test-MultiSessionPolicy
Test-LayerIncludeBoundary "CORE_UI_DEPENDENCY_STATUS" "src\core" '#include\s+[<"]ui/' `
    "core layer must not include ui layer"
Test-LayerIncludeBoundary "UTIL_UPPER_LAYER_DEPENDENCY_STATUS" "src\util" '#include\s+[<"](ui|core|app)/' `
    "util layer must not include app, core, or ui layers"
Test-SourceFileLength
Test-SourceFunctionLength
Test-SourceWhitespace
Test-SourceFinalNewline
Test-SourcePatternAbsent "SOURCE_DEBUG_OUTPUT_STATUS" 'qDebug\s*\(|std::cout|std::cerr' `
    "source contains debug console output"
Test-SourcePatternAbsent "SOURCE_HARDCODED_PATH_STATUS" '[A-Za-z]:\\' `
    "source contains hardcoded Windows drive paths"
Test-SourcePatternAbsent "SOURCE_COMMENTED_CODE_STATUS" '^\s*//\s*(if|for|while|return|connect|emit|class|struct)\b' `
    "source appears to contain commented-out code"
Test-SourcePatternAbsent "SOURCE_DOXYGEN_COMMENT_STATUS" '/\*\*|///|//!' `
    "source contains Doxygen-style comments"
Test-SourcePatternAbsent "SOURCE_SERIAL_ONLY_STATUS" '\b(QTcpSocket|QTcpServer|QUdpSocket|QNetworkAccessManager|QNetworkRequest|QBluetooth|QBluetoothSocket|QBluetoothDeviceDiscoveryAgent|QHid|hidapi|HID)\b' `
    "source contains non-serial communication APIs"
Test-SourcePatternAbsent "SOURCE_QSERIALPORT_ONLY_STATUS" 'boost::asio|asio::serial_port|\b(CreateFileA|CreateFileW|ReadFile|WriteFile|GetCommState|SetCommState|DCB|COMMTIMEOUTS|termios|libserialport|serialib)\b' `
    "source contains serial APIs outside QSerialPort"
Test-SourcePatternAbsent "QT_OLD_SIGNAL_SLOT_STATUS" '\bSIGNAL\s*\(|\bSLOT\s*\(' `
    "source contains old SIGNAL/SLOT macro connections"
Test-SourcePatternAbsent "QT_THREAD_RUN_STATUS" 'QThread::run|void\s+run\s*\(\s*\)\s*(override)?' `
    "source contains QThread::run-style thread implementation"

$ctest = Get-Command ctest.exe -ErrorAction SilentlyContinue
if ($null -eq $ctest) {
    $ctest = Get-Command ctest -ErrorAction SilentlyContinue
}
if ($null -eq $ctest) {
    Write-Status "CTEST_STATUS" "missing"
    Add-Failure "ctest is not available on PATH"
} elseif (!(Test-Path -LiteralPath $buildPath)) {
    Write-Status "CTEST_STATUS" "missing-build-dir" $buildPath
    Add-Failure "build directory is missing: $buildPath"
} else {
    & $ctest.Source --test-dir $buildPath --output-on-failure
    if ($LASTEXITCODE -eq 0) {
        Write-Status "CTEST_STATUS" "ok"
    } else {
        Write-Status "CTEST_STATUS" "failed" "exit=$LASTEXITCODE"
        Add-Failure "ctest failed with exit code $LASTEXITCODE"
    }
}

$requiredPackageFiles = @(
    "ComAssistant.exe",
    "Qt6Core.dll",
    "Qt6Widgets.dll",
    "Qt6Qml.dll",
    "Qt6SerialPort.dll",
    "scripts\example.js",
    "manifest.json",
    "README.txt"
)
foreach ($file in $requiredPackageFiles) {
    $path = Join-Path $packagePath $file
    if (Test-Path -LiteralPath $path) {
        Write-Status "PACKAGE_FILE_$file" "found"
    } else {
        Write-Status "PACKAGE_FILE_$file" "missing"
        Add-Failure "package file is missing: $file"
    }
}

$manifestPath = Join-Path $packagePath "manifest.json"
if (Test-Path -LiteralPath $manifestPath) {
    $manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $manifestOk = $true
    foreach ($file in @("ComAssistant.exe", "Qt6Core.dll", "Qt6Widgets.dll", "Qt6Qml.dll", "Qt6SerialPort.dll", "scripts/example.js", "README.txt")) {
        $entry = @($manifest.files | Where-Object { $_.path -eq $file }) | Select-Object -First 1
        $filePath = Join-Path $packagePath ($file.Replace('/', '\'))
        if ($null -eq $entry -or !(Test-Path -LiteralPath $filePath)) {
            $manifestOk = $false
            Add-Failure "package manifest is missing entry or file: $file"
            continue
        }

        $actualHash = (Get-FileHash -LiteralPath $filePath -Algorithm SHA256).Hash
        $actualBytes = (Get-Item -LiteralPath $filePath).Length
        if ($entry.sha256 -ne $actualHash -or [int64]$entry.bytes -ne $actualBytes) {
            $manifestOk = $false
            Add-Failure "package manifest hash/size mismatch: $file"
        }
    }
    Write-Status "PACKAGE_MANIFEST_STATUS" ($(if ($manifestOk) { "ok" } else { "failed" }))
} else {
    Write-Status "PACKAGE_MANIFEST_STATUS" "missing"
    Add-Failure "package manifest.json is missing"
}

$buildExePath = Join-Path $buildPath "ComAssistant.exe"
if (!(Test-Path -LiteralPath $buildExePath)) {
    $buildExePath = Join-Path $buildPath "Release\ComAssistant.exe"
}
$exePath = Join-Path $packagePath "ComAssistant.exe"
if ((Test-Path -LiteralPath $buildExePath) -and (Test-Path -LiteralPath $exePath)) {
    $buildHash = (Get-FileHash -LiteralPath $buildExePath -Algorithm SHA256).Hash
    $packageHash = (Get-FileHash -LiteralPath $exePath -Algorithm SHA256).Hash
    if ($buildHash -eq $packageHash) {
        Write-Status "PACKAGE_FRESHNESS_STATUS" "ok"
    } else {
        Write-Status "PACKAGE_FRESHNESS_STATUS" "failed"
        Add-Failure "packaged ComAssistant.exe does not match the current build executable"
    }
} elseif (!(Test-Path -LiteralPath $buildExePath)) {
    Write-Status "PACKAGE_FRESHNESS_STATUS" "missing-build-exe"
    Add-Failure "cannot verify package freshness because build ComAssistant.exe is missing"
} else {
    Write-Status "PACKAGE_FRESHNESS_STATUS" "missing-package-exe"
    Add-Failure "cannot verify package freshness because packaged ComAssistant.exe is missing"
}

$runtimeConfigPath = Join-Path $packagePath "ComAssistant.json"
$runtimeLogsPath = Join-Path $packagePath "logs"
Remove-Item -LiteralPath $runtimeConfigPath -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath $runtimeLogsPath -Recurse -Force -ErrorAction SilentlyContinue
if (Test-Path -LiteralPath $exePath) {
    $process = Start-Process -FilePath $exePath -ArgumentList "--smoke-test" `
        -WorkingDirectory $packagePath -WindowStyle Hidden -Wait -PassThru
    if ($process.ExitCode -eq 0) {
        Write-Status "PACKAGED_SMOKE_STATUS" "ok"
    } else {
        Write-Status "PACKAGED_SMOKE_STATUS" "failed" "exit=$($process.ExitCode)"
        Add-Failure "packaged smoke test failed with exit code $($process.ExitCode)"
    }
} else {
    Write-Status "PACKAGED_SMOKE_STATUS" "missing-exe"
    Add-Failure "cannot run packaged smoke test because ComAssistant.exe is missing"
}

$runtimeArtifacts = @()
if (Test-Path -LiteralPath $runtimeConfigPath) {
    $runtimeArtifacts += $runtimeConfigPath
}
if (Test-Path -LiteralPath $runtimeLogsPath) {
    $runtimeArtifacts += $runtimeLogsPath
}
if ($runtimeArtifacts.Count -eq 0) {
    Write-Status "PACKAGED_RUNTIME_ARTIFACT_STATUS" "ok"
} else {
    Write-Status "PACKAGED_RUNTIME_ARTIFACT_STATUS" "cleaned"
    foreach ($artifact in $runtimeArtifacts) {
        Write-Output "PACKAGED_RUNTIME_ARTIFACT=$artifact"
        Remove-Item -LiteralPath $artifact -Recurse -Force -ErrorAction SilentlyContinue
    }
}

$innoTemplate = Join-Path $projectRoot "packaging\ComAssistant.iss"
if (Test-Path -LiteralPath $innoTemplate) {
    $content = Get-Content -LiteralPath $innoTemplate -Raw
    $ok = $true
    $ok = (Test-ContentPattern $content '(?m)^\[Setup\]' "Inno template is missing [Setup]") -and $ok
    $ok = (Test-ContentPattern $content '(?m)^\[Files\]' "Inno template is missing [Files]") -and $ok
    $ok = (Test-ContentPattern $content '(?m)^\[Icons\]' "Inno template is missing [Icons]") -and $ok
    $ok = (Test-ContentPattern $content '(?m)^\[Run\]' "Inno template is missing [Run]") -and $ok
    $ok = (Test-ContentPattern $content 'SourceDir\s+"?\.\.\\dist\\ComAssistant"?' "Inno template does not source dist\ComAssistant") -and $ok
    $ok = (Test-ContentPattern $content 'ComAssistant\.exe' "Inno template does not reference ComAssistant.exe") -and $ok
    $ok = (Test-ContentPattern $content 'OutputDir=\.{2}\\dist' "Inno template does not output to dist") -and $ok
    Write-Status "INNO_TEMPLATE_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
} else {
    Write-Status "INNO_TEMPLATE_STATUS" "missing"
    Add-Failure "Inno Setup template is missing"
}

$nsisTemplate = Join-Path $projectRoot "packaging\ComAssistant.nsi"
if (Test-Path -LiteralPath $nsisTemplate) {
    $content = Get-Content -LiteralPath $nsisTemplate -Raw
    $ok = $true
    $ok = (Test-ContentPattern $content '!define\s+SOURCE_DIR\s+"\.\.\\dist\\ComAssistant"' "NSIS template does not source dist\ComAssistant") -and $ok
    $ok = (Test-ContentPattern $content 'OutFile\s+"\.\.\\dist\\ComAssistantSetup\.exe"' "NSIS template does not output to dist") -and $ok
    $ok = (Test-ContentPattern $content 'File\s+/r\s+"\$\{SOURCE_DIR\}\\\*"' "NSIS template does not include package contents") -and $ok
    $ok = (Test-ContentPattern $content 'ComAssistant\.exe' "NSIS template does not reference ComAssistant.exe") -and $ok
    $ok = (Test-ContentPattern $content 'WriteUninstaller' "NSIS template is missing uninstaller creation") -and $ok
    $ok = (Test-ContentPattern $content 'Section\s+"Uninstall"' "NSIS template is missing uninstall section") -and $ok
    Write-Status "NSIS_TEMPLATE_STATUS" ($(if ($ok) { "ok" } else { "failed" }))
} else {
    Write-Status "NSIS_TEMPLATE_STATUS" "missing"
    Add-Failure "NSIS template is missing"
}

$inno = Get-Command iscc.exe -ErrorAction SilentlyContinue
if ($null -eq $inno) {
    $inno = Get-Command iscc -ErrorAction SilentlyContinue
}
$nsis = Get-Command makensis.exe -ErrorAction SilentlyContinue
if ($null -eq $nsis) {
    $nsis = Get-Command makensis -ErrorAction SilentlyContinue
}
if ($null -ne $inno -or $null -ne $nsis) {
    Write-Status "INSTALLER_TOOL_STATUS" "found"
    if ($null -ne $inno) {
        Write-Status "INNO_PATH" $inno.Source
    }
    if ($null -ne $nsis) {
        Write-Status "NSIS_PATH" $nsis.Source
    }
} else {
    Write-Status "INSTALLER_TOOL_STATUS" "missing"
    Add-ExternalMissing "installer compiler is missing: install Inno Setup iscc or NSIS makensis"
}

$installerArtifact = Join-Path $projectRoot "dist\ComAssistantSetup.exe"
if ($null -ne $inno -or $null -ne $nsis) {
    if (Test-Path -LiteralPath $installerArtifact) {
        Write-Status "INSTALLER_ARTIFACT_STATUS" "ok" $installerArtifact
    } else {
        Write-Status "INSTALLER_ARTIFACT_STATUS" "missing" $installerArtifact
        Add-ExternalMissing "installer compiler is available but dist\ComAssistantSetup.exe is missing; run package.ps1 -Installer Auto"
    }
} else {
    Write-Status "INSTALLER_ARTIFACT_STATUS" "skipped" "installer compiler missing"
}

$msvcScript = Join-Path $projectRoot "scripts\check-msvc.ps1"
$msvcOutput = @(& powershell.exe -NoProfile -ExecutionPolicy Bypass -File $msvcScript -QtPrefix $MsvcQtPrefix)
foreach ($line in $msvcOutput) {
    Write-Output $line
}
$hasVs = ($msvcOutput | Where-Object { $_ -eq "MSVC_STATUS=vs-found" }).Count -gt 0
$hasCl = ($msvcOutput | Where-Object { $_ -eq "CL_STATUS=found" }).Count -gt 0
$hasMsvcQt = ($msvcOutput | Where-Object { $_ -eq "QT_MSVC_KIT=found" }).Count -gt 0
if ($hasVs -and $hasCl) {
    Write-Status "MSVC_TOOLCHAIN_STATUS" "ok"
} else {
    Write-Status "MSVC_TOOLCHAIN_STATUS" "missing"
    Add-ExternalMissing "MSVC 2022 x64 compiler tools are missing or not on PATH"
}
if ($hasMsvcQt) {
    Write-Status "MSVC_QT_KIT_STATUS" "ok" $MsvcQtPrefix
} else {
    Write-Status "MSVC_QT_KIT_STATUS" "missing" $MsvcQtPrefix
    Add-ExternalMissing "Qt MSVC kit is missing or incomplete: $MsvcQtPrefix"
}
if ($RequireExternal -and $hasVs -and $hasCl -and $hasMsvcQt) {
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $msvcScript -QtPrefix $MsvcQtPrefix -ConfigureProbe
    if ($LASTEXITCODE -eq 0) {
        Write-Status "MSVC_CONFIGURE_STATUS" "ok"
    } else {
        Write-Status "MSVC_CONFIGURE_STATUS" "failed" "exit=$LASTEXITCODE"
        Add-ExternalMissing "MSVC Visual Studio generator configure probe failed with exit code $LASTEXITCODE"
    }
} else {
    Write-Status "MSVC_CONFIGURE_STATUS" "skipped" "requires -RequireExternal and available MSVC tools"
}

$rxPort = [Environment]::GetEnvironmentVariable("COM_ASSISTANT_LOOPBACK_RX")
$txPort = [Environment]::GetEnvironmentVariable("COM_ASSISTANT_LOOPBACK_TX")
if ([string]::IsNullOrWhiteSpace($rxPort) -or [string]::IsNullOrWhiteSpace($txPort)) {
    Write-Status "LOOPBACK_ENV_STATUS" "missing"
    Write-Status "LOOPBACK_TEST_STATUS" "skipped" "loopback ports missing"
    Add-ExternalMissing "loopback ports are not configured: set COM_ASSISTANT_LOOPBACK_RX and COM_ASSISTANT_LOOPBACK_TX"
} else {
    Write-Status "LOOPBACK_ENV_STATUS" "configured" "rx=$rxPort tx=$txPort"
    $loopbackScript = Join-Path $projectRoot "scripts\run-loopback-test.ps1"
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $loopbackScript -BuildDir $buildPath
    if ($LASTEXITCODE -eq 0) {
        Write-Status "LOOPBACK_TEST_STATUS" "ok"
    } else {
        Write-Status "LOOPBACK_TEST_STATUS" "failed" "exit=$LASTEXITCODE"
        Add-ExternalMissing "loopback transfer test failed with exit code $LASTEXITCODE"
    }
}

if ($externalMissing.Count -gt 0) {
    foreach ($message in $externalMissing) {
        Write-Output "EXTERNAL_MISSING=$message"
    }
    if ($RequireExternal) {
        foreach ($message in $externalMissing) {
            Add-Failure $message
        }
    }
}

if ($failures.Count -gt 0) {
    foreach ($failure in $failures) {
        Write-Output "VERIFY_FAILURE=$failure"
    }
    exit 1
}

Write-Status "VERIFY_STATUS" "ok"
