#pragma once

#include <QWidget>

class QPlainTextEdit;
class QPushButton;

class AutoTestView : public QWidget
{
    Q_OBJECT

public:
    explicit AutoTestView(QWidget *parent = nullptr);

    QString scenarioText() const;
    QString resultText() const;

public slots:
    void appendResult(const QString &message);
    void setRunning(bool running);

signals:
    void runRequested(const QString &scenarioText);
    void stopRequested();

private:
    QPlainTextEdit *m_editor = nullptr;
    QPlainTextEdit *m_result = nullptr;
    QPushButton *m_runButton = nullptr;
    QPushButton *m_stopButton = nullptr;
};

