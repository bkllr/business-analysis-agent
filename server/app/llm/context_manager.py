"""
多轮对话上下文管理 - Redis 存储 session_id → context 列表
"""
import json
from typing import List
from ..redis_client import get_redis

CONTEXT_TTL = 3600 * 2   # 2小时
MAX_ROUNDS = 3


def get_context(session_id: str) -> List[dict]:
    """从 Redis 获取会话历史"""
    try:
        r = get_redis()
        raw = r.get(f"chat_ctx:{session_id}")
        if raw:
            return json.loads(raw)
    except Exception:
        pass
    return []


def save_context(session_id: str, context: List[dict]):
    """保存/更新会话上下文（保留最近 MAX_ROUNDS 轮）"""
    try:
        r = get_redis()
        context = context[-MAX_ROUNDS:]
        r.setex(f"chat_ctx:{session_id}", CONTEXT_TTL, json.dumps(context))
    except Exception:
        pass


def append_round(session_id: str, query: str, result_summary: str):
    """追加一轮对话"""
    context = get_context(session_id)
    context.append({"query": query, "result_summary": result_summary})
    save_context(session_id, context)
