cmake_minimum_required(VERSION 3.28)

project(ComAssistant VERSION 0.6.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOMOC_COMPILER_PREDEFINES OFF)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 QUIET COMPONENTS Core Widgets SerialPort Qml)
if(Qt6_FOUND)
    set(QT_PACKAGE Qt6)
else()
    if(Qt6Core_FOUND OR Qt6Widgets_FOUND OR Qt6Qml_FOUND)
        message(FATAL_ERROR
            "Qt 6 was found but one or more required modules are missing. "
            "Install Qt Serial Port for the same Qt kit, or configure without the partial Qt 6 prefix.")
    endif()
    find_package(Qt5 REQUIRED COMPONENTS Widgets SerialPort Qml)
    set(QT_PACKAGE Qt5)
endif()

set(COM_ASSISTANT_SOURCES
    src/main.cpp
    src/app/Application.cpp
    src/app/Application.h
    src/app/ThemeManager.cpp
    src/app/ThemeManager.h
    src/core/Configuration.cpp
    src/core/Configuration.h
    src/core/DataLogger.cpp
    src/core/DataLogger.h
    src/core/MacroEngine.cpp
    src/core/MacroEngine.h
    src/core/MemoryWatchdog.cpp
    src/core/MemoryWatchdog.h
    src/core/ProtocolParser.cpp
    src/core/ProtocolParser.h
    src/core/SerialPort.cpp
    src/core/SerialPort.h
    src/core/SerialTypes.h
    src/core/SessionRecorder.cpp
    src/core/SessionRecorder.h
    src/core/TestScenarioRunner.cpp
    src/core/TestScenarioRunner.h
    src/ui/MainWindow.cpp
    src/ui/MainWindow.h
    src/ui/AutoReplyView.cpp
    src/ui/AutoReplyView.h
    src/ui/AutoTestView.cpp
    src/ui/AutoTestView.h
    src/ui/MacroEditView.cpp
    src/ui/MacroEditView.h
    src/ui/ProtocolView.cpp
    src/ui/ProtocolView.h
    src/ui/ReceiveView.cpp
    src/ui/ReceiveView.h
    src/ui/SendView.cpp
    src/ui/SendView.h
    src/ui/SessionView.cpp
    src/ui/SessionView.h
    src/ui/StatusBar.cpp
    src/ui/StatusBar.h
    src/ui/TabManager.cpp
    src/ui/TabManager.h
    src/ui/WaveformView.cpp
    src/ui/WaveformView.h
    src/util/Constants.h
    src/util/HexUtils.cpp
    src/util/HexUtils.h
    res/resources.qrc
)

add_executable(ComAssistant WIN32 ${COM_ASSISTANT_SOURCES})
target_include_directories(ComAssistant PRIVATE src)
target_compile_definitions(ComAssistant PRIVATE PROJECT_VERSION="${PROJECT_VERSION}")
target_link_libraries(ComAssistant PRIVATE ${QT_PACKAGE}::Widgets ${QT_PACKAGE}::SerialPort ${QT_PACKAGE}::Qml)
if(WIN32)
    target_link_libraries(ComAssistant PRIVATE psapi)
endif()

enable_testing()
add_subdirectory(tests)
