# 智能分析模块实施计划

> 对应需求文档：`specs/multi-dimensional-analysis.md`

## 任务总览

| 阶段 | 任务 | 涉及文件 | 优先级 |
|------|------|----------|--------|
| P0 | 后端分析 API | `server/app/routers/analysis.py` | 高 |
| P0 | 前端工具栏 | `ui/analysis/AnalysisPage.cpp` | 高 |
| P1 | 同比/环比卡片 | `ui/analysis/AnalysisCard.cpp` | 高 |
| P1 | 趋势折线图 | `ui/analysis/TrendChart.cpp` | 高 |
| P1 | 排名表格 | `ui/analysis/RankingTable.cpp` | 高 |
| P2 | 异常检测 | `server/app/routers/analysis.py` | 中 |
| P2 | 省份筛选 | `ui/analysis/AnalysisPage.cpp` | 中 |

## Task 1：后端多维分析 API

**目标**：实现 `POST /api/v1/analysis/analyze` 端点，支持 5 种分析类型

**步骤**：
1. 在 `server/app/routers/analysis.py` 创建路由
2. 接收 `indicator_code`、`type`、`period`、`province_code` 参数
3. 根据 type 分发到不同分析逻辑：
   - `yoy`：查询当期和去年同期数据，计算同比变化率
   - `mom`：查询当期和上一期数据，计算环比变化率
   - `trend`：查询最近 12 期数据
   - `ranking`：按省份维度聚合排序
   - `anomaly`：基于标准差检测异常值
4. 返回统一的 `{ title, unit, type, items }` 格式

**数据库查询**：
```sql
SELECT province_code, stat_period, value
FROM indicator_wide_table
WHERE indicator_code = :code AND stat_period = :period
```

## Task 2：前端分析页面布局

**目标**：搭建 AnalysisPage 工具栏 + 结果区

**步骤**：
1. 页面标题栏 48px（`pageHeader`）
2. 工具栏：指标下拉(140px) + 时间下拉(95px) + 省份下拉(75px) + 5个类型按钮 + 开始分析按钮
3. 结果滚动区：动态插入卡片/图表/表格
4. 空状态提示居中显示
5. 加载状态控制

**信号隔离关键点**：
```cpp
void AnalysisPage::onAnalyzeFinished(const ApiResponse& response) {
    if (!isVisible()) return;  // 防止被 Dashboard 信号干扰
    // ...
}
```

## Task 3：同比/环比卡片组件

**目标**：实现 AnalysisCard 横向卡片流

**步骤**：
1. `AnalysisCard.cpp` - 单张卡片：标签 + 当期值 + 变化率 + 对比期值
2. 变化率用 ▲/▼ 箭头 + 颜色（绿色上升/红色下降）
3. 异常标记（AnomalyFlag）覆盖箭头方向
4. 卡片容器使用 QHBoxLayout + addStretch 横向流式排列
5. 卡片最小宽度 175px，最大 260px

**样式**：
- 使用 `#analysisCard` objectName
- QSS：白色底 + 1px 边框 + 8px 圆角

## Task 4：趋势折线图组件

**目标**：使用 Qt Charts 渲染趋势图

**步骤**：
1. `TrendChart.cpp` - 封装 QChart + QLineSeries + QValueAxis
2. X 轴为时间（月份），Y 轴为指标数值
3. 图表标题显示指标名称
4. 支持数据点高亮和 Tooltip
5. 图表背景色统一白色

**关键代码**：
```cpp
auto* series = new QLineSeries();
for (const auto& item : result.items) {
    series->append(index, item.current);
}
chart->addSeries(series);
```

## Task 5：排名表格组件

**目标**：实现 RankingTable 数据表格

**步骤**：
1. `RankingTable.cpp` - QTableWidget 封装
2. 列：排名、名称、数值、变化率
3. 变化率列带颜色标记
4. 交替行色、整行选中
5. 表格列宽自适应

## Task 6：异常检测与省份筛选

**目标**：扩展分析能力

**步骤**：
1. 后端新增 `/api/v1/analysis/anomaly` 端点
2. 异常检测算法：基于可配置阈值（`ANOMALY_THRESHOLD_PCT`，默认 ±15%）检测同比变化率异常
3. 仅返回变化率超过阈值的省份/城市
4. 前端省份下拉框：全国 + 6 省
5. 省份 code 作为 API 参数传递
6. 异常结果复用 RankingTable 展示

## Task 7：轻量趋势预警

**目标**：实现基于移动平均的趋势预测和预警

**步骤**：
1. 后端新增 `/api/v1/analysis/forecast` 端点
2. 实现 `_moving_average_forecast()` 函数：滚动均值 + 简单趋势修正（最近 3 期平均变化率 × 0.5）
3. 查询近 12 个月实际值，生成未来 3 个月预测值
4. 预测值与近 3 期均值对比，超阈值标记预警点
5. 返回 `ChartData` 包含两条折线：实际值序列 + 预测值序列
6. 历史数据少于 3 期时返回 400 错误
7. 前端复用趋势图组件，用不同颜色区分实际值和预测值曲线

**关键代码**：
```python
def _moving_average_forecast(values, horizon=3, window=3):
    for _ in range(horizon):
        recent = history[-window:]
        base = sum(recent) / len(recent)
        trend = sum(diffs) / len(diffs) * 0.5  # 趋势修正
        predicted = max(base + trend, 0.0)
```

## Task 8：根因关联分析

**目标**：异常指标自动关联同分类相关指标

**步骤**：
1. 后端新增 `/api/v1/analysis/root-cause` 端点
2. 目标指标未异常时直接返回空结果
3. 从 `indicator_definitions` 查询同分类的其他指标
4. 批量查询同分类指标的当期和去年同期数据
5. 筛选同方向且变化幅度超过阈值的指标
6. 计算关联度评分（基于变化率差异的相似度）
7. 返回 Top N 根因，含解释文本

## Task 9：专题分析

**目标**：预定义主题一键多指标分析

**步骤**：
1. 数据库新增 `analysis_topics` 表，包含 `sections` JSON 字段
2. 每个 Section 定义：分析类型（trend/ranking/yoy）、指标代码、标题
3. `GET /api/v1/analysis/topics` 返回可用主题列表
4. `POST /api/v1/analysis/topic` 接收主题代码和月份，依次执行所有 Section
5. 每个 Section 调用对应的分析逻辑（复用已有的 trend/ranking/yoy 函数）
6. 单个 Section 失败不影响其他 Section，记录警告日志

## 验证清单

- [ ] 5 种分析类型分别返回正确结果形式
- [ ] 同比/环比结果以卡片流展示
- [ ] 趋势结果以折线图展示
- [ ] 排名/异常结果以表格展示
- [ ] 省份筛选生效
- [ ] 切换分析类型不出现空白页
- [ ] Dashboard 分析请求不影响分析页
- [ ] 趋势预警展示实际值+预测值双折线，超阈值点红色标注
- [ ] 根因分析返回同分类相关指标，含关联度评分
- [ ] 专题分析一键执行多指标多分析类型
