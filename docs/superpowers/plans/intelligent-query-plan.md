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

## Task 2：DeepSeek LLM 集成与 Prompt 工程

**目标**：实现语义解析，将自然语言转为结构化查询

**步骤**：
1. 在 `server/app/llm/semantic_parser.py` 中封装 DeepSeek API 调用
2. 构建 `AVAILABLE_INDICATORS` 字典（38 个指标代码 → 中文描述映射）
3. 实现 `_build_system_prompt()` 动态构建 Prompt，将可用指标列表注入 System Message
4. 解析 LLM 返回的 JSON 结构化结果，提取 7 个槽位
5. LLM 未识别指标时，自动用 `_fuzzy_match_indicator()` 关键词匹配补充
6. 处理超时（25s）和异常降级
7. 在 `server/app/llm/context_manager.py` 实现多轮上下文管理

**注意事项**：
- DeepSeek API 使用 OpenAI 兼容格式（`base_url=https://api.deepseek.com`）
- API Key 通过环境变量 `OPENAI_API_KEY` 配置（.env 文件）
- 超时需设置 `timeout=25`
- API Key 失效时（401）自动降级到关键词匹配，不影响系统可用性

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
4. `ChatBubble` 中添加“查看查询逻辑”展开面板
5. SQL 摘要使用深色代码块渲染

## Task 6：对话历史存储与向量检索

**目标**：实现用户对话历史的持久化存储和语义检索

**步骤**：
1. 创建 `server/app/chat_history_store.py` 模块
2. 实现 JSONL 文件存储：每个用户一个 `user_<id>.jsonl` 文件，每行一条对话记录
3. 实现向量嵌入：优先使用 text2vec SentenceModel 生成语义向量
4. 降级方案：text2vec 不可用时使用 MD5 哈希向量（128 维）
5. 集成 ChromaDB 向量索引：`PersistentClient` 存储到 `server/chat_history/chroma/`
6. 实现 `search_user_history()` 函数：ChromaDB 优先查询，失败时降级到 JSONL 本地余弦相似度搜索
7. 查询时按 `user_id` 元数据过滤，防止跨用户历史召回
8. 在 `query.py` 中集成：新提问时自动召回 Top 3 相关历史，注入上下文
9. 在 `.gitignore` 中排除 `server/chat_history/` 目录

**关键文件**：
- `server/app/chat_history_store.py`（新增，~270 行）
- `server/requirements.txt`（新增 `chromadb`、`text2vec` 依赖）
- `server/app/routers/query.py`（集成 `append_user_history` 和 `search_user_history`）

## Task 7：快速路径与降级策略

**目标**：优化常见场景的响应速度，确保异常场景的可用性

**步骤**：
1. 在 `query.py` 中实现快速路径：检测原文含 ≥2 个省份 + 趋势关键词时，绕过 LLM 直接手工构建
2. 实现无数据自动回退：当前月份无数据时自动查询最新可用月份
3. 实现指标库相似搜索：编辑距离搜索 `indicator_definitions` 表，返回 Top 5 相近指标
4. 实现上下文继承：当前轮未识别指标时，从历史对话中继承上一轮指标
5. 在 `_build_chart()` 中实现 5 种图表类型的自动选择逻辑（bar/line/pie/horizontal_bar/gauge）

## 验证清单

- [ ] 发送自然语言问题，收到图表回答
- [ ] 低置信度时显示警告文本
- [ ] 多轮追问上下文正确传递
- [ ] 推荐问题点击自动填入
- [ ] 查询逻辑面板展开/收起正常
- [ ] 气泡宽度随窗口缩放自适应
- [ ] DeepSeek API Key 失效时自动降级到关键词匹配
- [ ] 多省份趋势对比触发快速路径，返回多折线图
- [ ] 对话历史正确保存到 JSONL 文件
- [ ] 向量检索能召回相关历史对话辅助解析
