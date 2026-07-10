# 报告管理模块实施计划

> 对应需求文档：`specs/report-management.md`

## 任务总览

| 阶段 | 任务 | 涉及文件 | 优先级 |
|------|------|----------|--------|
| P0 | 后端报告 API | `server/app/routers/report.py` | 高 |
| P0 | 报告生成服务 | `server/app/services/report_service.py` | 高 |
| P0 | 前端报告页面 | `ui/report/ReportPage.cpp` | 高 |
| P1 | 报告下载 | `core/network/ApiClient.cpp` | 高 |
| P2 | 报告模板管理 | `server/app/routers/report.py` | 中 |
| P2 | 定时推送 | `server/app/tasks/scheduler.py` | 低 |

## Task 1：后端报告生成 API

**目标**：实现报告生成、列表查询、下载三个核心端点

**步骤**：
1. `POST /api/v1/report/generate` — 创建报告生成任务
   - 参数：`month`（YYYY-MM）、`report_type`（word/pdf）
   - 创建 `report_tasks` 记录，状态设为 `pending`
   - 异步调用 `report_service.py` 生成文档
   - 返回 `task_id`
2. `GET /api/v1/report/tasks?limit=20` — 查询任务列表
   - 按创建时间倒序
   - 返回 `items` 数组
3. `GET /api/v1/report/download/{task_id}` — 下载文件
   - 验证用户权限（报告所属省份 or 管理员）
   - 返回文件流，设置 `Content-Disposition`

**数据库表**：
```sql
CREATE TABLE report_tasks (
    id INT PRIMARY KEY AUTO_INCREMENT,
    month VARCHAR(7),
    report_type ENUM('word','pdf'),
    status ENUM('pending','success','failed'),
    file_path VARCHAR(255),
    created_by INT,
    create_time DATETIME DEFAULT CURRENT_TIMESTAMP
);
```

## Task 2：报告生成服务

**目标**：异步生成 Word/PDF 文件

**步骤**：
1. `report_service.py` — 封装文档生成逻辑
2. 实现 `_query_indicator_data()` 函数：
   - 从 `indicator_wide_table` 宽表查询指定月份数据
   - 按用户地理权限过滤（集团角色看全国，普通用户看本省）
   - 同时查询去年同期和上月数据，计算同比/环比变化率
3. Word 报告生成（`python-docx`）：
   - 标题：`doc.add_heading(f"经营分析月报 - {month}", level=0)`，居中
   - 生成信息行：生成时间 + 生成人
   - **第一节：核心指标概览**：按指标分组汇总，生成 5 列表格（指标名称/全国合计/单位/同比/环比），表格样式 `Light Grid Accent 1`
   - **第二节：指标分析小结**：按总值降序取 Top 15 指标，每项生成摘要文本（全国合计 + 省均 + 省份数）
4. PDF 报告生成（`reportlab`）：
   - 自动检测系统中文字体：优先宋体(simsun.ttc) → 微软雅黑(msyh.ttc) → 文泉驿正黑
   - 使用 `SimpleDocTemplate` + A4 页面
   - 表头蓝色背景(#2563EB) + 白色文字，交替行色(白色/#F1F5F9)
   - 使用 `Paragraph` + 自定义 `ParagraphStyle` 确保中文正确渲染
5. 文件保存到 `server/storage/reports/{year}/{month}/`
6. 生成成功更新状态为 `success`，失败更新为 `failed`

**文件命名**：`report_{task_id}.{ext}`

## Task 3：前端报告页面

**目标**：实现 ReportPage 完整交互

**步骤**：
1. 页面标题栏 48px
2. 操作区：月份下拉(130px) + 类型下拉(100px) + 一键生成按钮(96×32) + 状态标签 + 刷新列表按钮
3. 历史报告表格：
   - 6 列：ID(50px) / 月份(100px) / 类型(70px) / 状态(80px) / 创建时间(stretch) / 操作(80px)
   - 状态列颜色标记
   - 操作列：成功状态显示下载按钮（44×22px 蓝色居中）
4. 生成中禁用按钮 + 状态文字提示
5. 成功后延迟 1 秒自动刷新

**下载按钮居中方案**：
```cpp
auto* container = new QWidget();
auto* cl = new QHBoxLayout(container);
cl->setAlignment(Qt::AlignCenter);
auto* dlBtn = new QPushButton("下载");
dlBtn->setFixedSize(44, 22);
cl->addWidget(dlBtn);
table->setCellWidget(row, 5, container);
```

## Task 4：报告下载功能

**目标**：实现文件下载 + 错误处理

**步骤**：
1. `ApiClient.cpp` — `downloadReport(taskId, savePath)` 方法
2. 使用 `QNetworkAccessManager` 发送 GET 请求
3. 响应写入本地文件
4. 错误处理：
   - 403 → "无权下载该报告"
   - 401 → "登录已过期"
   - 其他 → 显示 HTTP 状态码和错误详情
5. 下载完成通过 `downloadReportFinished` 信号通知前端

## Task 5：报告模板管理（P1 二期）

**目标**：模板 CRUD + 定时推送

**步骤**：
1. 数据库新增 `report_templates` 表
2. 后端 CRUD 端点：`GET/POST/PUT/DELETE /api/v1/report/templates`
3. 模板字段：名称、描述、关联指标 JSON、生成频率（daily/weekly/monthly）
4. APScheduler 定时任务：按模板自动生成报告
5. 前端在管理页面新增模板管理 Tab

## 验证清单

- [ ] 提交生成任务，状态从 pending → success
- [ ] 列表正确显示所有任务记录
- [ ] 成功状态显示蓝色下载按钮
- [ ] 点击下载弹出保存对话框，文件可正常打开
- [ ] 无权下载时显示 403 错误提示
- [ ] 生成中按钮禁用，完成后自动刷新
- [ ] 刷新按钮重新加载列表
