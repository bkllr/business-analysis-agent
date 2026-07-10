# 智能问数模块实施计划

> 对应需求文档：`specs/intelligent-query.md`

## 任务总览

| 阶段 | 任务 | 涉及文件 | 优先级 |
|------|------|----------|--------|
| P0 | 后端 API 搭建 | `server/app/routers/query.py` | 高 |
| P0 | LLM 语义解析 | `server/app/llm/semantic_parser.py` | 高 |
| P0 | 前端聊天界面 | `ui/chat/ChatPage.cpp` | 高 |
| P1 | 图表嵌入渲染 | `ui/chat/ChartWidget.cpp` | 高 |
| P1 | 气泡样式优化 | `ui/chat/ChatBubble.cpp`, `light.qss` | 中 |
| P2 | 推荐问题 | `ui/chat/SuggestionBar.cpp` | 中 |
| P2 | 查询逻辑透明 | `ui/chat/ChatBubble.cpp` | 低 |

## Task 1：后端自然语言查询 API

**目标**：实现 `POST /api/v1/query/natural` 端点

**步骤**：
1. 在 `server/app/routers/query.py` 创建路由
2. 接收 `query`、`session_id`、`context_rounds` 参数
3. 调用 `semantic_parser.py` 解析自然语言
4. 执行数据库查询获取结果数据
5. 根据数据特征选择图表类型（bar/line/pie）
6. 生成推荐问题列表
7. 返回统一响应格式

**关键代码路径**：
```
server/app/routers/query.py → semantic_parser.py → database.py → 返回
```

## Task 2：DeepSeek LLM 集成

**目标**：实现语义解析，将自然语言转为结构化查询

**步骤**：
1. 在 `server/app/llm/semantic_parser.py` 中封装 DeepSeek API 调用
2. 设计 Prompt 模板：提取指标、时间、地域、分析维度
3. 解析 LLM 返回的 JSON 结构化结果
4. 计算置信度评分
5. 处理超时（60s）和异常降级
6. 在 `server/app/llm/context_manager.py` 实现多轮上下文管理

**注意事项**：
- DeepSeek API 使用 OpenAI 兼容格式
- API Key 通过环境变量 `DEEPSEEK_API_KEY` 配置
- 超时需设置 `httpx.Timeout(60.0)`

## Task 3：前端聊天界面搭建

**目标**：实现 ChatPage 完整交互逻辑

**步骤**：
1. `ChatPage.cpp` - 页面布局：标题栏 + 滚动区 + 输入区
2. 输入框 Ctrl+Enter 快捷发送（eventFilter）
3. 发送请求 → 显示加载气泡 → 接收响应 → 替换为结果气泡
4. `ChatBubble.cpp` - 气泡组件：用户蓝色/系统白色两种类型
5. 气泡宽度自适应视口（70%），最大 800px
6. `scrollToBottom()` - 新消息自动滚动到底部

**关键文件**：
- `ui/chat/ChatPage.cpp` / `.h`
- `ui/chat/ChatBubble.cpp` / `.h`
- `core/network/ApiClient.cpp`（`naturalQuery` 方法）

## Task 4：图表嵌入渲染

**目标**：在聊天气泡中嵌入 Qt Charts 图表

**步骤**：
1. `ChartWidget.cpp` - 封装 QChartView，支持柱状图/折线图/饼图
2. 根据服务端返回的 `chart.type` 自动选择图表类型
3. 图表设 `min-width: 400px`，超宽时包裹 QScrollArea 横向滚动
4. Tooltip 数值使用千分位格式化
5. 图表背景色统一白色，与气泡背景融合

## Task 5：推荐问题与查询透明度

**目标**：增强交互体验

**步骤**：
1. `SuggestionBar.cpp` - 推荐问题胶囊按钮栏
2. 点击自动填入输入框
3. 欢迎页显示 3 个示例推荐问题
4. `ChatBubble` 中添加"查看查询逻辑"展开面板
5. SQL 摘要使用深色代码块渲染

## 验证清单

- [ ] 发送自然语言问题，收到图表回答
- [ ] 低置信度时显示警告文本
- [ ] 多轮追问上下文正确传递
- [ ] 推荐问题点击自动填入
- [ ] 查询逻辑面板展开/收起正常
- [ ] 气泡宽度随窗口缩放自适应
