"""
地理过滤中间件 - 服务端权限最后防线
根据 JWT 角色强制拼接 WHERE province_code IN (...)
集团级角色不拼接（可查全量数据）
"""
from typing import List, Optional
from ..models.orm_models import UserRole


# 集团级角色（无地理限制）
GROUP_LEVEL_ROLES = {UserRole.group_admin, UserRole.platform_admin}


def get_province_filter(role: str, province_codes: List[str]) -> Optional[List[str]]:
    """
    返回地理过滤的省份列表。
    - 集团/平台管理员：返回 None（不过滤）
    - 其他角色：返回 province_codes 列表（空则返回 ["__NONE__"] 表示无权限）
    """
    try:
        role_enum = UserRole(role)
    except ValueError:
        return ["__NONE__"]

    if role_enum in GROUP_LEVEL_ROLES:
        return None   # 无过滤

    if province_codes:
        return province_codes
    return ["__NONE__"]  # 没有任何地理权限


def apply_province_filter(query, model, role: str, province_codes: List[str]):
    """
    将地理过滤应用到 SQLAlchemy query。
    model 须有 province_code 字段。
    """
    filter_codes = get_province_filter(role, province_codes)
    if filter_codes is None:
        return query      # 集团级不过滤
    if "__NONE__" in filter_codes:
        return query.filter(False)  # 无权限，返回空结果
    return query.filter(model.province_code.in_(filter_codes))
