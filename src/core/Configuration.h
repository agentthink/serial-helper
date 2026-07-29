#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QRect>
#include <QStringList>

#include "core/SerialTypes.h"

struct QuickSendItem
{
    QString name;
    QString data;
    bool isHex = false;
};

struct AutoReplyRule
{
    bool enabled = false;
    QString matchText;
    bool matchIsHex = false;
    QString replyText;
    bool replyIsHex = false;
    int delayMs = 0;
};

class Configuration : public QObject
{
    Q_OBJECT

public:
    static Configuration &instance();

    PortSettings portSettings() const;
    void setPortSettings(const PortSettings &settings);

    bool isHexMode() const;
    void setHexMode(bool enabled);

    bool showTimestamp() const;
    void setShowTimestamp(bool enabled);

    QString lineEnding() const;
    void setLineEnding(const QString &lineEnding);

    QString themeName() const;
    void setThemeName(const QString &themeName);

    QRect windowGeometry() const;
    void setWindowGeometry(const QRect &geometry);
    bool isWindowMaximized() const;
    void setWindowMaximized(bool maximized);
    QList<int> splitterSizes() const;
    void setSplitterSizes(const QList<int> &sizes);

    QStringList sendHistory() const;
    void addSendHistory(const QString &text);

    QList<QuickSendItem> quickSendItems() const;
    void setQuickSendItems(const QList<QuickSendItem> &items);

    QList<AutoReplyRule> autoReplyRules() const;
    void setAutoReplyRules(const QList<AutoReplyRule> &rules);

private:
    explicit Configuration(QObject *parent = nullptr);

    void load();
    void save() const;
    QJsonObject portSettingsToJson(const PortSettings &settings) const;
    PortSettings portSettingsFromJson(const QJsonObject &object) const;

    QString m_filePath;
    QJsonObject m_root;
};
