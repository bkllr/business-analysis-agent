# 经营分析智能体 (Business Analysis Agent)

基于 Qt 6 + FastAPI 的全栈经营数据分析平台，支持智能问数、多维分析、报告生成、数据接入等功能。

## 技术栈

| 层 | 技术 |
|---|---|
| 前端 | Qt 6.11.1 + C++17 + Qt Charts + mingw_64 |
| 后端 | Python 3.9+ / FastAPI / SQLAlchemy / MySQL |
| 鉴权 | JWT (python-jose) |
| LLM | DeepSeek (OpenAI 兼容接口) |
| 定时 | APScheduler |

---

## 快速开始

### 环境要求

- **Windows 10/11 x64**
- **Qt 6.11.1** (mingw_64)，默认路径 `C:\Qt\6.11.1\mingw_64`
- **Python 3.9+**
- **MySQL 8.0+** (可选，Mock 模式不需要)

### 1. 克隆

```bash
git clone https://github.com/bkllr/business-analysis-agent.git
cd business-analysis-agent
```

### 2. 后端 (FastAPI)

```powershell
cd server

# 创建虚拟环境
python -m venv venv
.\venv\Scripts\activate
pip install -r requirements.txt

# 配置 .env
copy .env.example .env
# 编辑 .env 修改数据库连接:
#   DATABASE_URL=mysql+mysqlconnector://root:你的密码@localhost:3306/business_analysis

# 初始化数据库 (建表 + 种子数据)
python seed.py

# 启动服务端
python -m uvicorn app.main:app --host 0.0.0.0 --port 8000 --reload --reload-dir app
```

验证: 浏览器打开 `http://localhost:8000/docs` 应看到 Swagger 文档。

### 3. 前端 (Qt)

```powershell
# 设置构建 PATH
$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\6.11.1\mingw_64\bin;$env:PATH"

# 构建
mkdir build
cd build
qmake ../BusinessAnalysisAgent.pro
mingw32-make -j4

# 部署 Qt DLL
windeployqt6 --no-translations app\release\BusinessAnalysisAgent.exe

# 启动
start "" "app\release\BusinessAnalysisAgent.exe"
```

### Mock 模式 (无需数据库/后端)

```powershell
.\app\release\BusinessAnalysisAgent.exe --mock
```

所有数据从本地 JSON 模拟，可直接预览全部 UI 功能。

## 测试账号

| 账号 | 密码 | 角色 |
|---|---|---|
| `admin` | `admin123` | 集团管理员 |
| `province_user` | `123456` | 省级业务 (江苏) |
| `ops_user` | `123456` | 运维管理员 |
| `indicator_admin` | `123456` | 指标管理员 |
| `platform_admin` | `123456` | 平台管理员 |

## 一键启动

项目根目录的 `restart_all.bat` 可一键完成: 停止旧进程 → 启动后端 → 构建前端 → 启动客户端。

使用前需修改脚本内的路径常量:
```bat
set "PROJECT=C:\你的路径\business-analysis-agent"
set "QT_TOOLS=C:\Qt\Tools\mingw1310_64\bin"
set "QT_LIBS=C:\Qt\6.11.1\mingw_64\bin"
```

## 项目结构

```
├── core/            # C++ 核心库 (网络/认证/配置/模型)
├── mock/            # Mock 数据层 (本地 JSON 模拟)
├── ui/              # Qt 界面层 (登录/仪表盘/分析/指标/报告/管理)
├── app/             # 客户端入口 (main.cpp + 资源)
├── server/          # FastAPI 后端
│   ├── app/routers/    # API 路由 (auth/query/analysis/indicators/ingestion/report/admin)
│   ├── app/models/     # ORM 模型
│   ├── app/services/   # 业务逻辑 (报告生成/质量校验)
│   └── scripts/        # SQL 脚本 + init_database.sql
├── build/           # 构建输出 (gitignore)
└── restart_all.bat  # 一键启动脚本
```

## API 概览

| 模块 | 端点 | 说明 |
|---|---|---|
| 认证 | `POST /api/v1/auth/login` | 用户名密码登录 |
| 智能问数 | `POST /api/v1/query/natural` | 自然语言 → 图表 |
| 智能分析 | `POST /api/v1/analysis/analyze` | 同比/环比/趋势/排名 |
| 根因分析 | `POST /api/v1/analysis/root-cause` | 异常指标根因定位 |
| 专题分析 | `GET/POST /api/v1/analysis/topics` | 预定义主题一键分析 |
| 指标管理 | `GET/PUT /api/v1/indicators` | 指标 CRUD + 资产目录 |
| 指标血缘 | `GET /api/v1/indicators/{code}/lineage` | 上下游依赖关系 |
| 指标版本 | `GET /api/v1/indicators/{code}/versions` | 变更历史追溯 |
| 数据接入 | `GET/POST /api/v1/ingestion/sources` | 数据源管理 |
| CSV上传 | `POST /api/v1/ingestion/upload-csv` | 文件导入 |
| 报告管理 | `GET/POST /api/v1/report` | 报告生成与下载 |
| 报告模板 | `GET/POST/PUT/DELETE /api/v1/report/templates` | 模板 CRUD + 定时 |
| 系统管理 | `GET/PUT /api/v1/admin` | 用户/审计/任务监控 |
