#include "MacroEditView.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QVBoxLayout>

MacroEditView::MacroEditView(QWidget *parent)
    : QWidget(parent)
{
    m_editor = new QPlainTextEdit(this);
    m_editor->setPlainText(QStringLiteral(
        "console.log('ready');\n"
        "serial.onReceive(function(text, hex) {\n"
        "    logger.info('rx', hex);\n"
        "    plot.addPoint(text.length, 0);\n"
        "    sys.publish('UART_RX', hex);\n"
        "});\n"));
    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    m_loadExampleButton = new QPushButton(tr("加载示例"), this);
    m_loadExampleButton->setToolTip(tr("将 scripts/example.js 加载到脚本编辑器"));
    m_runButton = new QPushButton(tr("运行"), this);
    m_runButton->setToolTip(tr("运行当前 JavaScript 脚本"));
    m_stopButton = new QPushButton(tr("停止"), this);
    m_stopButton->setToolTip(tr("停止定时器并重置脚本引擎"));

    auto *buttons = new QHBoxLayout();
    buttons->addWidget(m_loadExampleButton);
    buttons->addWidget(m_runButton);
    buttons->addWidget(m_stopButton);
    buttons->addStretch();

    auto *splitter = new QSplitter(Qt::Vertical, this);
    splitter->addWidget(m_editor);
    splitter->addWidget(m_log);
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 1);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(buttons);
    layout->addWidget(splitter, 1);

    connect(m_loadExampleButton, &QPushButton::clicked, this, [this]()
    {
        loadScriptFile(QStringLiteral("example.js"));
    });
    connect(m_runButton, &QPushButton::clicked, this, [this]()
    {
        emit runRequested(m_editor->toPlainText());
    });
    connect(m_stopButton, &QPushButton::clicked, this, &MacroEditView::stopRequested);
}

QString MacroEditView::scriptText() const
{
    return m_editor->toPlainText();
}

void MacroEditView::setScriptText(const QString &text)
{
    m_editor->setPlainText(text);
}

bool MacroEditView::loadScriptFile(const QString &fileName)
{
    const QString path = resolveScriptPath(fileName);
    if (path.isEmpty())
    {
        appendLog(tr("脚本路径被拒绝：%1").arg(fileName));
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        appendLog(tr("脚本文件无法打开：%1").arg(fileName));
        return false;
    }

    m_editor->setPlainText(QString::fromUtf8(file.readAll()));
    appendLog(tr("脚本已加载：%1").arg(fileName));
    return true;
}

void MacroEditView::appendLog(const QString &message)
{
    m_log->appendPlainText(message);
}

QString MacroEditView::resolveScriptPath(const QString &fileName) const
{
    const QFileInfo requested(fileName);
    if (fileName.isEmpty() || requested.isAbsolute() || requested.suffix() != QStringLiteral("js"))
    {
        return QString();
    }

    const QString cleanName = QDir::cleanPath(fileName);
    if (cleanName == QStringLiteral("..") || cleanName.startsWith(QStringLiteral("../")) ||
        cleanName.contains(QStringLiteral("/../")))
    {
        return QString();
    }

    const QString root = QDir(QCoreApplication::applicationDirPath()).absoluteFilePath(QStringLiteral("scripts"));
    const QString rootPath = QDir::cleanPath(QFileInfo(root).absoluteFilePath());
    const QString targetPath = QDir::cleanPath(QDir(rootPath).absoluteFilePath(cleanName));
    const QString rootPrefix = rootPath.endsWith(QLatin1Char('/')) ? rootPath : rootPath + QLatin1Char('/');
    if (!targetPath.startsWith(rootPrefix, Qt::CaseInsensitive))
    {
        return QString();
    }
    return targetPath;
}
