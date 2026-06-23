#include "AnalysisCard.h"

AnalysisCard::AnalysisCard(const AnalysisItem& item,
                            const QString& unit,
                            QWidget* parent)
    : QWidget(parent)
{
    setupUi(item, unit);
}

void AnalysisCard::setupUi(const AnalysisItem& item, const QString& unit)
{
    setObjectName("analysisCard");
    setMinimumWidth(175);
    setMaximumWidth(260);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(6);

    // 标签
    auto* labelLbl = new QLabel(item.label, this);
    labelLbl->setObjectName("cardLabel");
    layout->addWidget(labelLbl);

    // 当期值
    auto* currentLbl = new QLabel(
        QString::number(item.current, 'f', 2) + " " + unit, this);
    currentLbl->setObjectName("cardValue");
    currentLbl->setStyleSheet("font-size:20px; font-weight:bold; color:#1F2937;");
    layout->addWidget(currentLbl);

    // 变化率（含箭头）
    using AnomalyFlag = Constants::AnomalyFlag;
    QString arrow;
    QString color;
    if (item.anomalyFlag == AnomalyFlag::RedArrow) {
        arrow = "▼ ";
        color = "#EF4444";
    } else if (item.anomalyFlag == AnomalyFlag::GreenArrow) {
        arrow = "▲ ";
        color = "#10B981";
    } else {
        arrow = item.changeRate >= 0 ? "▲ " : "▼ ";
        color = item.changeRate >= 0 ? "#10B981" : "#EF4444";
    }

    auto* rateLbl = new QLabel(
        arrow + QString::number(qAbs(item.changeRate), 'f', 1) + "%", this);
    rateLbl->setStyleSheet(QString("font-size:13px; font-weight:600; color:%1;").arg(color));
    layout->addWidget(rateLbl);

    // 对比期值（较小灰色字）
    auto* prevLbl = new QLabel(
        "对比期：" + QString::number(item.previous, 'f', 2) + " " + unit, this);
    prevLbl->setObjectName("hintText");
    layout->addWidget(prevLbl);
}
