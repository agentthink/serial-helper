#include "AutoTestView.h"

#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QVBoxLayout>

AutoTestView::AutoTestView(QWidget *parent)
    : QWidget(parent)
{
    m_editor = new QPlainTextEdit(this);
    m_editor->setPlainText(QStringLiteral(
        "[\n"
        "  {\n"
        "    \"name\": \"查询版本\",\n"
        "    \"send\": \"AT+GMR\\r\\n\",\n"
        "    \"expect\": \"OK\",\n"
        "    \"timeoutMs\": 1000\n"
        "  }\n"
        "]\n"));

    m_result = new QPlainTextEdit(this);
    m_result->setReadOnly(true);
    m_runButton = new QPushButton(tr("运行测试"), this);
    m_stopButton = new QPushButton(tr("停止"), this);
    m_runButton->setToolTip(tr("运行当前自动测试场景"));
    m_stopButton->setToolTip(tr("停止当前自动测试场景"));

    auto *buttons = new QHBoxLayout();
    buttons->addWidget(m_runButton);
    buttons->addWidget(m_stopButton);
    buttons->addStretch();

    auto *splitter = new QSplitter(Qt::Vertical, this);
    splitter->addWidget(m_editor);
    splitter->addWidget(m_result);
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 1);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(buttons);
    layout->addWidget(splitter, 1);

    connect(m_runButton, &QPushButton::clicked, this, [this]()
    {
        m_result->clear();
        emit runRequested(m_editor->toPlainText());
    });
    connect(m_stopButton, &QPushButton::clicked, this, &AutoTestView::stopRequested);
    setRunning(false);
}

QString AutoTestView::scenarioText() const
{
    return m_editor->toPlainText();
}

QString AutoTestView::resultText() const
{
    return m_result->toPlainText();
}

void AutoTestView::appendResult(const QString &message)
{
    m_result->appendPlainText(message);
}

void AutoTestView::setRunning(bool running)
{
    m_runButton->setEnabled(!running);
    m_stopButton->setEnabled(running);
}

