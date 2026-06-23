#pragma once
#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>

// ============================================================
// ChatBubble - 单条对话气泡（用户/系统两种样式）
// 系统气泡支持嵌入图表、查询逻辑透明度面板
// ============================================================
class ChatBubble : public QWidget
{
    Q_OBJECT
public:
    enum class BubbleType { User, System };

    explicit ChatBubble(BubbleType type,
                        const QString& text,
                        QWidget* parent = nullptr);

    // 动态更新气泡文本（用于流式输出）
    void setText(const QString& text);

    // 系统气泡中嵌入自定义 Widget（如 ChartWidget）
    void embedWidget(QWidget* widget);

    // IQ-05: 显示查询逻辑透明度面板
    void showQueryLogic(const QString& description,
                        const QString& sqlSummary,
                        const QString& indicatorName,
                        const QString& sourceDesc);

    // 设置气泡内容区最大宽度（用于响应式布局）
    void setMaxBubbleWidth(int width);

    BubbleType bubbleType() const { return m_type; }

private slots:
    void toggleQueryLogic();

private:
    void setupUi(const QString& text);

    BubbleType    m_type;
    QVBoxLayout*  m_layout       = nullptr;
    QWidget*      m_bubbleWidget = nullptr;
    QVBoxLayout*  m_contentLayout = nullptr;
    QLabel*       m_textLabel    = nullptr;
    QWidget*      m_embeddedWidget = nullptr;

    // 查询逻辑透明度组件
    QPushButton*  m_queryLogicBtn   = nullptr;
    QWidget*      m_queryLogicPanel = nullptr;
    bool          m_queryLogicExpanded = false;
};
