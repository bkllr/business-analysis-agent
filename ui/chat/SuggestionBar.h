#pragma once
#include <QWidget>
#include <QHBoxLayout>
#include <QList>
#include <QString>

// ============================================================
// SuggestionBar - 推荐问题条（显示在系统回复下方）
// 点击任意按钮后发出 suggestionClicked 信号
// ============================================================
class SuggestionBar : public QWidget
{
    Q_OBJECT
public:
    explicit SuggestionBar(const QStringList& suggestions, QWidget* parent = nullptr);

signals:
    void suggestionClicked(const QString& suggestion);

private:
    void buildButtons(const QStringList& suggestions);
    QHBoxLayout* m_layout = nullptr;
};
