#include "ChatPage.h"
#include "ChatBubble.h"
#include "ChartWidget.h"
#include "SuggestionBar.h"
#include <QScrollBar>
#include <QTimer>
#include <QJsonObject>
#include <QJsonArray>
#include <QKeyEvent>
#include <QResizeEvent>

ChatPage::ChatPage(IApiClient* apiClient, QWidget* parent)
    : QWidget(parent)
    , m_apiClient(apiClient)
    , m_sessionId(QUuid::createUuid().toString(QUuid::WithoutBraces))
{
    setupUi();

    connect(m_apiClient, &IApiClient::naturalQueryFinished,
            this, &ChatPage::onQueryFinished);
}

void ChatPage::setupUi()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // ---- 页面标题 ----
    auto* titleBar = new QWidget(this);
    titleBar->setFixedHeight(48);
    titleBar->setObjectName("pageHeader");
    auto* titleLayout = new QHBoxLayout(titleBar);
    titleLayout->setContentsMargins(24, 0, 24, 0);
    auto* titleLabel = new QLabel("💬 智能问数", titleBar);
    titleLabel->setObjectName("pageTitle");
    titleLayout->addWidget(titleLabel);
    titleLayout->addStretch();
    auto* hintLabel = new QLabel("支持自然语言提问，例如：\"查询2024年5月江苏省营收\"", titleBar);
    hintLabel->setObjectName("hintText");
    titleLayout->addWidget(hintLabel);
    mainLayout->addWidget(titleBar);

    // ---- 对话滚动区 ----
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_scrollContent = new QWidget();
    m_scrollContent->setObjectName("chatScrollContent");
    m_bubbleLayout = new QVBoxLayout(m_scrollContent);
    m_bubbleLayout->setContentsMargins(40, 20, 40, 20);
    m_bubbleLayout->setSpacing(12);
    m_bubbleLayout->addStretch();

    m_scrollArea->setWidget(m_scrollContent);
    mainLayout->addWidget(m_scrollArea, 1);

    // ---- 输入区 ----
    auto* inputArea = new QWidget(this);
    inputArea->setObjectName("chatInputArea");
    inputArea->setFixedHeight(84);

    auto* inputLayout = new QHBoxLayout(inputArea);
    inputLayout->setContentsMargins(24, 12, 24, 12);
    inputLayout->setSpacing(12);

    m_inputEdit = new QTextEdit(inputArea);
    m_inputEdit->setObjectName("chatInput");
    m_inputEdit->setPlaceholderText("输入问题，Ctrl+Enter 发送...");
    m_inputEdit->setFixedHeight(48);
    m_inputEdit->installEventFilter(this);

    m_sendBtn = new QPushButton("发送", inputArea);
    m_sendBtn->setObjectName("btnPrimary");
    m_sendBtn->setFixedSize(80, 32);
    connect(m_sendBtn, &QPushButton::clicked, this, &ChatPage::onSendClicked);

    inputLayout->addWidget(m_inputEdit, 1);
    inputLayout->addWidget(m_sendBtn, 0, Qt::AlignBottom);

    mainLayout->addWidget(inputArea);
    resetConversation();
}

void ChatPage::resetConversation()
{
    if (m_streamTimer) {
        m_streamTimer->stop();
    }

    m_sessionId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_contextRounds.clear();
    m_lastUserQuery.clear();
    m_streamBubble = nullptr;
    m_streamFullText.clear();
    m_streamIndex = 0;
    m_pendingChart = nullptr;
    m_pendingSuggestions.clear();
    m_pendingQueryDesc.clear();
    m_pendingSqlSummary.clear();
    m_pendingIndicatorName.clear();
    m_pendingSourceDesc.clear();
    m_loadingBubble = nullptr;
    m_loadingLabel = nullptr;
    m_isLoading = false;
    if (m_sendBtn) m_sendBtn->setEnabled(true);
    if (m_inputEdit) {
        m_inputEdit->setReadOnly(false);
        m_inputEdit->clear();
    }

    if (m_bubbleLayout) {
        while (m_bubbleLayout->count() > 1) {
            QLayoutItem* item = m_bubbleLayout->takeAt(0);
            if (item->widget()) {
                delete item->widget();
            }
            delete item;
        }
    }

    appendWelcomeContent();
}

void ChatPage::appendWelcomeContent()
{
    appendSystemBubble("您好！我是经营分析智能体，您可以用自然语言提问，例如：");

    QStringList welcomeSuggestions {
        "查看2024年5月各省营收排名",
        "对比江苏省和浙江省近三个月营收趋势",
        "当前月度KPI完成率多少？"
    };
    auto* welcomeSugBar = new SuggestionBar(welcomeSuggestions, m_scrollContent);
    auto* sugWrapper = new QWidget(m_scrollContent);
    auto* sugLayout = new QHBoxLayout(sugWrapper);
    sugLayout->setContentsMargins(0, 4, 24, 8);
    sugLayout->addWidget(welcomeSugBar);
    sugLayout->addStretch();
    connect(welcomeSugBar, &SuggestionBar::suggestionClicked,
            this, &ChatPage::onSuggestionClicked);
    m_bubbleLayout->insertWidget(m_bubbleLayout->count() - 1, sugWrapper);
}

bool ChatPage::eventFilter(QObject* obj, QEvent* event)
{
    if (obj == m_inputEdit && event->type() == QEvent::KeyPress) {
        auto* ke = static_cast<QKeyEvent*>(event);
        // Ctrl+Enter 发送
        if ((ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter)
            && (ke->modifiers() & Qt::ControlModifier)) {
            onSendClicked();
            return true;
        }
    }
    return QWidget::eventFilter(obj, event);
}

void ChatPage::onSendClicked()
{
    if (m_isLoading) return;

    const QString text = m_inputEdit->toPlainText().trimmed();
    if (text.isEmpty()) return;

    m_inputEdit->clear();
    m_lastUserQuery = text;

    appendUserBubble(text);
    appendLoadingBubble();
    setLoading(true);

    m_apiClient->naturalQuery(text, m_sessionId, m_contextRounds);
}

void ChatPage::onInputReturnPressed()
{
    onSendClicked();
}

void ChatPage::onQueryFinished(const ApiResponse& response)
{
    removeLoadingBubble();

    if (!response.isSuccess()) {
        appendSystemBubble("抱歉，查询失败：" + response.message);
        setLoading(false);
        return;
    }

    const QJsonObject& data = response.data;
    const QString answerText = data["answer_text"].toString();

    // 解析置信度与警告
    double confidence = data["confidence"].toDouble(0.0);
    QString parseWarning = data["parse_warning"].toString();

    // 图表
    m_pendingChart = nullptr;
    if (data.contains("chart") && !data["chart"].isNull()) {
        ChartResult cr = ChartResult::fromJson(data["chart"].toObject());
        if (!cr.isEmpty()) {
            m_pendingChart = new ChartWidget(cr);
        }
    }

    // 推荐问题
    m_pendingSuggestions.clear();
    if (data.contains("suggestions")) {
        const auto arr = data["suggestions"].toArray();
        for (const auto& s : arr) {
            m_pendingSuggestions << s.toString();
        }
    }

    // IQ-05: 查询逻辑透明度
    m_pendingQueryDesc.clear();
    m_pendingSqlSummary.clear();
    m_pendingIndicatorName.clear();
    m_pendingSourceDesc.clear();
    if (data.contains("query_logic") && !data["query_logic"].isNull()) {
        const QJsonObject& ql = data["query_logic"].toObject();
        m_pendingQueryDesc     = ql["description"].toString();
        m_pendingSqlSummary    = ql["sql_summary"].toString();
        m_pendingIndicatorName = ql["indicator_name"].toString();
        m_pendingSourceDesc    = ql["source_desc"].toString();
    }

    // 将回答摘要加入上下文（最多3轮）
    QString answerSummary = answerText.isEmpty()
                            ? (m_pendingChart ? "（图表结果）" : "（无数据）")
                            : answerText.left(100);
    m_contextRounds.append({m_lastUserQuery, answerSummary});
    if (m_contextRounds.size() > 3) {
        m_contextRounds.removeFirst();
    }

    // 低置信度警告拼接到回答文本中
    m_streamFullText = answerText;
    if (confidence > 0 && confidence < 0.5) {
        m_streamFullText += QString("\n\n⚠️ 解析置信度较低（%1%），结果可能不精确。").arg(static_cast<int>(confidence * 100));
    }
    if (!parseWarning.isEmpty()) {
        m_streamFullText += QString("\n💡 %1").arg(parseWarning);
    }

    // 无文字 → 直接显示图表
    if (m_streamFullText.isEmpty()) {
        finishStreaming();
        setLoading(false);
        return;
    }

    // 创建空系统气泡，用于逐字填充
    auto* wrapper = new QWidget(m_scrollContent);
    auto* wl = new QHBoxLayout(wrapper);
    wl->setContentsMargins(0, 4, 24, 4);
    wl->setSpacing(0);

    m_streamBubble = new ChatBubble(ChatBubble::BubbleType::System, "", wrapper);
    int availW = m_scrollArea->viewport()->width() - 80;
    int maxW = static_cast<int>(availW * 0.85);
    m_streamBubble->setMaxBubbleWidth(qMax(maxW, 600));

    wl->addWidget(m_streamBubble);
    wl->addStretch();
    m_bubbleLayout->insertWidget(m_bubbleLayout->count() - 1, wrapper);
    scrollToBottom();

    // 定时器：每 25ms 显示 2 个字符
    if (!m_streamTimer) {
        m_streamTimer = new QTimer(this);
        connect(m_streamTimer, &QTimer::timeout, this, &ChatPage::onStreamTick);
    }
    m_streamIndex = 0;
    m_streamTimer->start(25);
}

void ChatPage::onStreamTick()
{
    if (!m_streamBubble || m_streamFullText.isEmpty()) {
        m_streamTimer->stop();
        setLoading(false);
        return;
    }

    // 每 tick 显示 2 个字符（中文/英文均按字符计数）
    m_streamIndex = qMin(m_streamIndex + 2, m_streamFullText.length());
    m_streamBubble->setText(m_streamFullText.left(m_streamIndex));
    scrollToBottom();

    if (m_streamIndex >= m_streamFullText.length()) {
        m_streamTimer->stop();
        finishStreaming();
        setLoading(false);
    }
}

void ChatPage::finishStreaming()
{
    // 在气泡内追加图表、查询逻辑、推荐问题
    if (m_streamBubble) {
        if (m_pendingChart) {
            m_streamBubble->embedWidget(m_pendingChart);
            m_pendingChart = nullptr;
        }
        if (!m_pendingQueryDesc.isEmpty() || !m_pendingSqlSummary.isEmpty()) {
            m_streamBubble->showQueryLogic(
                m_pendingQueryDesc, m_pendingSqlSummary,
                m_pendingIndicatorName, m_pendingSourceDesc);
        }
    }

    // 推荐问题条
    if (!m_pendingSuggestions.isEmpty()) {
        auto* sugBar = new SuggestionBar(m_pendingSuggestions, m_scrollContent);
        auto* sugWrapper = new QWidget(m_scrollContent);
        auto* sl = new QHBoxLayout(sugWrapper);
        sl->setContentsMargins(0, 4, 24, 8);
        sl->addWidget(sugBar);
        sl->addStretch();
        connect(sugBar, &SuggestionBar::suggestionClicked,
                this, &ChatPage::onSuggestionClicked);
        m_bubbleLayout->insertWidget(m_bubbleLayout->count() - 1, sugWrapper);
        m_pendingSuggestions.clear();
    }

    m_streamBubble = nullptr;
    scrollToBottom();
}

void ChatPage::onSuggestionClicked(const QString& text)
{
    m_inputEdit->setPlainText(text);
    m_inputEdit->setFocus();
}

void ChatPage::appendUserBubble(const QString& text)
{
    auto* bubble = new ChatBubble(ChatBubble::BubbleType::User, text, m_scrollContent);
    bubble->setMaxBubbleWidth(calcBubbleMaxWidth());
    // 用户气泡靠右
    auto* wrapper = new QWidget(m_scrollContent);
    auto* wl = new QHBoxLayout(wrapper);
    wl->setContentsMargins(24, 4, 0, 4);
    wl->addStretch();
    wl->addWidget(bubble);
    m_bubbleLayout->insertWidget(m_bubbleLayout->count() - 1, wrapper);
    scrollToBottom();
}

void ChatPage::appendSystemBubble(const QString& text,
                                   const ChartWidget* chart,
                                   const QStringList& suggestions,
                                   const QString& queryDesc,
                                   const QString& sqlSummary,
                                   const QString& indicatorName,
                                   const QString& sourceDesc)
{
    auto* wrapper = new QWidget(m_scrollContent);
    auto* wl = new QHBoxLayout(wrapper);
    wl->setContentsMargins(0, 4, 24, 4);
    wl->setSpacing(0);

    auto* bubble = new ChatBubble(ChatBubble::BubbleType::System, text, wrapper);
    int availW = m_scrollArea->viewport()->width() - 80;
    int maxW = static_cast<int>(availW * 0.85);
    bubble->setMaxBubbleWidth(qMax(maxW, 600));

    if (chart) {
        // 将 chart 的所有权转给 bubble
        auto* nonConstChart = const_cast<ChartWidget*>(chart);
        bubble->embedWidget(nonConstChart);
    }

    // IQ-05: 查询逻辑透明度
    if (!queryDesc.isEmpty() || !sqlSummary.isEmpty()) {
        bubble->showQueryLogic(queryDesc, sqlSummary, indicatorName, sourceDesc);
    }

    wl->addWidget(bubble);
    wl->addStretch();

    m_bubbleLayout->insertWidget(m_bubbleLayout->count() - 1, wrapper);

    if (!suggestions.isEmpty()) {
        auto* sugBar = new SuggestionBar(suggestions, m_scrollContent);
        auto* sugWrapper = new QWidget(m_scrollContent);
        auto* sl = new QHBoxLayout(sugWrapper);
        sl->setContentsMargins(0, 4, 24, 8);
        sl->addWidget(sugBar);
        sl->addStretch();
        connect(sugBar, &SuggestionBar::suggestionClicked,
                this, &ChatPage::onSuggestionClicked);
        m_bubbleLayout->insertWidget(m_bubbleLayout->count() - 1, sugWrapper);
    }

    scrollToBottom();
}

void ChatPage::appendLoadingBubble()
{
    m_loadingBubble = new QWidget(m_scrollContent);
    auto* wl = new QHBoxLayout(m_loadingBubble);
    wl->setContentsMargins(0, 4, 24, 4);
    m_loadingLabel = new QLabel("正在思考中...", m_loadingBubble);
    m_loadingLabel->setObjectName("loadingLabel");
    wl->addWidget(m_loadingLabel);
    wl->addStretch();
    m_bubbleLayout->insertWidget(m_bubbleLayout->count() - 1, m_loadingBubble);
    scrollToBottom();
}

void ChatPage::removeLoadingBubble()
{
    if (m_loadingBubble) {
        m_bubbleLayout->removeWidget(m_loadingBubble);
        delete m_loadingBubble;
        m_loadingBubble = nullptr;
        m_loadingLabel = nullptr;
    }
}

void ChatPage::setLoading(bool loading)
{
    m_isLoading = loading;
    m_sendBtn->setEnabled(!loading);
    m_inputEdit->setReadOnly(loading);
}

void ChatPage::scrollToBottom()
{
    QTimer::singleShot(50, this, [this]() {
        m_scrollArea->verticalScrollBar()->setValue(
            m_scrollArea->verticalScrollBar()->maximum());
    });
}

int ChatPage::calcBubbleMaxWidth() const
{
    int viewportW = m_scrollArea->viewport()->width();
    // 减去滚动内容左右边距 (40+40=80)
    int available = viewportW - 80;
    // 取可用宽度的 70%，至少 400px
    int maxW = static_cast<int>(available * 0.70);
    return qMax(maxW, 400);
}

void ChatPage::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    int maxW = calcBubbleMaxWidth();
    const auto bubbles = m_scrollContent->findChildren<ChatBubble*>();
    for (auto* bubble : bubbles) {
        bubble->setMaxBubbleWidth(maxW);
    }
}
