#pragma once

#include <QWidget>

#include "core/Configuration.h"

class QPushButton;
class QTableWidget;

class AutoReplyView : public QWidget
{
    Q_OBJECT

public:
    explicit AutoReplyView(QWidget *parent = nullptr);

    QList<AutoReplyRule> rules() const;
    void setRules(const QList<AutoReplyRule> &rules);

signals:
    void rulesChanged(const QList<AutoReplyRule> &rules);

private:
    void setupUi();
    void addRule(const AutoReplyRule &rule);
    void removeSelectedRule();
    void saveRules();
    void setCellText(int row, int column, const QString &text);
    void setCellChecked(int row, int column, bool checked);
    bool cellChecked(int row, int column) const;

    QTableWidget *m_table = nullptr;
    QPushButton *m_addButton = nullptr;
    QPushButton *m_removeButton = nullptr;
    bool m_loading = false;
};
