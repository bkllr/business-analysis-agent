# 经营分析智能体 — AI 开发说明书

> 本文档供 AI 编程助手（如 Copilot、Qoder、Claude 等）快速了解项目上下文，确保生成的代码与项目风格一致。

---

## 一、项目概述

### 1.1 功能介绍

**经营分析智能体（Business Analysis Agent）** 是面向电信/企业经营场景的全栈数据分析平台，核心能力包括：

| 模块 | 功能 |
|------|------|
| **智能问数** | 自然语言提问 → 语义解析 → 自动生成图表（柱状图/折线图/饼图） |
| **智能分析** | 同比/环比/趋势/排名/异常检测，支持按省份筛选 |
| **指标管理** | 指标分类树、CRUD、血缘追溯、版本历史 |
| **数据接入** | 外部数据源管理（MySQL/Oracle/PostgreSQL/REST）、CSV 上传、同步任务 |
| **报告生成** | Word/PDF 报告一键生成、定时推送、模板管理 |
| **系统管理** | 用户管理、审计日志、任务监控 |
| **首页概览** | KPI 卡片 + 趋势图，实时展示核心经营指标 |

### 1.2 角色权限体系

系统采用 **6 角色 RBAC** 权限模型：

| 角色 | 说明 | 核心权限 |
|------|------|----------|
| `platform_admin` | 平台管理员 | 全部功能 |
| `group_admin` | 集团管理层 | 集团级数据查看，无系统管理 |
| `indicator_admin` | 指标管理员 | 指标库维护 |
| `province_user` | 省公司业务 | 仅本省数据 |
| `city_biz` | 地市业务 | 仅本地市数据 |
| `ops_user` | 运维管理员 | 监控与审计 |

### 1.3 技术栈

| 层 | 技术 | 版本 |
|---|------|------|
| **前端** | Qt + C++17 + Qt Charts | Qt 6.11.1 / MinGW 64-bit |
| **后端** | Python + FastAPI + SQLAlchemy | Python 3.9+ |
| **数据库** | MySQL | 8.0+ |
| **鉴权** | JWT（python-jose） | — |
| **LLM** | DeepSeek（OpenAI 兼容接口） | — |
| **定时任务** | APScheduler | — |
| **样式** | QSS（Qt Style Sheets） | — |

### 1.4 环境要求

- **操作系统**：Windows 10/11 x64
- **Qt**：6.11.1（mingw_64），默认路径 `C:\Qt\6.11.1\mingw_64`
- **MinGW**：13.1.0 64-bit，路径 `C:\Qt\Tools\mingw1310_64`
- **Python**：3.9+
- **MySQL**：8.0+（Mock 模式不需要）

---

## 二、构建与测试命令

### 2.1 后端启动

```powershell
cd server

# 创建并激活虚拟环境
python -m venv venv
.\venv\Scripts\activate
pip install -r requirements.txt

# 配置环境变量
copy .env.example .env
# 编辑 .env：DATABASE_URL=mysql+mysqlconnector://root:你的密码@localhost:3306/business_analysis

# 初始化数据库（建表 + 种子数据）
python seed.py

# 启动服务（热更新）
python -m uvicorn app.main:app --host 0.0.0.0 --port 8000 --reload --reload-dir app
```

验证：浏览器打开 `http://localhost:8000/docs` 查看 Swagger 文档。

### 2.2 前端构建

```powershell
# 设置构建 PATH
$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\6.11.1\mingw_64\bin;$env:PATH"

# 首次构建（生成 Makefile）
mkdir build
cd build
qmake ..\BusinessAnalysisAgent.pro

# 编译（增量）
mingw32-make -j4

# 部署 Qt 运行时 DLL
windeployqt6 --no-translations app\release\BusinessAnalysisAgent.exe

# 启动客户端
start "" "app\release\BusinessAnalysisAgent.exe"
```

### 2.3 Mock 模式（无需后端）

```powershell
.\app\release\BusinessAnalysisAgent.exe --mock
```

所有数据从本地 `mock/mock_data/*.json` 加载，可直接预览全部 UI 功能。

### 2.4 全量重新构建

```powershell
# 清理后重建
Remove-Item -Recurse build\* -Force
cd build
qmake ..\BusinessAnalysisAgent.pro
mingw32-make -j4
```

---

## 三、代码风格指南

### 3.1 后端（Python / FastAPI）

#### 目录约定

```
server/
├── app/
│   ├── routers/       # API 路由层（每个模块一个文件）
│   ├── models/        # SQLAlchemy ORM 模型
│   ├── schemas/       # Pydantic 请求/响应 Schema
│   ├── services/      # 业务逻辑层
│   ├── middleware/     # 中间件（审计日志、地理过滤）
│   ├── auth/          # JWT 鉴权工具
│   ├── llm/           # LLM 集成（语义解析、上下文管理）
│   ├── tasks/         # 定时任务（APScheduler）
│   ├── config.py      # 配置管理
│   ├── database.py    # 数据库连接
│   └── main.py        # FastAPI 入口
├── seed.py            # 数据库初始化脚本
├── requirements.txt
└── .env
```

#### 编码规范

- **包名/模块名**：`snake_case`（如 `report_service.py`）
- **类名**：`PascalCase`（如 `ReportTask`、`IndicatorDef`）
- **函数/变量名**：`snake_case`（如 `get_report_tasks`、`user_id`）
- **API 路径**：`/api/v1/{module}/{action}`，使用 `snake_case`
- **数据库字段**：`snake_case`（如 `create_time`、`report_type`）
- **枚举值**：`snake_case`（如 `platform_admin`、`task_success`）
- **响应格式**：统一 `{"code": 200, "message": "success", "data": {...}, "suggestions": []}`
- **HTTP 状态码**：200 成功、400 参数错误、401 未认证、403 无权限、404 不存在、500 服务异常

#### 重要约定

- 所有新增路由必须在 `app/main.py` 的 `include_router` 中注册
- 新增 ORM 模型必须在 `app/models/__init__.py` 中导出
- 枚举字段（如角色、状态）在数据库中存储为 `snake_case` 小写字符串
- LLM 调用使用 DeepSeek API，接口兼容 OpenAI 格式

### 3.2 前端（Qt / C++）

#### 目录约定

```
├── core/              # 核心库
│   ├── auth/          # 认证管理（AuthManager、TokenStorage、UserModel）
│   ├── config/        # 配置与常量（AppConfig、Constants）
│   ├── models/        # 数据模型（AnalysisResult、ReportTask 等）
│   ├── network/       # 网络层（ApiClient、RequestBuilder、ApiResponse）
│   └── utils/         # 工具类
├── ui/                # 界面层（每个页面一个子目录）
│   ├── login/         # 登录对话框
│   ├── mainwindow/    # 主窗口（侧边栏 + 内容区）
│   ├── dashboard/     # 首页概览
│   ├── chat/          # 智能问数
│   ├── analysis/      # 智能分析
│   ├── indicator/     # 指标管理
│   ├── ingestion/     # 数据接入
│   ├── report/        # 报告生成
│   └── admin/         # 系统管理
├── mock/              # Mock 数据层
│   └── mock_data/     # JSON 模拟数据
└── app/               # 入口
    ├── main.cpp
    └── resources/     # 资源文件
        ├── icons/     # SVG 图标
        └── qss/       # 样式表（light.qss）
```

#### 命名规范

- **类名**：`PascalCase`（如 `AnalysisPage`、`TrendChart`）
- **成员变量**：`m_` 前缀 + `camelCase`（如 `m_apiClient`、`m_trendChart`）
- **函数名**：`camelCase`（如 `onAnalyzeClicked`、`loadIndicators`）
- **信号名**：`camelCase` + `Finished` 后缀（如 `analyzeFinished`、`loginFinished`）
- **objectName**：`camelCase`（如 `pageHeader`、`btnPrimary`、`kpiCard`）
- **常量**：枚举类 `Constants::Role`，成员 `PascalCase`

#### UI 编码规则

- 每个页面继承 `QWidget`，在构造函数中调用 `setupUi()`
- 页面数据在 `showEvent` 中延迟加载（首次可见时请求）
- 全局样式统一由 `app/resources/qss/light.qss` 控制
- 按钮使用 `objectName` 区分样式：`btnPrimary`（蓝色主操作）、`btnSecondary`（白色次操作）、`btnDanger`（红色危险操作）
- 所有 `QPushButton` 统一 `min-height: 30px`，避免全局 QSS `min-height` 覆盖组件固定高度
- 页面标题栏统一 `setFixedHeight(48)` + `objectName("pageHeader")`
- 表格内嵌按钮使用居中 `QWidget` 容器包裹

#### 网络层约定

- `IApiClient` 为纯虚接口，`ApiClient`（真实）和 `MockApiClient`（模拟）实现
- 所有 API 调用异步，通过 Qt 信号返回结果（`xxxFinished` 信号）
- 响应统一用 `ApiResponse` 封装：`isSuccess()`、`data`（QJsonObject）、`message`

### 3.3 样式表（QSS）规范

- 色板：主色 `#3b82f6`、深色 `#111827`、灰色 `#6b7280`、浅灰 `#f3f4f6`、边框 `#e5e7eb`
- 按功能分段组织：全局基础 → 侧边栏 → 顶部栏 → 按钮 → 输入控件 → 表格 → 滚动条 → 标签页 → 气泡 → 登录 → 卡片 → 杂项
- 禁止使用全局 `QPushButton { min-height: xx }` 规则，防止覆盖组件固定高度
- 新增组件样式必须使用 `objectName` 选择器，避免类型选择器污染

---

## 四、测试说明

### 4.1 后端测试

- **框架**：pytest（可选，当前以 Swagger 手动验证为主）
- **运行方式**：
  ```powershell
  cd server
  .\venv\Scripts\activate
  pytest tests/ -v
  ```
- **API 验证**：启动服务后访问 `http://localhost:8000/docs` 使用 Swagger UI 逐接口测试

### 4.2 前端测试

- **方式**：手动 UI 验证（无自动化测试框架）
- **Mock 模式验证**：使用 `--mock` 参数启动，逐页面检查功能完整性
- **验收标准**：
  - 所有页面正常渲染，无空白/截断/重叠
  - 按钮点击响应正确，加载状态显示正常
  - 跨页面信号不干扰（如 Dashboard 分析请求不影响 AnalysisPage）
  - 各角色登录后导航菜单按权限过滤

### 4.3 集成测试

- **登录流程**：6 个角色账号分别登录，验证导航菜单和权限过滤
- **智能问数**：输入自然语言（如"查询2024年5月江苏省营收"），验证图表生成
- **智能分析**：选择指标 + 分析类型 + 省份，点击开始分析
- **报告生成**：选择月份和类型，一键生成，刷新查看状态，成功后下载

### 4.4 测试账号

| 账号 | 密码 | 角色 | 可见页面 |
|------|------|------|----------|
| `admin` | `admin123` | platform_admin | 全部 |
| `group_admin` | `123456` | group_admin | 首页/问数/分析/指标/报告 |
| `indicator_admin` | `123456` | indicator_admin | 首页/问数/分析/指标 |
| `province_user` | `123456` | province_user | 首页/问数/分析/报告 |
| `city_user` | `123456` | city_biz | 首页/问数/分析/报告 |
| `ops_user` | `123456` | ops_user | 首页/问数/分析/数据接入/系统管理 |

---

## 五、注意事项

1. **枚举格式**：服务端存储 `snake_case`（如 `platform_admin`），客户端需 `toLower()` 后比对
2. **信号干扰**：多个页面连接同一信号时，必须加 `isVisible()` 保护
3. **QSS 与 setFixedHeight 冲突**：全局 QSS 的 `min-height` 会覆盖 C++ 的 `setFixedHeight`
4. **DLL 部署**：每次构建后需运行 `windeployqt6` 复制运行时依赖
5. **Mock 与真实后端切换**：通过 `--mock` 启动参数控制，`ApiClient` 和 `MockApiClient` 实现同一接口
