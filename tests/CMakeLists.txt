set(COM_ASSISTANT_ENABLE_GTEST "AUTO" CACHE STRING "Use GoogleTest tests: AUTO, ON, or OFF")
set_property(CACHE COM_ASSISTANT_ENABLE_GTEST PROPERTY STRINGS AUTO ON OFF)

set(COM_ASSISTANT_TRY_GTEST OFF)
if(COM_ASSISTANT_ENABLE_GTEST STREQUAL "ON")
    set(COM_ASSISTANT_TRY_GTEST ON)
elseif(COM_ASSISTANT_ENABLE_GTEST STREQUAL "AUTO" AND MSVC)
    set(COM_ASSISTANT_TRY_GTEST ON)
endif()

if(COM_ASSISTANT_TRY_GTEST)
    find_package(GTest QUIET)
endif()

if(COM_ASSISTANT_TRY_GTEST AND GTest_FOUND)
    include(GoogleTest)
    message(STATUS "ComAssistant tests use GoogleTest.")

    add_executable(test_hex_utils
        gtest_hex_utils.cpp
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_hex_utils PRIVATE ../src)
    target_link_libraries(test_hex_utils PRIVATE ${QT_PACKAGE}::Core GTest::gtest_main)
    gtest_discover_tests(test_hex_utils)

    add_executable(test_protocol_parser
        gtest_protocol_parser.cpp
        ../src/core/ProtocolParser.cpp
        ../src/core/ProtocolParser.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_protocol_parser PRIVATE ../src)
    target_link_libraries(test_protocol_parser PRIVATE ${QT_PACKAGE}::Core GTest::gtest_main)
    gtest_discover_tests(test_protocol_parser)

    add_executable(test_serial_port
        gtest_serial_port.cpp
    )
    target_include_directories(test_serial_port PRIVATE ../src)
    target_link_libraries(test_serial_port PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::SerialPort GTest::gtest_main)
    gtest_discover_tests(test_serial_port)

    add_executable(test_session_recorder
        gtest_session_recorder.cpp
        ../src/core/SessionRecorder.cpp
        ../src/core/SessionRecorder.h
    )
    target_include_directories(test_session_recorder PRIVATE ../src)
    target_link_libraries(test_session_recorder PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::SerialPort GTest::gtest_main)
    gtest_discover_tests(test_session_recorder)

    add_executable(test_auto_test_runner
        gtest_auto_test_runner.cpp
        ../src/core/TestScenarioRunner.cpp
        ../src/core/TestScenarioRunner.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_auto_test_runner PRIVATE ../src)
    target_link_libraries(test_auto_test_runner PRIVATE ${QT_PACKAGE}::Core GTest::gtest_main)
    gtest_discover_tests(test_auto_test_runner)

    add_executable(test_serial_loopback
        gtest_serial_loopback.cpp
        ../src/core/SerialPort.cpp
        ../src/core/SerialPort.h
    )
    target_include_directories(test_serial_loopback PRIVATE ../src)
    target_link_libraries(test_serial_loopback PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::SerialPort GTest::gtest_main)
    gtest_discover_tests(test_serial_loopback)

    add_executable(test_data_logger
        gtest_data_logger.cpp
        ../src/core/DataLogger.cpp
        ../src/core/DataLogger.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_data_logger PRIVATE ../src)
    target_link_libraries(test_data_logger PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::SerialPort GTest::gtest_main)
    gtest_discover_tests(test_data_logger)

    add_executable(test_configuration
        gtest_configuration.cpp
        ../src/core/Configuration.cpp
        ../src/core/Configuration.h
    )
    target_include_directories(test_configuration PRIVATE ../src)
    target_link_libraries(test_configuration PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::SerialPort GTest::gtest_main)
    gtest_discover_tests(test_configuration)

    add_executable(test_macro_engine
        gtest_macro_engine.cpp
        ../src/core/MacroEngine.cpp
        ../src/core/MacroEngine.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_macro_engine PRIVATE ../src)
    target_link_libraries(test_macro_engine PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Qml GTest::gtest_main)
    gtest_discover_tests(test_macro_engine)

    add_executable(test_send_receive_views
        gtest_send_receive_views.cpp
        ../src/ui/SendView.cpp
        ../src/ui/SendView.h
        ../src/ui/ReceiveView.cpp
        ../src/ui/ReceiveView.h
        ../src/ui/MacroEditView.cpp
        ../src/ui/MacroEditView.h
        ../src/core/Configuration.cpp
        ../src/core/Configuration.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_send_receive_views PRIVATE ../src)
    target_link_libraries(test_send_receive_views PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Widgets ${QT_PACKAGE}::SerialPort GTest::gtest)
    gtest_discover_tests(test_send_receive_views)

    add_executable(test_session_view
        gtest_session_view.cpp
        ../src/ui/SessionView.cpp
        ../src/ui/SessionView.h
        ../src/ui/StatusBar.cpp
        ../src/ui/StatusBar.h
        ../src/ui/AutoReplyView.cpp
        ../src/ui/AutoReplyView.h
        ../src/ui/AutoTestView.cpp
        ../src/ui/AutoTestView.h
        ../src/ui/ReceiveView.cpp
        ../src/ui/ReceiveView.h
        ../src/ui/SendView.cpp
        ../src/ui/SendView.h
        ../src/ui/ProtocolView.cpp
        ../src/ui/ProtocolView.h
        ../src/ui/MacroEditView.cpp
        ../src/ui/MacroEditView.h
        ../src/ui/WaveformView.cpp
        ../src/ui/WaveformView.h
        ../src/core/SerialPort.cpp
        ../src/core/SerialPort.h
        ../src/core/SessionRecorder.cpp
        ../src/core/SessionRecorder.h
        ../src/core/TestScenarioRunner.cpp
        ../src/core/TestScenarioRunner.h
        ../src/core/DataLogger.cpp
        ../src/core/DataLogger.h
        ../src/core/MacroEngine.cpp
        ../src/core/MacroEngine.h
        ../src/core/Configuration.cpp
        ../src/core/Configuration.h
        ../src/core/ProtocolParser.cpp
        ../src/core/ProtocolParser.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_session_view PRIVATE ../src)
    target_link_libraries(test_session_view PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Widgets ${QT_PACKAGE}::SerialPort ${QT_PACKAGE}::Qml GTest::gtest)
    if(WIN32)
        target_link_libraries(test_session_view PRIVATE psapi)
    endif()
    gtest_discover_tests(test_session_view)

    add_executable(test_waveform_view
        gtest_waveform_view.cpp
        ../src/ui/WaveformView.cpp
        ../src/ui/WaveformView.h
    )
    target_include_directories(test_waveform_view PRIVATE ../src)
    target_link_libraries(test_waveform_view PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Widgets GTest::gtest)
    gtest_discover_tests(test_waveform_view)

    add_executable(test_status_bar
        gtest_status_bar.cpp
        ../src/ui/StatusBar.cpp
        ../src/ui/StatusBar.h
    )
    target_include_directories(test_status_bar PRIVATE ../src)
    target_link_libraries(test_status_bar PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Widgets GTest::gtest)
    gtest_discover_tests(test_status_bar)

    add_executable(test_protocol_view
        gtest_protocol_view.cpp
        ../src/ui/ProtocolView.cpp
        ../src/ui/ProtocolView.h
        ../src/core/ProtocolParser.cpp
        ../src/core/ProtocolParser.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_protocol_view PRIVATE ../src)
    target_link_libraries(test_protocol_view PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Widgets GTest::gtest)
    gtest_discover_tests(test_protocol_view)

    add_executable(test_tab_manager
        gtest_tab_manager.cpp
        ../src/ui/TabManager.cpp
        ../src/ui/TabManager.h
        ../src/ui/SessionView.cpp
        ../src/ui/SessionView.h
        ../src/ui/StatusBar.cpp
        ../src/ui/StatusBar.h
        ../src/ui/AutoReplyView.cpp
        ../src/ui/AutoReplyView.h
        ../src/ui/AutoTestView.cpp
        ../src/ui/AutoTestView.h
        ../src/ui/ReceiveView.cpp
        ../src/ui/ReceiveView.h
        ../src/ui/SendView.cpp
        ../src/ui/SendView.h
        ../src/ui/ProtocolView.cpp
        ../src/ui/ProtocolView.h
        ../src/ui/MacroEditView.cpp
        ../src/ui/MacroEditView.h
        ../src/ui/WaveformView.cpp
        ../src/ui/WaveformView.h
        ../src/core/SerialPort.cpp
        ../src/core/SerialPort.h
        ../src/core/SessionRecorder.cpp
        ../src/core/SessionRecorder.h
        ../src/core/TestScenarioRunner.cpp
        ../src/core/TestScenarioRunner.h
        ../src/core/DataLogger.cpp
        ../src/core/DataLogger.h
        ../src/core/MacroEngine.cpp
        ../src/core/MacroEngine.h
        ../src/core/Configuration.cpp
        ../src/core/Configuration.h
        ../src/core/ProtocolParser.cpp
        ../src/core/ProtocolParser.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_tab_manager PRIVATE ../src)
    target_link_libraries(test_tab_manager PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Widgets ${QT_PACKAGE}::SerialPort ${QT_PACKAGE}::Qml GTest::gtest)
    if(WIN32)
        target_link_libraries(test_tab_manager PRIVATE psapi)
    endif()
    gtest_discover_tests(test_tab_manager)

    add_executable(test_main_window
        gtest_main_window.cpp
        ../src/app/Application.cpp
        ../src/app/Application.h
        ../src/app/ThemeManager.cpp
        ../src/app/ThemeManager.h
        ../src/ui/MainWindow.cpp
        ../src/ui/MainWindow.h
        ../src/ui/TabManager.cpp
        ../src/ui/TabManager.h
        ../src/ui/SessionView.cpp
        ../src/ui/SessionView.h
        ../src/ui/StatusBar.cpp
        ../src/ui/StatusBar.h
        ../src/ui/AutoReplyView.cpp
        ../src/ui/AutoReplyView.h
        ../src/ui/AutoTestView.cpp
        ../src/ui/AutoTestView.h
        ../src/ui/ReceiveView.cpp
        ../src/ui/ReceiveView.h
        ../src/ui/SendView.cpp
        ../src/ui/SendView.h
        ../src/ui/ProtocolView.cpp
        ../src/ui/ProtocolView.h
        ../src/ui/MacroEditView.cpp
        ../src/ui/MacroEditView.h
        ../src/ui/WaveformView.cpp
        ../src/ui/WaveformView.h
        ../src/core/SerialPort.cpp
        ../src/core/SerialPort.h
        ../src/core/SessionRecorder.cpp
        ../src/core/SessionRecorder.h
        ../src/core/TestScenarioRunner.cpp
        ../src/core/TestScenarioRunner.h
        ../src/core/DataLogger.cpp
        ../src/core/DataLogger.h
        ../src/core/MacroEngine.cpp
        ../src/core/MacroEngine.h
        ../src/core/Configuration.cpp
        ../src/core/Configuration.h
        ../src/core/MemoryWatchdog.cpp
        ../src/core/MemoryWatchdog.h
        ../src/core/ProtocolParser.cpp
        ../src/core/ProtocolParser.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
        ../res/resources.qrc
    )
    target_include_directories(test_main_window PRIVATE ../src)
    target_compile_definitions(test_main_window PRIVATE PROJECT_VERSION="${PROJECT_VERSION}")
    target_link_libraries(test_main_window PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Widgets ${QT_PACKAGE}::SerialPort ${QT_PACKAGE}::Qml GTest::gtest)
    if(WIN32)
        target_link_libraries(test_main_window PRIVATE psapi)
    endif()
    gtest_discover_tests(test_main_window)

    add_executable(test_memory_watchdog
        gtest_memory_watchdog.cpp
        ../src/core/MemoryWatchdog.cpp
        ../src/core/MemoryWatchdog.h
    )
    target_include_directories(test_memory_watchdog PRIVATE ../src)
    target_link_libraries(test_memory_watchdog PRIVATE ${QT_PACKAGE}::Core GTest::gtest_main)
    if(WIN32)
        target_link_libraries(test_memory_watchdog PRIVATE psapi)
    endif()
    gtest_discover_tests(test_memory_watchdog)

    if(MSVC)
        foreach(test_target
                test_data_logger
                test_main_window
                test_memory_watchdog
                test_protocol_view
                test_session_view
                test_status_bar
                test_waveform_view)
            target_compile_definitions(${test_target} PRIVATE _ALLOW_KEYWORD_MACROS)
        endforeach()
    endif()
else()
    message(STATUS "Using assert-based CTest fallback executables.")

    add_executable(test_hex_utils
        test_hex_utils.cpp
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_hex_utils PRIVATE ../src)
    target_link_libraries(test_hex_utils PRIVATE ${QT_PACKAGE}::Core)
    add_test(NAME test_hex_utils COMMAND test_hex_utils)

    add_executable(test_protocol_parser
        test_protocol_parser.cpp
        ../src/core/ProtocolParser.cpp
        ../src/core/ProtocolParser.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_protocol_parser PRIVATE ../src)
    target_link_libraries(test_protocol_parser PRIVATE ${QT_PACKAGE}::Core)
    add_test(NAME test_protocol_parser COMMAND test_protocol_parser)

    add_executable(test_serial_port
        test_serial_port.cpp
    )
    target_include_directories(test_serial_port PRIVATE ../src)
    target_link_libraries(test_serial_port PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::SerialPort)
    add_test(NAME test_serial_port COMMAND test_serial_port)

    add_executable(test_session_recorder
        test_session_recorder.cpp
        ../src/core/SessionRecorder.cpp
        ../src/core/SessionRecorder.h
    )
    target_include_directories(test_session_recorder PRIVATE ../src)
    target_link_libraries(test_session_recorder PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::SerialPort)
    add_test(NAME test_session_recorder COMMAND test_session_recorder)

    add_executable(test_auto_test_runner
        test_auto_test_runner.cpp
        ../src/core/TestScenarioRunner.cpp
        ../src/core/TestScenarioRunner.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_auto_test_runner PRIVATE ../src)
    target_link_libraries(test_auto_test_runner PRIVATE ${QT_PACKAGE}::Core)
    add_test(NAME test_auto_test_runner COMMAND test_auto_test_runner)

    add_executable(test_serial_loopback
        test_serial_loopback.cpp
        ../src/core/SerialPort.cpp
        ../src/core/SerialPort.h
    )
    target_include_directories(test_serial_loopback PRIVATE ../src)
    target_link_libraries(test_serial_loopback PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::SerialPort)
    add_test(NAME test_serial_loopback COMMAND test_serial_loopback)

    add_executable(test_data_logger
        test_data_logger.cpp
        ../src/core/DataLogger.cpp
        ../src/core/DataLogger.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_data_logger PRIVATE ../src)
    target_link_libraries(test_data_logger PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::SerialPort)
    add_test(NAME test_data_logger COMMAND test_data_logger)

    add_executable(test_configuration
        test_configuration.cpp
        ../src/core/Configuration.cpp
        ../src/core/Configuration.h
    )
    target_include_directories(test_configuration PRIVATE ../src)
    target_link_libraries(test_configuration PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::SerialPort)
    add_test(NAME test_configuration COMMAND test_configuration)

    add_executable(test_macro_engine
        test_macro_engine.cpp
        ../src/core/MacroEngine.cpp
        ../src/core/MacroEngine.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_macro_engine PRIVATE ../src)
    target_link_libraries(test_macro_engine PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Qml)
    add_test(NAME test_macro_engine COMMAND test_macro_engine)

    add_executable(test_send_receive_views
        test_send_receive_views.cpp
        ../src/ui/SendView.cpp
        ../src/ui/SendView.h
        ../src/ui/ReceiveView.cpp
        ../src/ui/ReceiveView.h
        ../src/ui/MacroEditView.cpp
        ../src/ui/MacroEditView.h
        ../src/core/Configuration.cpp
        ../src/core/Configuration.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_send_receive_views PRIVATE ../src)
    target_link_libraries(test_send_receive_views PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Widgets ${QT_PACKAGE}::SerialPort)
    add_test(NAME test_send_receive_views COMMAND test_send_receive_views)

    add_executable(test_session_view
        test_session_view.cpp
        ../src/ui/SessionView.cpp
        ../src/ui/SessionView.h
        ../src/ui/StatusBar.cpp
        ../src/ui/StatusBar.h
        ../src/ui/AutoReplyView.cpp
        ../src/ui/AutoReplyView.h
        ../src/ui/AutoTestView.cpp
        ../src/ui/AutoTestView.h
        ../src/ui/ReceiveView.cpp
        ../src/ui/ReceiveView.h
        ../src/ui/SendView.cpp
        ../src/ui/SendView.h
        ../src/ui/ProtocolView.cpp
        ../src/ui/ProtocolView.h
        ../src/ui/MacroEditView.cpp
        ../src/ui/MacroEditView.h
        ../src/ui/WaveformView.cpp
        ../src/ui/WaveformView.h
        ../src/core/SerialPort.cpp
        ../src/core/SerialPort.h
        ../src/core/SessionRecorder.cpp
        ../src/core/SessionRecorder.h
        ../src/core/TestScenarioRunner.cpp
        ../src/core/TestScenarioRunner.h
        ../src/core/DataLogger.cpp
        ../src/core/DataLogger.h
        ../src/core/MacroEngine.cpp
        ../src/core/MacroEngine.h
        ../src/core/Configuration.cpp
        ../src/core/Configuration.h
        ../src/core/ProtocolParser.cpp
        ../src/core/ProtocolParser.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_session_view PRIVATE ../src)
    target_link_libraries(test_session_view PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Widgets ${QT_PACKAGE}::SerialPort ${QT_PACKAGE}::Qml)
    if(WIN32)
        target_link_libraries(test_session_view PRIVATE psapi)
    endif()
    add_test(NAME test_session_view COMMAND test_session_view)

    add_executable(test_waveform_view
        test_waveform_view.cpp
        ../src/ui/WaveformView.cpp
        ../src/ui/WaveformView.h
    )
    target_include_directories(test_waveform_view PRIVATE ../src)
    target_link_libraries(test_waveform_view PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Widgets)
    add_test(NAME test_waveform_view COMMAND test_waveform_view)

    add_executable(test_status_bar
        test_status_bar.cpp
        ../src/ui/StatusBar.cpp
        ../src/ui/StatusBar.h
    )
    target_include_directories(test_status_bar PRIVATE ../src)
    target_link_libraries(test_status_bar PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Widgets)
    add_test(NAME test_status_bar COMMAND test_status_bar)

    add_executable(test_protocol_view
        test_protocol_view.cpp
        ../src/ui/ProtocolView.cpp
        ../src/ui/ProtocolView.h
        ../src/core/ProtocolParser.cpp
        ../src/core/ProtocolParser.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_protocol_view PRIVATE ../src)
    target_link_libraries(test_protocol_view PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Widgets)
    add_test(NAME test_protocol_view COMMAND test_protocol_view)

    add_executable(test_tab_manager
        test_tab_manager.cpp
        ../src/ui/TabManager.cpp
        ../src/ui/TabManager.h
        ../src/ui/SessionView.cpp
        ../src/ui/SessionView.h
        ../src/ui/StatusBar.cpp
        ../src/ui/StatusBar.h
        ../src/ui/AutoReplyView.cpp
        ../src/ui/AutoReplyView.h
        ../src/ui/AutoTestView.cpp
        ../src/ui/AutoTestView.h
        ../src/ui/ReceiveView.cpp
        ../src/ui/ReceiveView.h
        ../src/ui/SendView.cpp
        ../src/ui/SendView.h
        ../src/ui/ProtocolView.cpp
        ../src/ui/ProtocolView.h
        ../src/ui/MacroEditView.cpp
        ../src/ui/MacroEditView.h
        ../src/ui/WaveformView.cpp
        ../src/ui/WaveformView.h
        ../src/core/SerialPort.cpp
        ../src/core/SerialPort.h
        ../src/core/SessionRecorder.cpp
        ../src/core/SessionRecorder.h
        ../src/core/TestScenarioRunner.cpp
        ../src/core/TestScenarioRunner.h
        ../src/core/DataLogger.cpp
        ../src/core/DataLogger.h
        ../src/core/MacroEngine.cpp
        ../src/core/MacroEngine.h
        ../src/core/Configuration.cpp
        ../src/core/Configuration.h
        ../src/core/ProtocolParser.cpp
        ../src/core/ProtocolParser.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
    )
    target_include_directories(test_tab_manager PRIVATE ../src)
    target_link_libraries(test_tab_manager PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Widgets ${QT_PACKAGE}::SerialPort ${QT_PACKAGE}::Qml)
    if(WIN32)
        target_link_libraries(test_tab_manager PRIVATE psapi)
    endif()
    add_test(NAME test_tab_manager COMMAND test_tab_manager)

    add_executable(test_main_window
        test_main_window.cpp
        ../src/app/Application.cpp
        ../src/app/Application.h
        ../src/app/ThemeManager.cpp
        ../src/app/ThemeManager.h
        ../src/ui/MainWindow.cpp
        ../src/ui/MainWindow.h
        ../src/ui/TabManager.cpp
        ../src/ui/TabManager.h
        ../src/ui/SessionView.cpp
        ../src/ui/SessionView.h
        ../src/ui/StatusBar.cpp
        ../src/ui/StatusBar.h
        ../src/ui/AutoReplyView.cpp
        ../src/ui/AutoReplyView.h
        ../src/ui/AutoTestView.cpp
        ../src/ui/AutoTestView.h
        ../src/ui/ReceiveView.cpp
        ../src/ui/ReceiveView.h
        ../src/ui/SendView.cpp
        ../src/ui/SendView.h
        ../src/ui/ProtocolView.cpp
        ../src/ui/ProtocolView.h
        ../src/ui/MacroEditView.cpp
        ../src/ui/MacroEditView.h
        ../src/ui/WaveformView.cpp
        ../src/ui/WaveformView.h
        ../src/core/SerialPort.cpp
        ../src/core/SerialPort.h
        ../src/core/SessionRecorder.cpp
        ../src/core/SessionRecorder.h
        ../src/core/TestScenarioRunner.cpp
        ../src/core/TestScenarioRunner.h
        ../src/core/DataLogger.cpp
        ../src/core/DataLogger.h
        ../src/core/MacroEngine.cpp
        ../src/core/MacroEngine.h
        ../src/core/Configuration.cpp
        ../src/core/Configuration.h
        ../src/core/MemoryWatchdog.cpp
        ../src/core/MemoryWatchdog.h
        ../src/core/ProtocolParser.cpp
        ../src/core/ProtocolParser.h
        ../src/util/HexUtils.cpp
        ../src/util/HexUtils.h
        ../res/resources.qrc
    )
    target_include_directories(test_main_window PRIVATE ../src)
    target_compile_definitions(test_main_window PRIVATE PROJECT_VERSION="${PROJECT_VERSION}")
    target_link_libraries(test_main_window PRIVATE ${QT_PACKAGE}::Core ${QT_PACKAGE}::Widgets ${QT_PACKAGE}::SerialPort ${QT_PACKAGE}::Qml)
    if(WIN32)
        target_link_libraries(test_main_window PRIVATE psapi)
    endif()
    add_test(NAME test_main_window COMMAND test_main_window)

    add_executable(test_memory_watchdog
        test_memory_watchdog.cpp
        ../src/core/MemoryWatchdog.cpp
        ../src/core/MemoryWatchdog.h
    )
    target_include_directories(test_memory_watchdog PRIVATE ../src)
    target_link_libraries(test_memory_watchdog PRIVATE ${QT_PACKAGE}::Core)
    if(WIN32)
        target_link_libraries(test_memory_watchdog PRIVATE psapi)
    endif()
    add_test(NAME test_memory_watchdog COMMAND test_memory_watchdog)
endif()
