#pragma once

#include <QWidget>

#include "core/DataLogger.h"
#include "core/MacroEngine.h"
#include "core/SerialPort.h"
#include "core/SessionRecorder.h"
#include "core/TestScenarioRunner.h"

class QComboBox;
class QPushButton;
class QSplitter;
class QTimer;
class QTabWidget;
class ReceiveView;
class ProtocolView;
class MacroEditView;
class AutoReplyView;
class AutoTestView;
class SendView;
class StatusBar;
class WaveformView;
class QGroupBox;

class SessionView : public QWidget
{
    Q_OBJECT

public:
    explicit SessionView(StatusBar *statusBar, QWidget *parent = nullptr);

    void refreshPorts();
    void saveSettings();
    int receiveTextLength() const;
    QString openButtonText() const;
    SendView *sendView() const;
    ReceiveView *receiveView() const;
    void setCurrentPortSettings(const PortSettings &settings);
    bool isRecordingSession() const;
    bool saveRecordingToPath(const QString &path, QString *errorMessage = nullptr) const;
    bool loadSessionFromPath(const QString &path, QString *errorMessage = nullptr);

public slots:
    void compactReceiveView();
    void showReceiveView();
    void showProtocolView();
    void showMacroView();
    void showAutoReplyView();
    void showAutoTestView();
    void showWaveformView();

private slots:
    void togglePort();
    void sendText(const QString &text, bool isHex);
    void onPortOpened(const QString &portName);
    void onPortClosed();
    void onDataReceived(const ReceivedFrame &frame);
    void onDataSent(const SendFrame &frame);
    void onSerialError(const QString &message);
    void toggleRecording();
    void saveRecording();
    void loadRecording();
    void runAutoTest(const QString &scenarioText);

private:
    void setupUi();
    void setupConnections();
    void setupSerialConnections();
    void setupMacroConnections();
    void setupShortcuts();
    QGroupBox *createPortGroup();
    PortSettings currentPortSettings() const;
    void applySavedSettings();
    void applySavedStopBits(QSerialPort::StopBits stopBits);
    void applySavedParity(QSerialPort::Parity parity);
    void applySavedFlowControl(QSerialPort::FlowControl flowControl);
    void updateCounters();
    void processAutoReply(const QByteArray &data);
    void sendTextInternal(const QString &text, bool isHex, bool saveHistory);
    void replayEvent(const SessionRecordEvent &event);
    QString defaultSessionPath() const;

    StatusBar *m_statusBar = nullptr;
    QComboBox *m_portCombo = nullptr;
    QComboBox *m_baudCombo = nullptr;
    QComboBox *m_dataBitsCombo = nullptr;
    QComboBox *m_stopBitsCombo = nullptr;
    QComboBox *m_parityCombo = nullptr;
    QComboBox *m_flowCombo = nullptr;
    QPushButton *m_refreshButton = nullptr;
    QPushButton *m_openButton = nullptr;
    QPushButton *m_recordButton = nullptr;
    QPushButton *m_saveRecordButton = nullptr;
    QPushButton *m_loadRecordButton = nullptr;
    QSplitter *m_splitter = nullptr;
    QTimer *m_splitterSaveTimer = nullptr;
    QTabWidget *m_viewTabs = nullptr;
    ReceiveView *m_receiveView = nullptr;
    ProtocolView *m_protocolView = nullptr;
    MacroEditView *m_macroEditView = nullptr;
    AutoReplyView *m_autoReplyView = nullptr;
    AutoTestView *m_autoTestView = nullptr;
    SendView *m_sendView = nullptr;
    WaveformView *m_waveformView = nullptr;
    SerialPort m_serialPort;
    DataLogger m_logger;
    MacroEngine m_macroEngine;
    SessionRecorder m_sessionRecorder;
    TestScenarioRunner m_testRunner;
    bool m_isReconnecting = false;
    quint64 m_receivedBytes = 0;
    quint64 m_sentBytes = 0;
};
