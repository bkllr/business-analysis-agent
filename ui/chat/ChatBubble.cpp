#include "ChatBubble.h"
#include <QSizePolicy>
#include <QScrollArea>
#include <QTextEdit>
#include <QFont>

ChatBubble::ChatBubble(BubbleType type, const QString& text, QWidget* parent)
    : QWidget(parent)
    , m_type(type)
{
    setupUi(text);
}

void ChatBubble::setupUi(const QString& text)
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);
    // 外层 ChatBubble 不横向伸展，宽度跟随内部 bubbleWidget
    setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);

    // 气泡外壳（负责背景色、圆角、边框等 QSS 样式）
    m_bubbleWidget = new QWidget(this);
    m_bubbleWidget->setObjectName(m_type == BubbleType::User ? "userBubble" : "systemBubble");
    m_bubbleWidget->setAttribute(Qt::WA_StyledBackground, true);

    // QSS 的 max-width 百分比在 Qt 中不可靠，因此在代码中设置最大/最小宽度
    // 用户气泡最大 560px，系统气泡最大 800px，最小 200/320px
    int defaultMax = (m_type == BubbleType::User) ? 560 : 800;
    int defaultMin = (m_type == BubbleType::User) ? 200 : 320;
    m_bubbleWidget->setMaximumWidth(defaultMax);
    m_bubbleWidget->setMinimumWidth(defaultMin);
    m_bubbleWidget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    m_contentLayout = new QVBoxLayout(m_bubbleWidget);
    m_contentLayout->setContentsMargins(12, 10, 12, 10);
    m_contentLayout->setSpacing(8);

    if (!text.isEmpty()) {
        m_textLabel = new QLabel(text, m_bubbleWidget);
        m_textLabel->setWordWrap(true);
        m_textLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        // 文字颜色、背景由外层气泡 QSS 控制，避免内部 QLabel 覆盖
        m_textLabel->setStyleSheet("background:transparent; border:none;");

        // 用户气泡文字也左对齐，多行时更自然
        m_textLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
        m_contentLayout->addWidget(m_textLabel);
    } else {
        // 流式输出：先创建空标签，后续动态填充
        m_textLabel = new QLabel(m_bubbleWidget);
        m_textLabel->setWordWrap(true);
        m_textLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        m_textLabel->setStyleSheet("background:transparent; border:none;");
        m_textLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
        m_contentLayout->addWidget(m_textLabel);
    }

    // 用户气泡靠右，系统气泡靠左
    Qt::Alignment align = (m_type == BubbleType::User) ? Qt::AlignRight : Qt::AlignLeft;
    m_layout->addWidget(m_bubbleWidget, 0, align);
}

void ChatBubble::setMaxBubbleWidth(int width)
{
    if (width < 200) width = 200;
    // 气泡最大不超过 800px，图表用滚动解决
    m_bubbleWidget->setMaximumWidth(qMin(width, 800));
}

void ChatBubble::setText(const QString& text)
{
    if (m_textLabel) {
        m_textLabel->setText(text);
    }
}

void ChatBubble::embedWidget(QWidget* widget)
{
    if (!widget) return;
    m_embeddedWidget = widget;

    int widgetMinW = widget->minimumWidth();
    int bubbleMaxW = m_bubbleWidget->maximumWidth();

    if (widgetMinW > bubbleMaxW - 24) {
        // 图表比气泡宽 → 放入 QScrollArea，支持横向滚动
        auto* scrollArea = new QScrollArea(m_bubbleWidget);
        scrollArea->setFrameShape(QFrame::NoFrame);
        scrollArea->setWidgetResizable(false);
        scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

        // setWidget 会自动处理 parent，不要先调用 setParent
        int h = widget->minimumHeight();
        if (h < 280) h = 280;
        widget->setMinimumSize(widgetMinW, h);
        widget->resize(widgetMinW, h);
        scrollArea->setWidget(widget);

        scrollArea->setMinimumHeight(h + 4);
        scrollArea->setMinimumWidth(qMin(widgetMinW, bubbleMaxW - 24));
        scrollArea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        m_contentLayout->addWidget(scrollArea);
    } else {
        widget->setParent(m_bubbleWidget);
        m_contentLayout->addWidget(widget);
    }

    m_bubbleWidget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
}

void ChatBubble::showQueryLogic(const QString& description,
                                 const QString& sqlSummary,
                                 const QString& indicatorName,
                                 const QString& sourceDesc)
{
    if (m_type != BubbleType::System) return;

    // 切换按钮
    m_queryLogicBtn = new QPushButton("🔍 查看查询逻辑", m_bubbleWidget);
    m_queryLogicBtn->setObjectName("queryLogicBtn");
    m_queryLogicBtn->setCursor(Qt::PointingHandCursor);
    m_queryLogicBtn->setStyleSheet(
        "QPushButton { background: transparent; border: 1px solid #d0d5dd; "
        "border-radius: 4px; padding: 4px 12px; color: #667085; font-size: 12px; "
        "text-align: left; }"
        "QPushButton:hover { background: #f2f4f7; border-color: #98a2b3; }"
    );
    connect(m_queryLogicBtn, &QPushButton::clicked, this, &ChatBubble::toggleQueryLogic);
    m_contentLayout->addWidget(m_queryLogicBtn);

    // 展开面板（默认隐藏）
    m_queryLogicPanel = new QWidget(m_bubbleWidget);
    m_queryLogicPanel->setObjectName("queryLogicPanel");
    m_queryLogicPanel->setStyleSheet(
        "#queryLogicPanel { background: #f9fafb; border: 1px solid #e4e7ec; "
        "border-radius: 6px; padding: 8px; }"
    );
    m_queryLogicPanel->setVisible(false);

    auto* panelLayout = new QVBoxLayout(m_queryLogicPanel);
    panelLayout->setContentsMargins(10, 8, 10, 8);
    panelLayout->setSpacing(6);

    // 查询说明
    auto* descLabel = new QLabel(QString("📋 %1").arg(description), m_queryLogicPanel);
    descLabel->setWordWrap(true);
    descLabel->setStyleSheet("color: #344054; font-size: 12px; background: transparent;");
    panelLayout->addWidget(descLabel);

    // 指标信息
    auto* metaLabel = new QLabel(
        QString("指标：%1 | %2").arg(indicatorName, sourceDesc.isEmpty() ? "无来源说明" : sourceDesc),
        m_queryLogicPanel
    );
    metaLabel->setWordWrap(true);
    metaLabel->setStyleSheet("color: #667085; font-size: 11px; background: transparent;");
    panelLayout->addWidget(metaLabel);

    // SQL 摘要
    if (!sqlSummary.isEmpty()) {
        auto* sqlEdit = new QTextEdit(m_queryLogicPanel);
        sqlEdit->setReadOnly(true);
        sqlEdit->setPlainText(sqlSummary);
        sqlEdit->setMaximumHeight(180);
        sqlEdit->setMinimumHeight(60);
        QFont monoFont("Consolas", 10);
        monoFont.setStyleHint(QFont::Monospace);
        sqlEdit->setFont(monoFont);
        sqlEdit->setStyleSheet(
            "QTextEdit { background: #1e293b; color: #e2e8f0; border: 1px solid #334155; "
            "border-radius: 4px; padding: 6px; }"
        );
        panelLayout->addWidget(sqlEdit);
    }

    m_contentLayout->addWidget(m_queryLogicPanel);
}

void ChatBubble::toggleQueryLogic()
{
    m_queryLogicExpanded = !m_queryLogicExpanded;
    if (m_queryLogicPanel) {
        m_queryLogicPanel->setVisible(m_queryLogicExpanded);
    }
    if (m_queryLogicBtn) {
        m_queryLogicBtn->setText(m_queryLogicExpanded
                                 ? "🔍 收起查询逻辑"
                                 : "🔍 查看查询逻辑");
    }
}
