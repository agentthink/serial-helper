#include "SessionView.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QPushButton>
#include <QSerialPortInfo>
#include <QShortcut>
#include <QSplitter>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>

#include "core/Configuration.h"
#include "ui/AutoReplyView.h"
#include "ui/AutoTestView.h"
#include "ui/MacroEditView.h"
#include "ui/ProtocolView.h"
#include "ui/ReceiveView.h"
#include "ui/SendView.h"
#include "ui/StatusBar.h"
#include "ui/WaveformView.h"
#include "util/HexUtils.h"

SessionView::SessionView(StatusBar *statusBar, QWidget *parent)
    : QWidget(parent),
      m_statusBar(statusBar)
{
    setupUi();
    setupConnections();
    setupShortcuts();
    refreshPorts();
    applySavedSettings();
}

void SessionView::setupUi()
{
    QGroupBox *portGroup = createPortGroup();
    m_receiveView = new ReceiveView(this);
    m_protocolView = new ProtocolView(this);
    m_macroEditView = new MacroEditView(this);
    m_autoReplyView = new AutoReplyView(this);
    m_autoTestView = new AutoTestView(this);
    m_waveformView = new WaveformView(this);
    m_sendView = new SendView(this);
    m_sendView->setHistory(Configuration::instance().sendHistory());
    m_sendView->setSendingEnabled(false);

    m_viewTabs = new QTabWidget(this);
    m_viewTabs->addTab(m_receiveView, tr("收发日志"));
    m_viewTabs->addTab(m_protocolView, tr("协议解析"));
    m_viewTabs->addTab(m_macroEditView, tr("脚本"));
    m_viewTabs->addTab(m_autoReplyView, tr("自动应答"));
    m_viewTabs->addTab(m_autoTestView, tr("测试场景"));
    m_viewTabs->addTab(m_waveformView, tr("波形"));

    m_splitter = new QSplitter(Qt::Vertical, this);
    m_splitter->addWidget(m_viewTabs);
    m_splitter->addWidget(m_sendView);
    m_splitter->setStretchFactor(0, 1);
    m_splitterSaveTimer = new QTimer(this);
    m_splitterSaveTimer->setSingleShot(true);
    m_splitterSaveTimer->setInterval(300);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(portGroup);
    layout->addWidget(m_splitter, 1);
}

QGroupBox *SessionView::createPortGroup()
{
    m_portCombo = new QComboBox(this);
    m_baudCombo = new QComboBox(this);
    m_dataBitsCombo = new QComboBox(this);
    m_stopBitsCombo = new QComboBox(this);
    m_parityCombo = new QComboBox(this);
    m_flowCombo = new QComboBox(this);
    m_refreshButton = new QPushButton(tr("刷新"), this);
    m_openButton = new QPushButton(tr("打开串口"), this);
    m_recordButton = new QPushButton(tr("开始录制"), this);
    m_saveRecordButton = new QPushButton(tr("保存录制"), this);
    m_loadRecordButton = new QPushButton(tr("载入回放"), this);
    m_openButton->setObjectName(QStringLiteral("primaryButton"));
    m_refreshButton->setToolTip(tr("刷新可用串口列表"));
    m_openButton->setToolTip(tr("打开或关闭当前选中的串口"));
    m_recordButton->setToolTip(tr("开始或停止记录当前会话收发数据"));
    m_saveRecordButton->setToolTip(tr("将录制会话保存为回放文件"));
    m_loadRecordButton->setToolTip(tr("载入会话回放文件并离线复盘"));

    m_baudCombo->addItems({QStringLiteral("9600"), QStringLiteral("19200"), QStringLiteral("38400"),
                           QStringLiteral("57600"), QStringLiteral("115200"), QStringLiteral("921600")});
    m_dataBitsCombo->addItems({QStringLiteral("5"), QStringLiteral("6"), QStringLiteral("7"), QStringLiteral("8")});
    m_stopBitsCombo->addItems({QStringLiteral("1"), QStringLiteral("1.5"), QStringLiteral("2")});
    m_parityCombo->addItems({tr("无校验"), tr("偶校验"), tr("奇校验"), tr("标记"), tr("空格")});
    m_flowCombo->addItems({tr("无流控"), tr("硬件流控"), tr("软件流控")});

    auto *portLayout = new QHBoxLayout();
    portLayout->addWidget(new QLabel(tr("端口"), this));
    portLayout->addWidget(m_portCombo, 2);
    portLayout->addWidget(new QLabel(tr("波特率"), this));
    portLayout->addWidget(m_baudCombo);
    portLayout->addWidget(new QLabel(tr("数据位"), this));
    portLayout->addWidget(m_dataBitsCombo);
    portLayout->addWidget(new QLabel(tr("停止位"), this));
    portLayout->addWidget(m_stopBitsCombo);
    portLayout->addWidget(new QLabel(tr("校验"), this));
    portLayout->addWidget(m_parityCombo);
    portLayout->addWidget(new QLabel(tr("流控"), this));
    portLayout->addWidget(m_flowCombo);
    portLayout->addWidget(m_refreshButton);
    portLayout->addWidget(m_openButton);
    portLayout->addWidget(m_recordButton);
    portLayout->addWidget(m_saveRecordButton);
    portLayout->addWidget(m_loadRecordButton);

    auto *portGroup = new QGroupBox(tr("串口设置"), this);
    portGroup->setLayout(portLayout);
    return portGroup;
}

void SessionView::setupConnections()
{
    connect(m_refreshButton, &QPushButton::clicked, this, &SessionView::refreshPorts);
    connect(m_openButton, &QPushButton::clicked, this, &SessionView::togglePort);
    connect(m_recordButton, &QPushButton::clicked, this, &SessionView::toggleRecording);
    connect(m_saveRecordButton, &QPushButton::clicked, this, &SessionView::saveRecording);
    connect(m_loadRecordButton, &QPushButton::clicked, this, &SessionView::loadRecording);
    connect(m_sendView, &SendView::sendRequested, this, &SessionView::sendText);
    connect(m_receiveView, &ReceiveView::hexModeChanged, &Configuration::instance(), &Configuration::setHexMode);
    connect(m_receiveView, &ReceiveView::timestampVisibleChanged, &Configuration::instance(), &Configuration::setShowTimestamp);
    connect(m_splitter, &QSplitter::splitterMoved, this, [this]()
    {
        m_splitterSaveTimer->start();
    });
    connect(m_splitterSaveTimer, &QTimer::timeout, this, [this]()
    {
        Configuration::instance().setSplitterSizes(m_splitter->sizes());
    });
    setupSerialConnections();
    setupMacroConnections();
    connect(m_autoTestView, &AutoTestView::runRequested, this, &SessionView::runAutoTest);
    connect(m_autoTestView, &AutoTestView::stopRequested, &m_testRunner, &TestScenarioRunner::stop);
    connect(&m_testRunner, &TestScenarioRunner::logMessage, m_autoTestView, &AutoTestView::appendResult);
    connect(&m_testRunner, &TestScenarioRunner::sendRequested, &m_serialPort, &SerialPort::sendData);
    connect(&m_testRunner, &TestScenarioRunner::finished, m_autoTestView, [this]()
    {
        m_autoTestView->setRunning(false);
    });
}

void SessionView::setupSerialConnections()
{
    connect(&m_serialPort, &SerialPort::portOpened, this, &SessionView::onPortOpened);
    connect(&m_serialPort, &SerialPort::portClosed, this, &SessionView::onPortClosed);
    connect(&m_serialPort, &SerialPort::dataReceived, this, &SessionView::onDataReceived);
    connect(&m_serialPort, &SerialPort::dataSent, this, &SessionView::onDataSent);
    connect(&m_serialPort, &SerialPort::errorOccurred, this, &SessionView::onSerialError);
    connect(&m_serialPort, &SerialPort::errorOccurred, m_statusBar, &StatusBar::showError);
    connect(&m_logger, &DataLogger::statusChanged, m_statusBar, &StatusBar::setLogStatus);
    connect(&m_logger, &DataLogger::statusChanged, m_receiveView, &ReceiveView::appendSystemLine);
    connect(&m_serialPort, &SerialPort::dataReceived, &m_logger, &DataLogger::appendReceivedFrame);
    connect(&m_serialPort, &SerialPort::dataSent, &m_logger, &DataLogger::appendSentFrame);
    connect(&m_serialPort, &SerialPort::portDisconnected, this, [this](const QString &message)
    {
        m_isReconnecting = true;
        m_openButton->setText(tr("停止重连"));
        m_receiveView->appendSystemLine(message);
        m_statusBar->setPortStatus(message, false);
        m_sendView->setSendingEnabled(false);
        m_macroEngine.setSerialOpen(false);
    });
    connect(&m_serialPort, &SerialPort::reconnectScheduled, this, [this](int delayMs)
    {
        m_statusBar->setPortStatus(tr("%1 ms 后重连").arg(delayMs), false);
    });
    connect(&m_serialPort, &SerialPort::portRecovered, this, [this](const QString &portName)
    {
        m_isReconnecting = false;
        m_openButton->setText(tr("关闭串口"));
        m_receiveView->appendSystemLine(tr("串口已恢复"));
        m_statusBar->setPortStatus(tr("已连接（%1）").arg(portName), true);
        m_sendView->setSendingEnabled(true);
        m_macroEngine.setSerialOpen(true);
    });
}

void SessionView::setupMacroConnections()
{
    connect(m_macroEditView, &MacroEditView::runRequested, &m_macroEngine, &MacroEngine::evaluateScript);
    connect(m_macroEditView, &MacroEditView::stopRequested, &m_macroEngine, &MacroEngine::stop);
    connect(&m_macroEngine, &MacroEngine::logMessage, m_macroEditView, &MacroEditView::appendLog);
    connect(&m_macroEngine, &MacroEngine::plotPointRequested, m_waveformView, &WaveformView::appendPoint);
    connect(&m_macroEngine, &MacroEngine::plotClearRequested, m_waveformView, &WaveformView::clearChannel);
    connect(&m_macroEngine, &MacroEngine::scriptError, m_macroEditView, &MacroEditView::appendLog);
    connect(&m_macroEngine, &MacroEngine::sendRequested, this, [this](const QByteArray &data, bool isHex)
    {
        m_serialPort.sendData(data, isHex);
    });
}

void SessionView::setupShortcuts()
{
    auto *toggleShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+P")), this);
    connect(toggleShortcut, &QShortcut::activated, this, &SessionView::togglePort);
    auto *sendShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Return")), this);
    connect(sendShortcut, &QShortcut::activated, m_sendView, &SendView::sendCurrent);
    auto *sendEnterShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Enter")), this);
    connect(sendEnterShortcut, &QShortcut::activated, m_sendView, &SendView::sendCurrent);
    auto *clearShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+L")), this);
    connect(clearShortcut, &QShortcut::activated, m_receiveView, &ReceiveView::clear);
    auto *saveShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+S")), this);
    connect(saveShortcut, &QShortcut::activated, m_receiveView, &ReceiveView::saveToFile);
    auto *hexShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+H")), this);
    connect(hexShortcut, &QShortcut::activated, m_receiveView, &ReceiveView::toggleHexMode);
    auto *timestampShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+T")), this);
    connect(timestampShortcut, &QShortcut::activated, m_receiveView, &ReceiveView::toggleTimestamp);
    auto *escapeShortcut = new QShortcut(QKeySequence(QStringLiteral("Escape")), this);
    connect(escapeShortcut, &QShortcut::activated, this, [this]()
    {
        if (QWidget *focused = focusWidget())
        {
            focused->clearFocus();
        }
    });
    for (int i = 0; i < 9; ++i)
    {
        auto *quickShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+%1").arg(i + 1)), this);
        connect(quickShortcut, &QShortcut::activated, this, [this, i]()
        {
            m_sendView->triggerQuickSend(i);
        });
    }
}

void SessionView::refreshPorts()
{
    const QString current = m_portCombo->currentText();
    m_portCombo->clear();
    for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts())
    {
        m_portCombo->addItem(info.portName());
    }
    const int index = m_portCombo->findText(current);
    if (index >= 0)
    {
        m_portCombo->setCurrentIndex(index);
    }
}

void SessionView::saveSettings()
{
    Configuration::instance().setPortSettings(currentPortSettings());
}

int SessionView::receiveTextLength() const
{
    return m_receiveView->text().size();
}

QString SessionView::openButtonText() const
{
    return m_openButton->text();
}

SendView *SessionView::sendView() const
{
    return m_sendView;
}

ReceiveView *SessionView::receiveView() const
{
    return m_receiveView;
}

bool SessionView::isRecordingSession() const
{
    return m_sessionRecorder.isRecording();
}

bool SessionView::saveRecordingToPath(const QString &path, QString *errorMessage) const
{
    return m_sessionRecorder.saveToPath(path, errorMessage);
}

bool SessionView::loadSessionFromPath(const QString &path, QString *errorMessage)
{
    SessionRecorder recorder;
    if (!recorder.loadFromPath(path, errorMessage))
    {
        return false;
    }

    setCurrentPortSettings(recorder.portSettings());
    m_macroEditView->setScriptText(recorder.scriptText());
    m_receiveView->clear();
    m_protocolView->clear();
    m_waveformView->clearChannel(-1);
    for (const SessionRecordEvent &event : recorder.events())
    {
        replayEvent(event);
    }
    m_receiveView->appendSystemLine(tr("会话回放已载入：%1").arg(path));
    return true;
}

void SessionView::setCurrentPortSettings(const PortSettings &settings)
{
    if (m_portCombo->findText(settings.portName) < 0)
    {
        m_portCombo->addItem(settings.portName);
    }
    m_portCombo->setCurrentText(settings.portName);

    const QString baudRate = QString::number(settings.baudRate);
    if (m_baudCombo->findText(baudRate) < 0)
    {
        m_baudCombo->addItem(baudRate);
    }
    m_baudCombo->setCurrentText(baudRate);
    m_dataBitsCombo->setCurrentText(QString::number(int(settings.dataBits)));
    applySavedStopBits(settings.stopBits);
    applySavedParity(settings.parity);
    applySavedFlowControl(settings.flowControl);
}

void SessionView::compactReceiveView()
{
    m_receiveView->compactMemory();
}

void SessionView::showReceiveView()
{
    m_viewTabs->setCurrentWidget(m_receiveView);
}

void SessionView::showProtocolView()
{
    m_viewTabs->setCurrentWidget(m_protocolView);
}

void SessionView::showMacroView()
{
    m_viewTabs->setCurrentWidget(m_macroEditView);
}

void SessionView::showAutoReplyView()
{
    m_viewTabs->setCurrentWidget(m_autoReplyView);
}

void SessionView::showAutoTestView()
{
    m_viewTabs->setCurrentWidget(m_autoTestView);
}

void SessionView::showWaveformView()
{
    m_viewTabs->setCurrentWidget(m_waveformView);
}

void SessionView::togglePort()
{
    if (m_isReconnecting)
    {
        m_isReconnecting = false;
        m_serialPort.closePort();
        return;
    }

    if (m_serialPort.isOpen())
    {
        m_serialPort.closePort();
        return;
    }

    const PortSettings settings = currentPortSettings();
    Configuration::instance().setPortSettings(settings);
    m_serialPort.openPort(settings);
}

void SessionView::sendText(const QString &text, bool isHex)
{
    sendTextInternal(text, isHex, true);
}

void SessionView::toggleRecording()
{
    if (m_sessionRecorder.isRecording())
    {
        m_sessionRecorder.stop();
        m_recordButton->setText(tr("开始录制"));
        m_receiveView->appendSystemLine(tr("会话录制已停止"));
        return;
    }

    m_sessionRecorder.start(currentPortSettings(), m_macroEditView->scriptText());
    m_recordButton->setText(tr("停止录制"));
    m_receiveView->appendSystemLine(tr("会话录制已开始"));
}

void SessionView::saveRecording()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("保存会话录制"), defaultSessionPath(),
                                                      tr("会话录制 (*.comsession);;JSON 文件 (*.json)"));
    if (path.isEmpty())
    {
        return;
    }

    QString errorMessage;
    if (!saveRecordingToPath(path, &errorMessage))
    {
        m_statusBar->showError(tr("保存会话失败：%1").arg(errorMessage));
        return;
    }
    m_receiveView->appendSystemLine(tr("会话已保存：%1").arg(path));
}

void SessionView::loadRecording()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("载入会话回放"), QDir::currentPath(),
                                                      tr("会话录制 (*.comsession *.json)"));
    if (path.isEmpty())
    {
        return;
    }

    QString errorMessage;
    if (!loadSessionFromPath(path, &errorMessage))
    {
        m_statusBar->showError(tr("载入会话失败：%1").arg(errorMessage));
    }
}

void SessionView::runAutoTest(const QString &scenarioText)
{
    QString errorMessage;
    if (!m_testRunner.loadFromJson(scenarioText, &errorMessage))
    {
        m_autoTestView->appendResult(tr("测试场景无效：%1").arg(errorMessage));
        return;
    }

    m_autoTestView->setRunning(true);
    m_testRunner.start();
}

void SessionView::sendTextInternal(const QString &text, bool isHex, bool saveHistory)
{
    QByteArray data;
    QString errorMessage;
    if (isHex)
    {
        if (!HexUtils::parseHexString(text, &data, &errorMessage))
        {
            m_statusBar->showError(errorMessage);
            return;
        }
    }
    else
    {
        data = HexUtils::asciiToBytes(text);
    }

    if (saveHistory)
    {
        Configuration::instance().addSendHistory(text);
        m_sendView->setHistory(Configuration::instance().sendHistory());
    }
    m_serialPort.sendData(data, isHex);
}

void SessionView::onPortOpened(const QString &portName)
{
    m_isReconnecting = false;
    m_openButton->setText(tr("关闭串口"));
    m_sendView->setSendingEnabled(true);
    m_macroEngine.setSerialOpen(true);
    m_statusBar->setPortStatus(tr("已连接（%1）").arg(portName), true);
    m_receiveView->appendSystemLine(tr("串口已打开"));
}

void SessionView::onPortClosed()
{
    m_isReconnecting = false;
    m_openButton->setText(tr("打开串口"));
    m_sendView->setSendingEnabled(false);
    m_macroEngine.setSerialOpen(false);
    m_statusBar->setPortStatus(tr("未连接"), false);
    m_receiveView->appendSystemLine(tr("串口已关闭"));
}

void SessionView::onDataReceived(const ReceivedFrame &frame)
{
    m_receivedBytes += quint64(frame.rawData.size());
    if (m_sessionRecorder.isRecording())
    {
        m_sessionRecorder.appendReceivedFrame(frame);
    }
    m_receiveView->appendReceivedFrame(frame);
    m_protocolView->appendData(frame.rawData);
    m_waveformView->appendBytes(frame.rawData);
    m_macroEngine.handleReceivedData(frame.rawData);
    m_testRunner.handleReceivedData(frame.rawData);
    processAutoReply(frame.rawData);
    updateCounters();
}

void SessionView::processAutoReply(const QByteArray &data)
{
    const QString ascii = HexUtils::toAsciiString(data);
    for (const AutoReplyRule &rule : Configuration::instance().autoReplyRules())
    {
        if (!rule.enabled || rule.matchText.isEmpty() || rule.replyText.isEmpty())
        {
            continue;
        }

        bool matched = false;
        if (rule.matchIsHex)
        {
            QByteArray pattern;
            QString errorMessage;
            matched = HexUtils::parseHexString(rule.matchText, &pattern, &errorMessage)
                && !pattern.isEmpty() && data.contains(pattern);
        }
        else
        {
            matched = ascii.contains(rule.matchText, Qt::CaseSensitive);
        }

        if (!matched)
        {
            continue;
        }

        const int delayMs = qBound(0, rule.delayMs, 60000);
        QTimer::singleShot(delayMs, this, [this, rule]()
        {
            sendTextInternal(rule.replyText, rule.replyIsHex, false);
        });
    }
}

void SessionView::onDataSent(const SendFrame &frame)
{
    m_sentBytes += quint64(frame.rawData.size());
    if (m_sessionRecorder.isRecording())
    {
        m_sessionRecorder.appendSentFrame(frame);
    }
    m_receiveView->appendSentFrame(frame);
    updateCounters();
}

void SessionView::onSerialError(const QString &message)
{
    m_statusBar->showError(message);
    m_receiveView->appendSystemLine(message);
}

PortSettings SessionView::currentPortSettings() const
{
    PortSettings settings;
    settings.portName = m_portCombo->currentText();
    settings.baudRate = m_baudCombo->currentText().toInt();
    settings.dataBits = QSerialPort::DataBits(m_dataBitsCombo->currentText().toInt());
    const int stopIndex = m_stopBitsCombo->currentIndex();
    settings.stopBits = stopIndex == 1 ? QSerialPort::OneAndHalfStop
        : stopIndex == 2 ? QSerialPort::TwoStop : QSerialPort::OneStop;
    const int parityIndex = m_parityCombo->currentIndex();
    settings.parity = parityIndex == 1 ? QSerialPort::EvenParity
        : parityIndex == 2 ? QSerialPort::OddParity
        : parityIndex == 3 ? QSerialPort::MarkParity
        : parityIndex == 4 ? QSerialPort::SpaceParity : QSerialPort::NoParity;
    const int flowIndex = m_flowCombo->currentIndex();
    settings.flowControl = flowIndex == 1 ? QSerialPort::HardwareControl
        : flowIndex == 2 ? QSerialPort::SoftwareControl : QSerialPort::NoFlowControl;
    return settings;
}

void SessionView::applySavedSettings()
{
    const Configuration &config = Configuration::instance();
    const PortSettings settings = config.portSettings();
    setCurrentPortSettings(settings);
    m_receiveView->setHexMode(config.isHexMode());
    m_sendView->setHexMode(config.isHexMode());
    m_receiveView->setTimestampVisible(config.showTimestamp());
    const QList<int> splitterSizes = config.splitterSizes();
    if (splitterSizes.size() == m_splitter->count())
    {
        m_splitter->setSizes(splitterSizes);
    }
}

void SessionView::applySavedStopBits(QSerialPort::StopBits stopBits)
{
    if (stopBits == QSerialPort::OneAndHalfStop)
    {
        m_stopBitsCombo->setCurrentText(QStringLiteral("1.5"));
    }
    else if (stopBits == QSerialPort::TwoStop)
    {
        m_stopBitsCombo->setCurrentText(QStringLiteral("2"));
    }
    else
    {
        m_stopBitsCombo->setCurrentText(QStringLiteral("1"));
    }
}

void SessionView::applySavedParity(QSerialPort::Parity parity)
{
    if (parity == QSerialPort::EvenParity)
    {
        m_parityCombo->setCurrentIndex(1);
    }
    else if (parity == QSerialPort::OddParity)
    {
        m_parityCombo->setCurrentIndex(2);
    }
    else if (parity == QSerialPort::MarkParity)
    {
        m_parityCombo->setCurrentIndex(3);
    }
    else if (parity == QSerialPort::SpaceParity)
    {
        m_parityCombo->setCurrentIndex(4);
    }
    else
    {
        m_parityCombo->setCurrentIndex(0);
    }
}

void SessionView::applySavedFlowControl(QSerialPort::FlowControl flowControl)
{
    if (flowControl == QSerialPort::HardwareControl)
    {
        m_flowCombo->setCurrentIndex(1);
    }
    else if (flowControl == QSerialPort::SoftwareControl)
    {
        m_flowCombo->setCurrentIndex(2);
    }
    else
    {
        m_flowCombo->setCurrentIndex(0);
    }
}

void SessionView::updateCounters()
{
    m_statusBar->setCounters(m_receivedBytes, m_sentBytes);
}

void SessionView::replayEvent(const SessionRecordEvent &event)
{
    if (event.direction == SessionEventDirection::Rx)
    {
        const ReceivedFrame frame{event.rawData, event.timestamp, event.isHex};
        m_receiveView->appendReceivedFrame(frame);
        m_protocolView->appendData(frame.rawData);
        m_waveformView->appendBytes(frame.rawData);
        return;
    }

    const SendFrame frame{event.rawData, event.timestamp, event.isHex};
    m_receiveView->appendSentFrame(frame);
}

QString SessionView::defaultSessionPath() const
{
    const QString name = QStringLiteral("Session_%1.comsession")
        .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss")));
    return QDir(QCoreApplication::applicationDirPath()).absoluteFilePath(name);
}
