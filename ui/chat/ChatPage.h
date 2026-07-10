#pragma once
#include <QWidget>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QUuid>
#include "../../core/network/IApiClient.h"
#include "../../core/network/ApiResponse.h"

class ChatBubble;
class SuggestionBar;
class ChartWidget;

// ============================================================
// ChatPage - 智能问数页面
// 对话流：用户气泡 → 加载中 → 系统气泡(含图表/文字/推荐问题)
// ============================================================
class ChatPage : public QWidget
{
    Q_OBJECT
public:
    explicit ChatPage(IApiClient* apiClient, QWidget* parent = nullptr);
    void resetConversation();

private slots:
    void onSendClicked();
    void onQueryFinished(const ApiResponse& response);
    void onSuggestionClicked(const QString& text);
    void onInputReturnPressed();
    void onStreamTick();

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void setupUi();
    void appendWelcomeContent();
    void appendUserBubble(const QString& text);
    void appendSystemBubble(const QString& text,
                            const ChartWidget* chart = nullptr,
                            const QStringList& suggestions = {},
                            const QString& queryDesc = QString(),
                            const QString& sqlSummary = QString(),
                            const QString& indicatorName = QString(),
                            const QString& sourceDesc = QString());
    void appendLoadingBubble();
    void removeLoadingBubble();
    void setLoading(bool loading);
    void scrollToBottom();
    int calcBubbleMaxWidth() const;
    void finishStreaming();

    IApiClient*   m_apiClient;
    QString       m_sessionId;

    // 最近3轮上下文
    QList<QPair<QString,QString>> m_contextRounds;
    QString m_lastUserQuery;   // 当前轮用户问题（等待回答后加入context）

    // UI 组件
    QScrollArea*  m_scrollArea      = nullptr;
    QWidget*      m_scrollContent   = nullptr;
    QVBoxLayout*  m_bubbleLayout    = nullptr;
    QTextEdit*    m_inputEdit        = nullptr;
    QPushButton*  m_sendBtn          = nullptr;
    QLabel*       m_loadingLabel     = nullptr;
    QWidget*      m_loadingBubble    = nullptr;

    bool          m_isLoading = false;

    // 流式输出状态
    QTimer*       m_streamTimer    = nullptr;
    ChatBubble*   m_streamBubble   = nullptr;
    QString       m_streamFullText;
    int           m_streamIndex    = 0;

    // 流式完成后的附属数据
    ChartWidget*  m_pendingChart   = nullptr;
    QStringList   m_pendingSuggestions;
    QString       m_pendingQueryDesc;
    QString       m_pendingSqlSummary;
    QString       m_pendingIndicatorName;
    QString       m_pendingSourceDesc;
};
