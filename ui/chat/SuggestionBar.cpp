#include "SuggestionBar.h"
#include <QPushButton>
#include <QStringList>

SuggestionBar::SuggestionBar(const QStringList& suggestions, QWidget* parent)
    : QWidget(parent)
{
    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(0, 4, 0, 0);
    m_layout->setSpacing(10);
    buildButtons(suggestions);
    m_layout->addStretch();
}

void SuggestionBar::buildButtons(const QStringList& suggestions)
{
    for (const QString& sug : suggestions) {
        auto* btn = new QPushButton(sug, this);
        btn->setObjectName("suggestionBtn");
        btn->setCursor(Qt::PointingHandCursor);
        btn->setMaximumWidth(260);
        btn->setMinimumWidth(80);
        connect(btn, &QPushButton::clicked, this, [this, sug]() {
            emit suggestionClicked(sug);
        });
        m_layout->addWidget(btn);
    }
}
