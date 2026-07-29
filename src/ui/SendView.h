#pragma once

#include <QWidget>

#include "core/Configuration.h"

class QCheckBox;
class QChronoTimer;
class QComboBox;
class QLineEdit;
class QPushButton;

class SendView : public QWidget
{
    Q_OBJECT

public:
    explicit SendView(QWidget *parent = nullptr);

    void setHistory(const QStringList &items);
    bool isHexMode() const;
    void setHexMode(bool enabled);
    bool canSend() const;
    void setCurrentText(const QString &text);
    qint64 timedIntervalUs() const;

public slots:
    void sendCurrent();
    void triggerQuickSend(int index);
    void setSendingEnabled(bool enabled);

signals:
    void sendRequested(const QString &text, bool isHex);

private slots:
    void toggleTimedSend(bool enabled);
    void confirmTimedInterval();

private:
    void setupUi();
    void setupTimedIntervalControls();
    void connectSignals();
    void editQuickItem(int index);
    void rebuildQuickButtons();
    void saveQuickItems();
    QString lineEndingText() const;
    qint64 intervalInputUs(bool *ok) const;
    void startTimedSend();

    QComboBox *m_sendText = nullptr;
    QComboBox *m_lineEndingCombo = nullptr;
    QComboBox *m_intervalUnitCombo = nullptr;
    QCheckBox *m_hexModeCheck = nullptr;
    QCheckBox *m_timedSendCheck = nullptr;
    QLineEdit *m_intervalEdit = nullptr;
    QPushButton *m_confirmIntervalButton = nullptr;
    QPushButton *m_sendButton = nullptr;
    QWidget *m_quickPanel = nullptr;
    QChronoTimer *m_timer = nullptr;
    QList<QuickSendItem> m_quickItems;
    qint64 m_timedIntervalUs = 1000000;
    bool m_canSend = false;
};
