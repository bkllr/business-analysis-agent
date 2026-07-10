"""
Chat history storage backed by JSONL plus Chroma vector search.

Each user's raw history is stored in server/chat_history/user_<id>.jsonl.
Chroma keeps the vector index in server/chat_history/chroma and is always
queried with a user_id metadata filter to prevent cross-user recall.
"""
from __future__ import annotations

import hashlib
import json
import math
import re
import uuid
from datetime import datetime
from pathlib import Path
from typing import Any, Dict, List


BASE_DIR = Path(__file__).resolve().parents[1]
HISTORY_DIR = BASE_DIR / "chat_history"
CHROMA_DIR = HISTORY_DIR / "chroma"
CHROMA_COLLECTION_NAME = "chat_history"
VECTOR_DIM = 128
MAX_HISTORY_ROWS = 1000
_TEXT2VEC_MODEL = None
_TEXT2VEC_AVAILABLE = True
_CHROMA_COLLECTION = None
_CHROMA_AVAILABLE = True


def _history_file(user_id: int) -> Path:
    safe_user_id = int(user_id)
    return HISTORY_DIR / f"user_{safe_user_id}.jsonl"


def _tokenize(text: str) -> List[str]:
    """Tokenize mixed Chinese/English text for a compact local embedding."""
    if not text:
        return []
    normalized = text.lower()
    latin_tokens = re.findall(r"[a-z0-9_]+", normalized)
    chinese_chars = re.findall(r"[\u4e00-\u9fff]", normalized)
    return latin_tokens + chinese_chars


def _build_hash_embedding(text: str) -> List[float]:
    """Build a deterministic hashed vector and L2-normalize it."""
    vector = [0.0] * VECTOR_DIM
    for token in _tokenize(text):
        digest = hashlib.md5(token.encode("utf-8")).digest()
        idx = int.from_bytes(digest[:4], "big") % VECTOR_DIM
        sign = 1.0 if digest[4] % 2 == 0 else -1.0
        vector[idx] += sign

    norm = math.sqrt(sum(v * v for v in vector))
    if norm == 0:
        return vector
    return [round(v / norm, 6) for v in vector]


def _get_text2vec_model():
    global _TEXT2VEC_AVAILABLE, _TEXT2VEC_MODEL
    if not _TEXT2VEC_AVAILABLE:
        return None
    if _TEXT2VEC_MODEL is not None:
        return _TEXT2VEC_MODEL
    try:
        from text2vec import SentenceModel

        _TEXT2VEC_MODEL = SentenceModel()
        return _TEXT2VEC_MODEL
    except Exception:
        _TEXT2VEC_AVAILABLE = False
        return None


def build_embedding(text: str) -> List[float]:
    """Build an embedding with text2vec, falling back to local hashing."""
    model = _get_text2vec_model()
    if model is not None:
        try:
            embedding = model.encode(text or "")
            if hasattr(embedding, "tolist"):
                embedding = embedding.tolist()
            return [float(value) for value in embedding]
        except Exception:
            pass
    return _build_hash_embedding(text)


def _cosine_similarity(left: List[float], right: List[float]) -> float:
    if not left or not right or len(left) != len(right):
        return 0.0
    size = min(len(left), len(right))
    return sum(left[i] * right[i] for i in range(size))


def _embedding_text(
    query_text: str,
    parsed: Dict[str, Any] | None = None,
    result_summary: str = "",
) -> str:
    parsed = parsed or {}
    parts = [
        query_text or "",
        str(parsed.get("indicator_code") or ""),
        str(parsed.get("indicator_keyword") or ""),
        str(parsed.get("time_period") or ""),
        str(parsed.get("province_code") or ""),
        str(parsed.get("city_code") or ""),
        str(parsed.get("action") or ""),
        result_summary or "",
    ]
    return " ".join(part for part in parts if part)


def _get_chroma_collection():
    global _CHROMA_AVAILABLE, _CHROMA_COLLECTION
    if not _CHROMA_AVAILABLE:
        return None
    if _CHROMA_COLLECTION is not None:
        return _CHROMA_COLLECTION
    try:
        import chromadb

        CHROMA_DIR.mkdir(parents=True, exist_ok=True)
        client = chromadb.PersistentClient(path=str(CHROMA_DIR))
        _CHROMA_COLLECTION = client.get_or_create_collection(
            name=CHROMA_COLLECTION_NAME
        )
        return _CHROMA_COLLECTION
    except Exception:
        _CHROMA_AVAILABLE = False
        return None


def load_user_history(user_id: int, limit: int = MAX_HISTORY_ROWS) -> List[Dict[str, Any]]:
    path = _history_file(user_id)
    if not path.exists():
        return []

    records: List[Dict[str, Any]] = []
    try:
        with path.open("r", encoding="utf-8") as fp:
            for line in fp:
                line = line.strip()
                if not line:
                    continue
                try:
                    records.append(json.loads(line))
                except json.JSONDecodeError:
                    continue
    except OSError:
        return []

    return records[-limit:]


def _search_user_history_jsonl(
    user_id: int,
    query_embedding: List[float],
    limit: int,
) -> List[Dict[str, Any]]:
    scored = []
    for record in load_user_history(user_id):
        score = _cosine_similarity(query_embedding, record.get("embedding") or [])
        if score > 0:
            item = dict(record)
            item["_score"] = round(score, 4)
            scored.append(item)

    scored.sort(key=lambda item: item["_score"], reverse=True)
    return scored[:limit]


def search_user_history(user_id: int, query_text: str, limit: int = 3) -> List[Dict[str, Any]]:
    query_embedding = build_embedding(query_text)
    collection = _get_chroma_collection()
    if collection is not None:
        try:
            result = collection.query(
                query_embeddings=[query_embedding],
                n_results=limit,
                where={"user_id": int(user_id)},
            )
            ids = result.get("ids", [[]])[0]
            distances = result.get("distances", [[]])[0]
            records_by_id = {
                item.get("id"): item
                for item in load_user_history(user_id)
                if item.get("id")
            }
            matches = []
            for idx, record_id in enumerate(ids):
                record = records_by_id.get(record_id)
                if not record:
                    continue
                item = dict(record)
                distance = distances[idx] if idx < len(distances) else 0.0
                item["_score"] = round(1.0 / (1.0 + float(distance)), 4)
                item["_vector_store"] = "chroma"
                matches.append(item)
            if matches:
                return matches
        except Exception:
            pass

    return _search_user_history_jsonl(user_id, query_embedding, limit)


def _append_chroma_record(record: Dict[str, Any], document: str):
    collection = _get_chroma_collection()
    if collection is None:
        return
    try:
        parsed = record.get("parsed") or {}
        collection.add(
            ids=[record["id"]],
            documents=[document],
            embeddings=[record["embedding"]],
            metadatas=[{
                "user_id": int(record["user_id"]),
                "session_id": record.get("session_id") or "",
                "indicator_code": parsed.get("indicator_code") or "",
                "time_period": parsed.get("time_period") or "",
                "province_code": parsed.get("province_code") or "",
                "action": parsed.get("action") or "",
                "created_at": record.get("created_at") or "",
            }],
        )
    except Exception:
        pass


def append_user_history(
    user_id: int,
    session_id: str,
    query_text: str,
    assistant_text: str,
    parsed: Dict[str, Any],
    result_summary: str,
) -> Dict[str, Any]:
    HISTORY_DIR.mkdir(parents=True, exist_ok=True)
    document = _embedding_text(query_text, parsed, result_summary)
    record = {
        "id": str(uuid.uuid4()),
        "user_id": int(user_id),
        "session_id": session_id,
        "query_text": query_text,
        "assistant_text": assistant_text,
        "parsed": {
            "indicator_code": parsed.get("indicator_code") or "",
            "indicator_keyword": parsed.get("indicator_keyword") or "",
            "time_period": parsed.get("time_period") or "",
            "province_code": parsed.get("province_code") or "",
            "city_code": parsed.get("city_code") or "",
            "action": parsed.get("action") or "",
            "limit": parsed.get("limit"),
            "source": parsed.get("_source") or "",
            "confidence": parsed.get("_confidence", 0.0),
        },
        "result_summary": result_summary,
        "embedding": build_embedding(document),
        "created_at": datetime.utcnow().isoformat(),
    }

    path = _history_file(user_id)
    with path.open("a", encoding="utf-8") as fp:
        fp.write(json.dumps(record, ensure_ascii=False) + "\n")
    _append_chroma_record(record, document)
    return record
