"""
经营分析智能体 - 服务端一键启动脚本

使用 uvicorn 以热重载模式启动 FastAPI 应用。
在 server/ 目录下执行：
    python run.py
"""
import uvicorn

if __name__ == "__main__":
    uvicorn.run("app.main:app", host="0.0.0.0", port=8000, reload=True)
