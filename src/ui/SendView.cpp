#include "SendView.h"

#include <QCheckBox>
#include <QChronoTimer>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

#include "util/Constants.h"

#include <chrono>

SendView::SendView(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    m_quickItems = Configuration::instance().quickSendItems();
    rebuildQuickButtons();
    connectSignals();
}

void SendView::setupUi()
{
    m_sendText = new QComboBox(this);
    m_sendText->setEditable(true);
    m_sendText->setInsertPolicy(QComboBox::NoInsert);

    m_lineEndingCombo = new QComboBox(this);
    m_lineEndingCombo->addItem(QStringLiteral("无换行"), QStringLiteral("none"));
    m_lineEndingCombo->addItem(QStringLiteral("CRLF"), QStringLiteral("crlf"));
    m_lineEndingCombo->addItem(QStringLiteral("LF"), QStringLiteral("lf"));
    m_lineEndingCombo->addItem(QStringLiteral("CR"), QStringLiteral("cr"));
    m_lineEndingCombo->setCurrentIndex(qMax(0, m_lineEndingCombo->findData(Configuration::instance().lineEnding())));
    m_hexModeCheck = new QCheckBox(tr("HEX 发送"), this);
    m_timedSendCheck = new QCheckBox(tr("定时发送"), this);
    setupTimedIntervalControls();

    m_sendButton = new QPushButton(tr("发送"), this);
    m_sendButton->setObjectName(QStringLiteral("primaryButton"));
    m_sendButton->setToolTip(tr("发送当前内容，也可按 Ctrl+Enter 发送"));
    m_sendButton->setEnabled(false);
    m_timer = new QChronoTimer(this);
    m_timer->setTimerType(Qt::PreciseTimer);

    auto *sendLayout = new QHBoxLayout();
    sendLayout->addWidget(m_sendText, 1);
    sendLayout->addWidget(m_lineEndingCombo);
    sendLayout->addWidget(m_hexModeCheck);
    sendLayout->addWidget(m_timedSendCheck);
    sendLayout->addWidget(m_intervalEdit);
    sendLayout->addWidget(m_intervalUnitCombo);
    sendLayout->addWidget(m_confirmIntervalButton);
    sendLayout->addWidget(m_sendButton);

    m_quickPanel = new QWidget(this);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(sendLayout);
    layout->addWidget(m_quickPanel);
}

void SendView::setupTimedIntervalControls()
{
    m_intervalEdit = new QLineEdit(QString::number(Constants::DEFAULT_TIMED_SEND_MS), this);
    m_intervalEdit->setObjectName(QStringLiteral("timedIntervalEdit"));
    m_intervalEdit->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[1-9][0-9]*")), this));
    m_intervalEdit->setToolTip(tr("输入定时发送间隔，修改后点击确认生效"));

    m_intervalUnitCombo = new QComboBox(this);
    m_intervalUnitCombo->setObjectName(QStringLiteral("timedIntervalUnitCombo"));
    m_intervalUnitCombo->addItem(QStringLiteral("ms"), QStringLiteral("ms"));
    m_intervalUnitCombo->addItem(QStringLiteral("us"), QStringLiteral("us"));

    m_confirmIntervalButton = new QPushButton(tr("确认"), this);
    m_confirmIntervalButton->setObjectName(QStringLiteral("confirmTimedIntervalButton"));
    m_confirmIntervalButton->setToolTip(tr("确认定时发送间隔设置"));
}

void SendView::connectSignals()
{
    connect(m_sendButton, &QPushButton::clicked, this, &SendView::sendCurrent);
    connect(m_sendText->lineEdit(), &QLineEdit::returnPressed, this, &SendView::sendCurrent);
    connect(m_hexModeCheck, &QCheckBox::toggled, &Configuration::instance(), &Configuration::setHexMode);
    connect(m_lineEndingCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]()
    {
        Configuration::instance().setLineEnding(m_lineEndingCombo->currentData().toString());
    });
    connect(m_timedSendCheck, &QCheckBox::toggled, this, &SendView::toggleTimedSend);
    connect(m_confirmIntervalButton, &QPushButton::clicked, this, &SendView::confirmTimedInterval);
    connect(m_timer, &QChronoTimer::timeout, this, &SendView::sendCurrent);
}

void SendView::setHistory(const QStringList &items)
{
    m_sendText->clear();
    m_sendText->addItems(items);
}

bool SendView::isHexMode() const
{
    return m_hexModeCheck->isChecked();
}

void SendView::setHexMode(bool enabled)
{
    m_hexModeCheck->setChecked(enabled);
}

bool SendView::canSend() const
{
    return m_canSend;
}

void SendView::setCurrentText(const QString &text)
{
    m_sendText->setEditText(text);
}

qint64 SendView::timedIntervalUs() const
{
    return m_timedIntervalUs;
}

void SendView::sendCurrent()
{
    if (!m_canSend)
    {
        return;
    }

    QString text = m_sendText->currentText();
    if (!m_hexModeCheck->isChecked())
    {
        text += lineEndingText();
    }
    emit sendRequested(text, m_hexModeCheck->isChecked());
}

void SendView::triggerQuickSend(int index)
{
    if (!m_canSend)
    {
        return;
    }

    if (index < 0 || index >= m_quickItems.size())
    {
        return;
    }

    const QuickSendItem item = m_quickItems.at(index);
    emit sendRequested(item.data, item.isHex);
}

void SendView::setSendingEnabled(bool enabled)
{
    m_canSend = enabled;
    m_sendButton->setEnabled(enabled);
    m_timedSendCheck->setEnabled(enabled);
    if (!enabled)
    {
        m_timer->stop();
        m_timedSendCheck->setChecked(false);
    }
}

void SendView::toggleTimedSend(bool enabled)
{
    if (enabled && m_canSend)
    {
        startTimedSend();
        return;
    }

    m_timer->stop();
}

void SendView::confirmTimedInterval()
{
    bool ok = false;
    const qint64 intervalUs = intervalInputUs(&ok);
    if (!ok)
    {
        return;
    }

    m_timedIntervalUs = intervalUs;
    if (m_timer->isActive())
    {
        startTimedSend();
    }
}

void SendView::rebuildQuickButtons()
{
    delete m_quickPanel->layout();

    auto *layout = new QGridLayout(m_quickPanel);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setHorizontalSpacing(6);
    layout->setVerticalSpacing(6);

    for (int i = 0; i < m_quickItems.size(); ++i)
    {
        const QuickSendItem item = m_quickItems.at(i);
        auto *button = new QPushButton(item.name, m_quickPanel);
        button->setContextMenuPolicy(Qt::CustomContextMenu);
        button->setToolTip(tr("Ctrl+%1 | %2").arg(i + 1).arg(item.data));
        layout->addWidget(button, i / 4, i % 4);
        connect(button, &QPushButton::clicked, this, [this, i]()
        {
            triggerQuickSend(i);
        });
        connect(button, &QPushButton::customContextMenuRequested, this, [this, button, i](const QPoint &pos)
        {
            QMenu menu(this);
            menu.addAction(tr("编辑"), this, [this, i]()
            {
                editQuickItem(i);
            });
            menu.exec(button->mapToGlobal(pos));
        });
    }
}

void SendView::editQuickItem(int index)
{
    if (index < 0 || index >= m_quickItems.size())
    {
        return;
    }

    QuickSendItem item = m_quickItems.at(index);
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("快捷发送名称"), tr("名称"),
                                               QLineEdit::Normal, item.name, &ok);
    if (!ok)
    {
        return;
    }

    const QString data = QInputDialog::getMultiLineText(this, tr("快捷发送数据"), tr("数据"), item.data, &ok);
    if (!ok)
    {
        return;
    }

    const QString mode = QInputDialog::getItem(this, tr("快捷发送模式"), tr("模式"),
                                               {QStringLiteral("ASCII"), QStringLiteral("HEX")},
                                               item.isHex ? 1 : 0, false, &ok);
    if (!ok)
    {
        return;
    }

    item.name = name.trimmed().isEmpty() ? tr("快捷 %1").arg(index + 1) : name.trimmed();
    item.data = data;
    item.isHex = mode == QStringLiteral("HEX");
    m_quickItems[index] = item;
    saveQuickItems();
    rebuildQuickButtons();
}

void SendView::saveQuickItems()
{
    Configuration::instance().setQuickSendItems(m_quickItems);
}

qint64 SendView::intervalInputUs(bool *ok) const
{
    const qint64 value = m_intervalEdit->text().toLongLong(ok);
    if (ok != nullptr && !*ok)
    {
        return m_timedIntervalUs;
    }
    if (m_intervalUnitCombo->currentData().toString() == QStringLiteral("us"))
    {
        return value;
    }
    return value * 1000;
}

void SendView::startTimedSend()
{
    m_timer->setInterval(std::chrono::microseconds(m_timedIntervalUs));
    m_timer->start();
}

QString SendView::lineEndingText() const
{
    const QString value = m_lineEndingCombo->currentData().toString();
    if (value == QStringLiteral("crlf"))
    {
        return QStringLiteral("\r\n");
    }
    if (value == QStringLiteral("lf"))
    {
        return QStringLiteral("\n");
    }
    if (value == QStringLiteral("cr"))
    {
        return QStringLiteral("\r");
    }
    return QString();
}
