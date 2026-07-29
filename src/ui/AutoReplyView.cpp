#include "AutoReplyView.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace
{
enum Column
{
    EnabledColumn,
    MatchColumn,
    MatchHexColumn,
    ReplyColumn,
    ReplyHexColumn,
    DelayColumn,
    ColumnCount
};
}

AutoReplyView::AutoReplyView(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    setRules(Configuration::instance().autoReplyRules());
}

QList<AutoReplyRule> AutoReplyView::rules() const
{
    QList<AutoReplyRule> result;
    for (int row = 0; row < m_table->rowCount(); ++row)
    {
        AutoReplyRule rule;
        rule.enabled = cellChecked(row, EnabledColumn);
        rule.matchText = m_table->item(row, MatchColumn)->text();
        rule.matchIsHex = cellChecked(row, MatchHexColumn);
        rule.replyText = m_table->item(row, ReplyColumn)->text();
        rule.replyIsHex = cellChecked(row, ReplyHexColumn);
        rule.delayMs = m_table->item(row, DelayColumn)->text().toInt();
        result.append(rule);
    }
    return result;
}

void AutoReplyView::setRules(const QList<AutoReplyRule> &rules)
{
    m_loading = true;
    m_table->setRowCount(0);
    for (const AutoReplyRule &rule : rules)
    {
        addRule(rule);
    }
    m_loading = false;
}

void AutoReplyView::setupUi()
{
    m_table = new QTableWidget(this);
    m_table->setColumnCount(ColumnCount);
    m_table->setHorizontalHeaderLabels({tr("启用"), tr("匹配"), tr("匹配HEX"),
                                        tr("回复"), tr("回复HEX"), tr("延迟ms")});
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(MatchColumn, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(ReplyColumn, QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);

    m_addButton = new QPushButton(tr("添加规则"), this);
    m_removeButton = new QPushButton(tr("删除规则"), this);
    m_addButton->setToolTip(tr("添加一条自动应答规则"));
    m_removeButton->setToolTip(tr("删除当前选中的自动应答规则"));

    auto *buttonLayout = new QHBoxLayout();
    buttonLayout->addWidget(m_addButton);
    buttonLayout->addWidget(m_removeButton);
    buttonLayout->addStretch(1);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_table, 1);
    layout->addLayout(buttonLayout);

    connect(m_addButton, &QPushButton::clicked, this, [this]()
    {
        addRule({true, QStringLiteral("OK"), false, QStringLiteral("OK\r\n"), false, 0});
        saveRules();
    });
    connect(m_removeButton, &QPushButton::clicked, this, &AutoReplyView::removeSelectedRule);
    connect(m_table, &QTableWidget::cellChanged, this, [this]()
    {
        if (!m_loading)
        {
            saveRules();
        }
    });
}

void AutoReplyView::addRule(const AutoReplyRule &rule)
{
    const int row = m_table->rowCount();
    m_table->insertRow(row);
    setCellChecked(row, EnabledColumn, rule.enabled);
    setCellText(row, MatchColumn, rule.matchText);
    setCellChecked(row, MatchHexColumn, rule.matchIsHex);
    setCellText(row, ReplyColumn, rule.replyText);
    setCellChecked(row, ReplyHexColumn, rule.replyIsHex);
    setCellText(row, DelayColumn, QString::number(qBound(0, rule.delayMs, 60000)));
}

void AutoReplyView::removeSelectedRule()
{
    const int row = m_table->currentRow();
    if (row < 0)
    {
        return;
    }
    m_table->removeRow(row);
    saveRules();
}

void AutoReplyView::saveRules()
{
    const QList<AutoReplyRule> currentRules = rules();
    Configuration::instance().setAutoReplyRules(currentRules);
    emit rulesChanged(currentRules);
}

void AutoReplyView::setCellText(int row, int column, const QString &text)
{
    auto *item = new QTableWidgetItem(text);
    m_table->setItem(row, column, item);
}

void AutoReplyView::setCellChecked(int row, int column, bool checked)
{
    auto *item = new QTableWidgetItem();
    item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
    item->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
    m_table->setItem(row, column, item);
}

bool AutoReplyView::cellChecked(int row, int column) const
{
    const QTableWidgetItem *item = m_table->item(row, column);
    return item != nullptr && item->checkState() == Qt::Checked;
}
