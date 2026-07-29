#pragma once

#include <QWidget>

class QPlainTextEdit;
class QPushButton;

class MacroEditView : public QWidget
{
    Q_OBJECT

public:
    explicit MacroEditView(QWidget *parent = nullptr);

    QString scriptText() const;
    void setScriptText(const QString &text);
    bool loadScriptFile(const QString &fileName);

public slots:
    void appendLog(const QString &message);

signals:
    void runRequested(const QString &script);
    void stopRequested();

private:
    QString resolveScriptPath(const QString &fileName) const;

    QPlainTextEdit *m_editor = nullptr;
    QPlainTextEdit *m_log = nullptr;
    QPushButton *m_loadExampleButton = nullptr;
    QPushButton *m_runButton = nullptr;
    QPushButton *m_stopButton = nullptr;
};
