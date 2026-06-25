"""
数据质量校验服务

DI-03 核心实现：
- 空值率检查（必填字段）
- 重复记录检测（业务主键）
- 值域范围校验（合理数值区间）
- 期间格式校验（YYYY-MM）
- 校验结果汇总与通过判定
"""
from dataclasses import dataclass, field
from typing import List, Dict, Any, Optional
import re


# ============================================================
# 校验结果数据结构
# ============================================================
@dataclass
class QualityCheckResult:
    """单次质量校验的完整结果"""
    total_rows: int = 0
    valid_rows: int = 0
    null_count: int = 0
    null_rate: float = 0.0
    duplicate_count: int = 0
    range_invalid_count: int = 0
    period_invalid_count: int = 0
    passed: bool = True
    details: List[str] = field(default_factory=list)


# ============================================================
# 校验阈值常量
# ============================================================
NULL_RATE_THRESHOLD = 0.05       # 空值率超过 5% 判定不通过
PERIOD_PATTERN = re.compile(r"^\d{4}-(0[1-9]|1[0-2])$")


# ============================================================
# 单项校验函数
# ============================================================

def validate_null_rate(rows: List[Dict[str, Any]],
                       required_fields: List[str]) -> int:
    """
    检查必填字段的空值率。
    返回：存在空值的行数（每行只要有一个必填字段为空即计一次）
    """
    null_count = 0
    for row in rows:
        for field in required_fields:
            val = row.get(field)
            if val is None or (isinstance(val, str) and val.strip() == ""):
                null_count += 1
                break   # 每行只计一次，避免重复计数
    return null_count


def validate_duplicates(rows: List[Dict[str, Any]],
                        key_fields: List[str]) -> int:
    """
    按业务主键检查重复记录。
    返回：重复记录数（第二次及以后出现的均计为重复）
    """
    seen = set()
    duplicate_count = 0
    for row in rows:
        key = tuple(str(row.get(f, "")).strip() for f in key_fields)
        if key in seen:
            duplicate_count += 1
        else:
            seen.add(key)
    return duplicate_count


def validate_value_range(rows: List[Dict[str, Any]],
                         field_name: str = "value",
                         min_val: Optional[float] = None,
                         max_val: Optional[float] = None) -> int:
    """
    检查数值字段是否在合理范围内。
    参数 min_val / max_val 为 None 表示该侧不检查。
    """
    invalid_count = 0
    for row in rows:
        val = row.get(field_name)
        if val is None:
            continue   # 空值由 validate_null_rate 单独处理
        try:
            num = float(val)
            if min_val is not None and num < min_val:
                invalid_count += 1
            elif max_val is not None and num > max_val:
                invalid_count += 1
        except (ValueError, TypeError):
            invalid_count += 1
    return invalid_count


def validate_period_format(rows: List[Dict[str, Any]],
                           field_name: str = "stat_period") -> int:
    """
    检查期间字段是否为合法 YYYY-MM 格式（如 2024-05）。
    """
    invalid_count = 0
    for row in rows:
        val = str(row.get(field_name, "")).strip()
        if not PERIOD_PATTERN.match(val):
            invalid_count += 1
    return invalid_count


# ============================================================
# 综合校验入口
# ============================================================

def run_quality_checks(rows: List[Dict[str, Any]]) -> QualityCheckResult:
    """
    对一批待入库数据执行完整的质量校验流程。

    校验项：
    1. 空值检查 → indicator_code / stat_period / province_code / value
    2. 重复检查 → (indicator_code, stat_period, province_code, city_code)
    3. 期间格式 → YYYY-MM
    4. 值域检查 → value >= 0（业务指标通常非负）

    返回：QualityCheckResult（含 pass/fail 判定和详细统计）
    """
    result = QualityCheckResult(total_rows=len(rows))

    if not rows:
        result.passed = False
        result.details.append("无数据行，跳过校验")
        return result

    # 1. 空值检查
    required_fields = ["indicator_code", "stat_period", "province_code", "value"]
    result.null_count = validate_null_rate(rows, required_fields)
    result.null_rate = result.null_count / len(rows) if rows else 0.0

    # 2. 重复检查
    key_fields = ["indicator_code", "stat_period", "province_code", "city_code"]
    result.duplicate_count = validate_duplicates(rows, key_fields)

    # 3. 期间格式校验
    result.period_invalid_count = validate_period_format(rows)

    # 4. 值域校验（业务指标默认非负）
    result.range_invalid_count = validate_value_range(rows, "value", min_val=0)

    # 5. 汇总判定
    total_invalid = (
        result.null_count
        + result.duplicate_count
        + result.period_invalid_count
        + result.range_invalid_count
    )
    result.valid_rows = len(rows) - total_invalid

    # 通过条件：空值率 < 阈值 且 至少有一条有效数据
    if result.null_rate >= NULL_RATE_THRESHOLD:
        result.passed = False
        result.details.append(
            f"空值率 {result.null_rate:.1%} 超过阈值 {NULL_RATE_THRESHOLD:.0%}"
        )
    if result.valid_rows <= 0:
        result.passed = False
        result.details.append("无有效数据行")

    if result.passed:
        result.details.append("数据质量校验通过")

    # 附加详细统计信息
    result.details.append(
        f"总行数: {len(rows)} | 有效: {result.valid_rows} | "
        f"空值行: {result.null_count} | 重复: {result.duplicate_count} | "
        f"期间异常: {result.period_invalid_count} | 值域异常: {result.range_invalid_count}"
    )

    return result
