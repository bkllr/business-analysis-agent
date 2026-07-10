"""
数据库初始化脚本 - 建表 + 填充完整测试数据

在 server/ 目录下执行：
    python seed.py

使用 SQLite 开发模式，无需安装 MySQL。
"""
import sys
import os
sys.path.insert(0, os.path.dirname(__file__))

from datetime import datetime, timedelta
import random
import re

from sqlalchemy import create_engine, text
from sqlalchemy.orm import sessionmaker

# 加载配置
from app.config import get_settings
settings = get_settings()


def ensure_database_exists():
    """MySQL: 如果数据库不存在则自动创建"""
    url = settings.database_url
    if url.startswith("mysql"):
        # 从 URL 提取库名，连接时不带库名
        m = re.match(r"(.*?)/([^/?]+)(\?.*)?$", url)
        if m:
            base_url = m.group(1)
            db_name = m.group(2)
            tmp_engine = create_engine(base_url)
            with tmp_engine.connect() as conn:
                conn.execute(text(f"CREATE DATABASE IF NOT EXISTS `{db_name}` DEFAULT CHARACTER SET utf8mb4"))
                conn.commit()
            tmp_engine.dispose()
            print(f"  确保 MySQL 数据库 `{db_name}` 存在")


ensure_database_exists()

from app.database import Base, engine
from app.models.orm_models import (
    User, UserRole, IndicatorCategory, IndicatorDef,
    IndicatorWideTable, IngestionSource, IngestionTaskLog,
    ReportTask, AuditLog, DBType, SourceStatus, TaskStatus, ReportType,
    AnalysisTopic, ReportTemplate, IndicatorLineage, IndicatorVersion,
)
from app.auth.jwt_utils import get_password_hash


Session = sessionmaker(bind=engine)


# ============================================================
# 省份数据（31个省级行政区）
# ============================================================
PROVINCES = [
    ("BJ", "北京"), ("TJ", "天津"), ("HE", "河北"), ("SX", "山西"),
    ("NM", "内蒙古"), ("LN", "辽宁"), ("JL", "吉林"), ("HL", "黑龙江"),
    ("SH", "上海"), ("JS", "江苏"), ("ZJ", "浙江"), ("AH", "安徽"),
    ("FJ", "福建"), ("JX", "江西"), ("SD", "山东"), ("HA", "河南"),
    ("HB", "湖北"), ("HN", "湖南"), ("GD", "广东"), ("GX", "广西"),
    ("HI", "海南"), ("CQ", "重庆"), ("SC", "四川"), ("GZ", "贵州"),
    ("YN", "云南"), ("XZ", "西藏"), ("SN", "陕西"), ("GS", "甘肃"),
    ("QH", "青海"), ("NX", "宁夏"), ("XJ", "新疆"),
]

# ============================================================
# 指标分类（6大主题）
# ============================================================
CATEGORIES = [
    # (code, name, parent_code, level, sort_order)
    ("FIN",  "财务类",     None,    1, 1),
    ("USR",  "用户类",     None,    1, 2),
    ("NET",  "网络类",     None,    1, 3),
    ("MKT",  "市场类",     None,    1, 4),
    ("SVC",  "服务类",     None,    1, 5),
    ("OPS",  "运营类",     None,    1, 6),
    # 二级分类
    ("FIN_REV", "收入",   "FIN", 2, 1),
    ("FIN_CST", "成本",   "FIN", 2, 2),
    ("USR_MOB", "移动用户", "USR", 2, 1),
    ("USR_BRD", "宽带用户", "USR", 2, 2),
    ("NET_4G",  "4G网络",  "NET", 2, 1),
    ("NET_5G",  "5G网络",  "NET", 2, 2),
    ("MKT_CHN", "渠道",   "MKT", 2, 1),
    ("SVC_CMP", "投诉",   "SVC", 2, 1),
    ("OPS_EFF", "效率",   "OPS", 2, 1),
]

# ============================================================
# 指标定义（约 25 个）
# ============================================================
INDICATORS = [
    # (code, name, unit, category_code, source_desc, calc_expression)
    ("revenue",           "营业收入",       "万元", "FIN_REV", "财务系统月度汇总", "SUM(收入科目)"),
    ("net_profit",        "净利润",         "万元", "FIN_REV", "财务系统月度汇总", "营业收入-营业成本-税金-费用"),
    ("ebitda",            "EBITDA",         "万元", "FIN_REV", "财务系统月度汇总", "净利润+折旧+摊销+利息+所得税"),
    ("arpu",              "ARPU值",         "元",   "FIN_REV", "收入/用户数",     "营业收入/移动用户数"),
    ("operating_cost",    "营业成本",       "万元", "FIN_CST", "财务系统月度汇总", "SUM(成本科目)"),
    ("capex",             "资本性支出",     "万元", "FIN_CST", "财务系统月度汇总", "SUM(资本支出)"),
    ("user_count",        "移动用户数",     "万户", "USR_MOB", "CRM系统月度统计",  "在网移动用户总数"),
    ("new_user_count",    "新增移动用户",   "万户", "USR_MOB", "CRM系统月度统计",  "当月新增激活用户"),
    ("churn_count",       "流失用户数",     "万户", "USR_MOB", "CRM系统月度统计",  "当月离网用户数"),
    ("5g_user_count",     "5G用户数",       "万户", "NET_5G",  "网管系统月度统计", "5G套餐在网用户"),
    ("5g_penetration",    "5G渗透率",       "%",    "NET_5G",  "计算指标",         "5G用户数/移动用户数*100"),
    ("broadband_user",    "宽带用户数",     "万户", "USR_BRD", "CRM系统月度统计",  "在网宽带用户总数"),
    ("broadband_revenue", "宽带业务收入",   "万元", "FIN_REV", "财务系统月度汇总", "宽带科目收入合计"),
    ("4g_base_station",   "4G基站数",       "个",   "NET_4G",  "网管系统",         "4G基站在线总数"),
    ("5g_base_station",   "5G基站数",       "个",   "NET_5G",  "网管系统",         "5G基站在线总数"),
    ("traffic_volume",    "手机流量",       "TB",   "NET_4G",  "网管系统月度统计", "全网手机流量合计"),
    ("channel_count",     "实体渠道数",     "个",   "MKT_CHN", "渠道管理系统",     "营业厅+社会渠道总数"),
    ("online_ratio",      "线上办理占比",   "%",    "MKT_CHN", "渠道管理系统",     "线上办理量/总办理量*100"),
    ("complaint_count",   "投诉工单数",     "件",   "SVC_CMP", "客服系统月度统计", "10086投诉工单总数"),
    ("nps_score",         "NPS满意度",      "分",   "SVC_CMP", "调研系统季度统计", "净推荐值评分"),
    ("network_avail",     "网络可用率",     "%",    "OPS_EFF", "网管系统",         "网络可用时长/总时长*100"),
    ("fault_mttr",        "故障平均修复时长","分钟", "OPS_EFF", "运维工单系统",     "SUM(修复时长)/故障次数"),
    ("customer_count",    "政企客户数",     "户",   "MKT_CHN", "CRM系统",          "政企在网客户数"),
    ("iptv_user",         "IPTV用户数",     "万户", "USR_BRD", "IPTV平台",         "在网IPTV用户"),
    ("iot_connection",    "物联网连接数",   "万个", "NET_5G",  "物联网平台",       "活跃物联网连接数"),
]

# ============================================================
# 宽表基础值（每个指标的省份基准值，用于生成6个月数据）
# ============================================================
BASE_VALUES = {
    "revenue":           (8000, 25000),
    "net_profit":        (800, 4000),
    "ebitda":            (2000, 7000),
    "arpu":              (35, 65),
    "operating_cost":    (5000, 18000),
    "capex":             (1000, 5000),
    "user_count":        (200, 3000),
    "new_user_count":    (5, 80),
    "churn_count":       (3, 50),
    "5g_user_count":     (50, 1200),
    "5g_penetration":    (20, 55),
    "broadband_user":    (100, 1500),
    "broadband_revenue": (500, 5000),
    "4g_base_station":   (5000, 40000),
    "5g_base_station":   (1000, 20000),
    "traffic_volume":    (10000, 80000),
    "channel_count":     (200, 3000),
    "online_ratio":      (40, 75),
    "complaint_count":   (100, 2000),
    "nps_score":         (30, 70),
    "network_avail":     (98.5, 99.9),
    "fault_mttr":        (30, 180),
    "customer_count":    (50, 800),
    "iptv_user":         (30, 600),
    "iot_connection":    (10, 500),
}


def generate_wide_table_data(session):
    """生成 2024-01 到 2024-06 共 6 个月，31 省份，全部指标的宽表数据"""
    random.seed(42)
    months = [f"2024-{m:02d}" for m in range(1, 7)]
    records = []

    for indicator_code, (lo, hi) in BASE_VALUES.items():
        # 每个省份有一个随机基准值
        province_bases = {
            code: random.uniform(lo, hi) for code, _ in PROVINCES
        }
        for month in months:
            month_idx = int(month[5:7])
            for prov_code, _ in PROVINCES:
                base = province_bases[prov_code]
                # 月度波动 ±5%，加季节性（Q1 偏低，Q2 偏高）
                seasonal = 1.0 + (month_idx - 3) * 0.01
                noise = random.uniform(-0.05, 0.05)
                value = round(base * seasonal * (1 + noise), 2)
                records.append(IndicatorWideTable(
                    indicator_code=indicator_code,
                    stat_period=month,
                    province_code=prov_code,
                    city_code="",
                    department_code="",
                    value=value,
                ))

    session.bulk_save_objects(records)
    session.commit()
    print(f"  宽表数据: {len(records)} 条 ({len(INDICATORS)} 指标 x {len(PROVINCES)} 省 x {len(months)} 月)")


def seed():
    """填充全部测试数据"""
    print("=" * 60)
    print("经营分析智能体 - 数据库初始化")
    print("=" * 60)

    # 建表
    print("\n[1/6] 创建数据库表...")
    Base.metadata.create_all(bind=engine)
    print("  完成")

    session = Session()
    try:
        # 清空旧数据（按依赖顺序）
        print("[2/6] 清空旧数据...")
        session.query(AuditLog).delete()
        session.query(IndicatorLineage).delete()
        session.query(IndicatorVersion).delete()
        session.query(ReportTemplate).delete()
        session.query(AnalysisTopic).delete()
        session.query(ReportTask).delete()
        session.query(IngestionTaskLog).delete()
        session.query(IngestionSource).delete()
        session.query(IndicatorWideTable).delete()
        session.query(IndicatorDef).delete()
        session.query(IndicatorCategory).delete()
        session.query(User).delete()
        session.commit()

        # 用户
        print("[3/6] 创建测试用户...")
        users = [
            User(username="admin", display_name="集团管理员张三",
                 hashed_password=get_password_hash("admin123"),
                 role=UserRole.group_admin,
                 province_codes=[], city_codes=[]),
            User(username="province_user", display_name="江苏省业务李四",
                 hashed_password=get_password_hash("123456"),
                 role=UserRole.province_biz,
                 province_codes=["JS"], city_codes=["NJ", "SZ", "WX"]),
            User(username="ops_user", display_name="运维管理员王五",
                 hashed_password=get_password_hash("123456"),
                 role=UserRole.ops_admin,
                 province_codes=[], city_codes=[]),
            User(username="indicator_admin", display_name="指标管理员赵六",
                 hashed_password=get_password_hash("123456"),
                 role=UserRole.indicator_admin,
                 province_codes=[], city_codes=[]),
            User(username="platform_admin", display_name="平台管理员钱七",
                 hashed_password=get_password_hash("123456"),
                 role=UserRole.platform_admin,
                 province_codes=[], city_codes=[]),
        ]
        session.add_all(users)
        session.commit()
        print(f"  创建了 {len(users)} 个用户")

        # 指标分类
        print("[4/6] 创建指标分类...")
        for code, name, parent, level, sort in CATEGORIES:
            session.add(IndicatorCategory(
                code=code, name=name, parent_code=parent,
                level=level, sort_order=sort,
            ))
        session.commit()
        print(f"  创建了 {len(CATEGORIES)} 个分类")

        # 指标定义
        print("[5/6] 创建指标定义...")
        for code, name, unit, cat, src, calc in INDICATORS:
            session.add(IndicatorDef(
                code=code, name=name, unit=unit,
                category_code=cat, source_desc=src,
                calc_expression=calc, is_active=True,
            ))
        session.commit()
        print(f"  创建了 {len(INDICATORS)} 个指标")

        # 宽表数据
        print("[6/6] 生成指标宽表数据（6个月 x 31省 x 25指标）...")
        generate_wide_table_data(session)

        # 数据接入源
        print("\n[附加] 创建数据接入源...")
        # 公共列映射（源表和目标表字段相同）
        std_mapping = {
            'indicator_code': 'indicator_code',
            'stat_period': 'stat_period',
            'province_code': 'province_code',
            'city_code': 'city_code',
            'value': 'value',
        }

        sources = [
            IngestionSource(
                name="经营指标数据源", db_type=DBType.mysql,
                host="localhost", port=3306,
                database_name="business_analysis", username="root", password="root",
                sync_config={
                    'source_table': 'indicator_wide_table',
                    'column_mapping': std_mapping,
                    'query_filter': (
                        "indicator_code LIKE 'reve%' OR indicator_code LIKE 'ebit%' "
                        "OR indicator_code LIKE 'arpu%' OR indicator_code LIKE 'cust%' "
                        "OR indicator_code LIKE 'chur%' OR indicator_code LIKE 'oper%' "
                        "OR indicator_code LIKE 'cape%'"
                    ),
                },
                status=SourceStatus.active,
                last_sync_time=datetime.now() - timedelta(hours=6),
            ),
            IngestionSource(
                name="财务分析数据源", db_type=DBType.mysql,
                host="localhost", port=3306,
                database_name="business_analysis", username="root", password="root",
                sync_config={
                    'source_table': 'indicator_wide_table',
                    'column_mapping': std_mapping,
                    'query_filter': (
                        "indicator_code LIKE 'comp%' OR indicator_code LIKE 'new\\_%' "
                        "OR indicator_code LIKE 'onli%' OR indicator_code LIKE 'nps\\_%' "
                        "OR indicator_code LIKE 'user%' OR indicator_code LIKE 'traf%'"
                    ),
                },
                status=SourceStatus.active,
                last_sync_time=datetime.now() - timedelta(hours=6),
            ),
            IngestionSource(
                name="网络质量数据源", db_type=DBType.mysql,
                host="localhost", port=3306,
                database_name="business_analysis", username="root", password="root",
                sync_config={
                    'source_table': 'indicator_wide_table',
                    'column_mapping': std_mapping,
                    'query_filter': (
                        "indicator_code LIKE '4g\\_%' OR indicator_code LIKE '5g\\_%' "
                        "OR indicator_code LIKE 'broa%' OR indicator_code LIKE 'faul%' "
                        "OR indicator_code LIKE 'iot\\_%' OR indicator_code LIKE 'iptv%' "
                        "OR indicator_code LIKE 'net\\_%' OR indicator_code LIKE 'netw%'"
                    ),
                },
                status=SourceStatus.active,
                last_sync_time=datetime.now() - timedelta(hours=3),
            ),
            IngestionSource(
                name="外部REST接口", db_type=DBType.rest,
                rest_url="https://api.example.com/v1/data",
                rest_headers={"Authorization": "Bearer xxx"},
                status=SourceStatus.inactive,
            ),
        ]
        session.add_all(sources)
        session.commit()

        # 接入任务日志
        for src in sources[:3]:
            for i in range(5):
                log_time = datetime.now() - timedelta(days=i, hours=6)
                session.add(IngestionTaskLog(
                    source_id=src.id,
                    start_time=log_time,
                    end_time=log_time + timedelta(minutes=random.randint(5, 30)),
                    status=TaskStatus.success if random.random() > 0.1 else TaskStatus.failed,
                    record_count=random.randint(10000, 500000),
                    error_msg="" if random.random() > 0.1 else "连接超时",
                ))
        session.commit()
        print(f"  创建了 {len(sources)} 个数据源 + 接入日志")

        # 报告任务
        print("[附加] 创建报告任务...")
        report_months = ["2024-03", "2024-04", "2024-05"]
        for i, month in enumerate(report_months):
            session.add(ReportTask(
                month=month,
                report_type=ReportType.word if i % 2 == 0 else ReportType.pdf,
                status=TaskStatus.success if i < 2 else TaskStatus.running,
                file_path=f"./storage/reports/report_{i+1}.docx" if i < 2 else "",
                created_by=1,
                create_time=datetime.now() - timedelta(days=(2-i)*7),
                finish_time=datetime.now() - timedelta(days=(2-i)*7, hours=-1) if i < 2 else None,
            ))
        session.commit()
        print(f"  创建了 {len(report_months)} 个报告任务")

        # 审计日志
        print("[附加] 创建审计日志...")
        actions = [
            ("admin", "POST /api/auth/login", "/api/auth/login", "登录成功"),
            ("province_user", "POST /api/query/natural", "/api/query/natural", "查询：江苏省5月营收"),
            ("admin", "PUT /api/indicators/revenue", "/api/indicators/revenue", "更新指标：营业收入"),
            ("ops_user", "POST /api/ingestion/sources/1/sync", "/api/ingestion/sources/1/sync", "手动同步数据源"),
            ("admin", "POST /api/report/generate", "/api/report/generate", "生成5月报告"),
        ]
        for i, (uname, action, target, detail) in enumerate(actions):
            session.add(AuditLog(
                user_id=i % 5 + 1,
                username=uname,
                action=action,
                target=target,
                detail=detail,
                ip_addr="192.168.1.100",
                timestamp=datetime.now() - timedelta(hours=i*2),
            ))
        session.commit()
        print(f"  创建了 {len(actions)} 条审计日志")

        # P1-2: 专题分析主题
        print("[附加] 创建专题分析主题...")
        topics = [
            AnalysisTopic(code="revenue_anomaly", name="营收异常分析",
                          description="检测各省市营收同比/环比异常波动，定位异常根因",
                          sections=[
                              {"type":"yoy","title":"营业收入同比分析","indicator_code":"revenue"},
                              {"type":"ranking","title":"营收异常省份排名","indicator_code":"revenue"},
                          ], is_active=True),
            AnalysisTopic(code="user_churn", name="用户流失专题",
                          description="分析移动用户与宽带用户流失趋势及地域分布",
                          sections=[
                              {"type":"trend","title":"流失用户数近6月趋势","indicator_code":"churn_count"},
                              {"type":"ranking","title":"流失率省份排名","indicator_code":"churn_count"},
                          ], is_active=True),
            AnalysisTopic(code="5g_penetration", name="5G渗透专题",
                          description="5G用户发展、渗透率与基站覆盖综合分析",
                          sections=[
                              {"type":"trend","title":"5G用户发展趋势","indicator_code":"5g_user_count"},
                              {"type":"ranking","title":"5G渗透率省份排名","indicator_code":"5g_penetration"},
                              {"type":"ranking","title":"5G基站数省份排名","indicator_code":"5g_base_station"},
                          ], is_active=True),
        ]
        session.add_all(topics)
        session.commit()
        print(f"  创建了 {len(topics)} 个专题")

        # P1-3: 报告模板
        print("[附加] 创建报告模板...")
        templates = [
            ReportTemplate(name="月度经营分析报告", report_type=ReportType.word,
                           description="包含营收、用户、网络质量月度分析及图表",
                           config={"sections":["revenue","user","network"],"include_charts":True},
                           schedule_enabled=True, schedule_cron="0 0 5 * *",
                           created_by=1),
            ReportTemplate(name="季度营收简报", report_type=ReportType.pdf,
                           description="季度营收概要及同比/环比汇总",
                           config={"sections":["revenue","cost"],"include_charts":False},
                           schedule_enabled=False, schedule_cron="",
                           created_by=1),
        ]
        session.add_all(templates)
        session.commit()
        print(f"  创建了 {len(templates)} 个报告模板")

        # P1-4: 指标血缘
        print("[附加] 创建指标血缘...")
        lineages = [
            IndicatorLineage(upstream_code="cloud_revenue", downstream_code="revenue",
                             relation_type="derived", description="云业务收入汇入营业收入"),
            IndicatorLineage(upstream_code="broadband_revenue", downstream_code="revenue",
                             relation_type="derived", description="宽带收入汇入营业收入"),
            IndicatorLineage(upstream_code="5g_user_count", downstream_code="5g_penetration",
                             relation_type="input", description="5G用户数是渗透率计算基础"),
        ]
        session.add_all(lineages)
        session.commit()
        print(f"  创建了 {len(lineages)} 条血缘关系")

        # P1-4: 指标版本
        print("[附加] 创建指标版本...")
        versions = [
            IndicatorVersion(indicator_code="revenue", version=1, name="营业收入", unit="万元",
                             formula="SUM(收入科目)", changed_by=1,
                             change_reason="初始版本",
                             snapshot={"code":"revenue","name":"营业收入","unit":"万元"}),
            IndicatorVersion(indicator_code="revenue", version=2, name="营业收入", unit="万元",
                             formula="SUM(收入科目)+SUM(政企收入)", changed_by=1,
                             change_reason="更新计算口径：计入政企业务收入",
                             snapshot={"code":"revenue","name":"营业收入","unit":"万元"}),
            IndicatorVersion(indicator_code="5g_user_count", version=1, name="5G用户数", unit="万户",
                             formula="COUNT(DISTINCT user_id) WHERE network='5G'", changed_by=4,
                             change_reason="初始版本",
                             snapshot={"code":"5g_user_count","name":"5G用户数","unit":"万户"}),
        ]
        session.add_all(versions)
        session.commit()
        print(f"  创建了 {len(versions)} 条版本记录")

    finally:
        session.close()

    print("\n" + "=" * 60)
    print("数据初始化完成！")
    print(f"数据库: {settings.database_url}")
    print(f"\n测试账号:")
    print(f"  admin           / admin123   (集团管理员)")
    print(f"  province_user   / 123456     (江苏省业务)")
    print(f"  ops_user        / 123456     (运维管理员)")
    print(f"  indicator_admin / 123456     (指标管理员)")
    print(f"  platform_admin  / 123456     (平台管理员)")
    print("=" * 60)


if __name__ == "__main__":
    seed()
