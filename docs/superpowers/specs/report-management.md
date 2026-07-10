# 报告管理模块需求规格

## 概述

报告管理模块支持经营分析报告的生成、查看、下载和模板管理。用户可按月份和格式类型提交生成任务，系统异步处理并提供下载。

## 用户故事

- 作为**业务人员**，我希望按月生成 Word/PDF 经营分析报告，下载后用于汇报。
- 作为**管理层**，我希望查看历史报告列表和生成状态，追踪报告产出情况。
- 作为**平台管理员**，我希望管理报告模板并配置定时推送规则。

## 功能需求

### RM-01：报告生成

- 选择月份（下拉框，最近 24 个月）和报告类型（Word / PDF）
- 点击“一键生成”提交任务
- 生成期间按钮禁用，状态栏显示“报告生成中，请稍候...”
- 生成成功后 1 秒自动刷新列表
- 生成失败显示错误原因

**报告内容结构**：

1. **标题页**：经营分析月报 - YYYY-MM + 生成时间 + 生成人
2. **第一节：核心指标概览**
   - 按指标分组汇总全国数据，生成 5 列表格：指标名称 / 全国合计 / 单位 / 同比(平均) / 环比(平均)
   - 同比和环比取各省平均值，使用 `Light Grid Accent 1` 表格样式
   - 数据来源：从 `indicator_wide_table` 宽表查询，按用户地理权限过滤
   - 普通用户只能看到本省数据，集团管理员和平台管理员看全国
3. **第二节：指标分析小结**
   - 按总值降序取 Top 15 指标
   - 每个指标生成摘要文本：全国合计 + 省均 + 省份数
   - 使用项目符号列表格式

**Word 生成（python-docx）**：
- 使用 `docx.Document()` 创建文档
- 表格样式：`Light Grid Accent 1`
- 标题居中，生成信息左对齐
- 文件保存到 `server/storage/reports/{year}/{month}/report_{task_id}.docx`

**PDF 生成（reportlab）**：
- 使用 `SimpleDocTemplate` + A4 页面
- 自动检测系统中文字体：优先宋体(simsun.ttc) → 微软雅黑(msyh.ttc) → 文泉驿正黑
- 表头蓝色背景(#2563EB) + 白色文字，交替行色(白色/#F1F5F9)
- 文件保存到 `server/storage/reports/{year}/{month}/report_{task_id}.pdf`

### RM-02：历史报告列表

- 表格列：ID、月份、类型、状态、创建时间、操作
- 状态颜色：成功（绿色 #10B981）、失败（红色 #EF4444）、进行中（橙色 #F59E0B）
- 表格交替行色，整行选中高亮
- 默认显示最近 20 条记录

### RM-03：报告下载

- 仅"成功"状态显示下载按钮
- 下载按钮居中显示在操作列（44×22px，蓝色圆角）
- 点击弹出文件保存对话框，默认目录为系统下载文件夹
- 下载文件名格式：`report_{task_id}.{ext}`
- 下载失败显示具体错误（403 无权 / 401 过期 / 其他）

### RM-04：报告模板管理（P1 二期）

- 模板 CRUD：名称、描述、关联指标 JSON 列表、生成频率
- 模板表格：ID、名称、频率、状态、操作
- 支持手动触发模板生成
- 数据库表：`report_templates`，包含 `indicators`（JSON 数组）和 `frequency` 字段
- 每个模板可关联多个指标代码，生成时只查询模板指定的指标
- 模板状态：启用 / 禁用

### RM-05：定时推送（P1 二期）

- 配置推送时间（默认每日 08:00）
- 使用 APScheduler 的 CronTrigger 调度
- 按模板自动生成报告并标记为“自动”来源（`created_by` 设为系统账号）
- 任务监控面板显示定时任务状态（下次执行时间、上次执行结果）
- 生成失败时记录错误日志，不影响下一个定时任务

### RM-06：报告存储与权限

- 文件存储路径：`server/storage/reports/{year}/{month}/report_{task_id}.{ext}`
- 目录自动创建，不需要手动建目录
- 下载时验证权限：只能下载自己创建的报告，或管理员可以下载所有报告
- 下载响应设置 `Content-Disposition: attachment; filename="report_{task_id}.{ext}"`

## 非功能需求

- 报告生成任务异步执行，不阻塞前端
- 文件大小上限 50MB
- 下载支持断点续传（HTTP Range 头）

## 接口契约

```
POST /api/v1/report/generate
Request:  { "month": "2024-06", "report_type": "word"|"pdf" }
Response: { "code": 200, "data": { "task_id": number } }

GET /api/v1/report/tasks?limit=20
Response: {
  "code": 200,
  "data": {
    "items": [{ "id": number, "month": string, "report_type": string, "status": string, "create_time": string }]
  }
}

GET /api/v1/report/download/{task_id}
Response: 文件流（Content-Disposition: attachment）
```

## 验收标准

1. 选择"2024-06" + "Word"，点击生成，状态变为"进行中"后变为"成功"
2. 成功状态行出现蓝色下载按钮，点击弹出保存对话框
3. 下载完成后文件可正常打开
4. 无权下载时显示"无权下载该报告（403）"
5. 刷新列表后所有记录正确显示
