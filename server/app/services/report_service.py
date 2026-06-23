"""
报告生成服务 - Word / PDF 报告生成
"""
import os
import logging
from datetime import datetime
from pathlib import Path
from typing import List, Optional

from sqlalchemy.orm import Session

from ..models.orm_models import (
    ReportTask, IndicatorWideTable, IndicatorDef, User,
    TaskStatus, UserRole
)
from ..config import get_settings

logger = logging.getLogger(__name__)
settings = get_settings()


# ============================================================
# 内部工具函数
# ============================================================

def _resolve_output_path(report_task: ReportTask) -> Path:
    """根据任务信息生成报告文件存储路径，并确保目录存在"""
    year, month_num = report_task.month.split("-")
    ext = "docx" if report_task.report_type.value == "word" else "pdf"
    base_dir = Path(settings.report_storage_path) / year / month_num
    base_dir.mkdir(parents=True, exist_ok=True)
    return base_dir / f"report_{report_task.id}.{ext}"


def _query_indicator_data(db: Session, month: str, user: User) -> List[dict]:
    """
    从宽表查询指定月份的指标数据，并按用户的地理权限过滤。
    返回 list[dict]，每条含：indicator_code, indicator_name, unit,
                              province_code, value, yoy, mom
    """
    # 计算同比/环比月份
    year_int, month_int = int(month[:4]), int(month[5:7])
    yoy_year = year_int - 1
    yoy_month = f"{yoy_year}-{month_int:02d}"
    prev_month_int = month_int - 1
    prev_year_int = year_int
    if prev_month_int == 0:
        prev_month_int = 12
        prev_year_int -= 1
    mom_month = f"{prev_year_int}-{prev_month_int:02d}"

    # 查询当月数据
    query = db.query(
        IndicatorWideTable,
        IndicatorDef.name.label("indicator_name"),
        IndicatorDef.unit.label("unit"),
    ).join(
        IndicatorDef,
        IndicatorWideTable.indicator_code == IndicatorDef.code,
        isouter=True
    ).filter(
        IndicatorWideTable.stat_period == month,
        IndicatorDef.is_active == True,
    )

    # 按地理权限过滤
    if user.role not in (UserRole.group_admin, UserRole.platform_admin):
        province_codes = user.province_codes or []
        if province_codes:
            query = query.filter(
                IndicatorWideTable.province_code.in_(province_codes)
            )

    rows = query.all()

    # 构建映射以便查同比/环比
    def build_value_map(period: str) -> dict:
        sub = db.query(
            IndicatorWideTable.indicator_code,
            IndicatorWideTable.province_code,
            IndicatorWideTable.value
        ).filter(IndicatorWideTable.stat_period == period).all()
        return {(r.indicator_code, r.province_code): r.value for r in sub}

    yoy_map = build_value_map(yoy_month)
    mom_map = build_value_map(mom_month)

    result = []
    for wide, ind_name, unit in rows:
        key = (wide.indicator_code, wide.province_code)
        yoy_val = yoy_map.get(key)
        mom_val = mom_map.get(key)
        yoy_rate = round((wide.value - yoy_val) / yoy_val * 100, 2) if yoy_val else None
        mom_rate = round((wide.value - mom_val) / mom_val * 100, 2) if mom_val else None
        result.append({
            "indicator_code": wide.indicator_code,
            "indicator_name": ind_name or wide.indicator_code,
            "unit": unit or "",
            "province_code": wide.province_code,
            "value": wide.value,
            "yoy": yoy_rate,
            "mom": mom_rate,
        })
    return result


def _format_rate(rate: Optional[float]) -> str:
    if rate is None:
        return "N/A"
    sign = "+" if rate >= 0 else ""
    return f"{sign}{rate}%"


# ============================================================
# Word 报告生成
# ============================================================

def generate_word_report(db: Session, report_task: ReportTask, user: User) -> Path:
    """
    使用 python-docx 生成 Word 月报。
    返回生成文件的 Path。
    """
    from docx import Document
    from docx.shared import Pt, RGBColor
    from docx.enum.text import WD_ALIGN_PARAGRAPH

    month = report_task.month
    indicator_data = _query_indicator_data(db, month, user)

    doc = Document()

    # ---- 标题 ----
    title = doc.add_heading(f"经营分析月报 - {month}", level=0)
    title.alignment = WD_ALIGN_PARAGRAPH.CENTER

    doc.add_paragraph(
        f"生成时间：{datetime.now().strftime('%Y-%m-%d %H:%M:%S')}  |  "
        f"生成人：{user.display_name or user.username}"
    )
    doc.add_paragraph("")

    # ---- 第一节：核心指标概览 ----
    doc.add_heading("第一节  核心指标概览", level=1)

    if indicator_data:
        # 按指标分组汇总
        from collections import defaultdict
        grouped = defaultdict(lambda: {"total": 0, "count": 0, "unit": "", "name": "",
                                        "yoy_vals": [], "mom_vals": []})
        for item in indicator_data:
            key = item["indicator_code"]
            grouped[key]["total"] += item["value"]
            grouped[key]["count"] += 1
            grouped[key]["unit"] = item["unit"]
            grouped[key]["name"] = item["indicator_name"]
            if item["yoy"] is not None:
                grouped[key]["yoy_vals"].append(item["yoy"])
            if item["mom"] is not None:
                grouped[key]["mom_vals"].append(item["mom"])

        table = doc.add_table(rows=1, cols=5)
        table.style = "Light Grid Accent 1"
        hdr = table.rows[0].cells
        hdr[0].text = "指标名称"
        hdr[1].text = "全国合计"
        hdr[2].text = "单位"
        hdr[3].text = "同比(平均)"
        hdr[4].text = "环比(平均)"

        for code, info in sorted(grouped.items(), key=lambda x: x[1]["name"]):
            avg_yoy = round(sum(info["yoy_vals"]) / len(info["yoy_vals"]), 2) if info["yoy_vals"] else None
            avg_mom = round(sum(info["mom_vals"]) / len(info["mom_vals"]), 2) if info["mom_vals"] else None
            row = table.add_row().cells
            row[0].text = info["name"]
            row[1].text = str(round(info["total"], 2))
            row[2].text = info["unit"]
            row[3].text = _format_rate(avg_yoy)
            row[4].text = _format_rate(avg_mom)
    else:
        doc.add_paragraph(f"当月（{month}）暂无可展示的指标数据。")

    doc.add_paragraph("")

    # ---- 第二节：指标分析小结 ----
    doc.add_heading("第二节  指标分析小结", level=1)

    if indicator_data:
        # 按指标分组汇总，每个指标取全国总值
        from collections import defaultdict
        grouped = defaultdict(lambda: {"total": 0, "count": 0, "unit": "", "name": ""})
        for item in indicator_data:
            key = item["indicator_code"]
            grouped[key]["total"] += item["value"]
            grouped[key]["count"] += 1
            grouped[key]["unit"] = item["unit"]
            grouped[key]["name"] = item["indicator_name"]

        # 按总值降序排列，取前 15 个指标
        sorted_indicators = sorted(grouped.items(), key=lambda x: x[1]["total"], reverse=True)
        for code, info in sorted_indicators[:15]:
            avg_val = round(info["total"] / info["count"], 2) if info["count"] else 0
            summary = (
                f"{info['name']}：全国合计 {round(info['total'], 2)} {info['unit']}，"
                f"省均 {avg_val} {info['unit']}（{info['count']}省）"
            )
            doc.add_paragraph(summary, style="List Bullet")
    else:
        doc.add_paragraph("无数据，无法生成分析小结。")

    out_path = _resolve_output_path(report_task)
    doc.save(str(out_path))
    logger.info(f"[ReportService] Word 报告已生成：{out_path}")
    return out_path


# ============================================================
# PDF 报告生成
# ============================================================

def generate_pdf_report(db: Session, report_task: ReportTask, user: User) -> Path:
    """
    使用 reportlab 生成 PDF 月报。
    返回生成文件的 Path。
    """
    from reportlab.lib.pagesizes import A4
    from reportlab.lib import colors
    from reportlab.platypus import (
        SimpleDocTemplate, Paragraph, Spacer, Table, TableStyle
    )
    from reportlab.lib.styles import getSampleStyleSheet, ParagraphStyle
    from reportlab.pdfbase import pdfmetrics
    from reportlab.pdfbase.ttfonts import TTFont
    from reportlab.lib.units import cm

    # 尝试注册中文字体（如系统内有 SimSun/微软雅黑，优先使用）
    FONT_NAME = "Helvetica"
    for font_path, font_name in [
        ("C:/Windows/Fonts/simsun.ttc", "SimSun"),
        ("C:/Windows/Fonts/msyh.ttc", "MicrosoftYaHei"),
        ("/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc", "WQYZenHei"),
    ]:
        if os.path.exists(font_path):
            try:
                pdfmetrics.registerFont(TTFont(font_name, font_path))
                FONT_NAME = font_name
                break
            except Exception:
                pass

    month = report_task.month
    indicator_data = _query_indicator_data(db, month, user)

    out_path = _resolve_output_path(report_task)
    doc = SimpleDocTemplate(str(out_path), pagesize=A4)

    styles = getSampleStyleSheet()
    normal_style = ParagraphStyle(
        "normal_cn", parent=styles["Normal"], fontName=FONT_NAME, fontSize=10
    )
    title_style = ParagraphStyle(
        "title_cn", parent=styles["Title"], fontName=FONT_NAME, fontSize=16
    )
    h1_style = ParagraphStyle(
        "h1_cn", parent=styles["Heading1"], fontName=FONT_NAME, fontSize=13
    )

    story = []

    # 标题
    story.append(Paragraph(f"经营分析月报 - {month}", title_style))
    story.append(Spacer(1, 0.5 * cm))
    story.append(Paragraph(
        f"生成时间：{datetime.now().strftime('%Y-%m-%d %H:%M:%S')}  "
        f"生成人：{user.display_name or user.username}",
        normal_style
    ))
    story.append(Spacer(1, 0.8 * cm))

    # 第一节
    story.append(Paragraph("第一节  核心指标概览", h1_style))
    story.append(Spacer(1, 0.3 * cm))

    if indicator_data:
        # 按指标分组汇总
        from collections import defaultdict
        grouped_pdf = defaultdict(lambda: {"total": 0, "count": 0, "unit": "", "name": "",
                                            "yoy_vals": [], "mom_vals": []})
        for item in indicator_data:
            key = item["indicator_code"]
            grouped_pdf[key]["total"] += item["value"]
            grouped_pdf[key]["count"] += 1
            grouped_pdf[key]["unit"] = item["unit"]
            grouped_pdf[key]["name"] = item["indicator_name"]
            if item["yoy"] is not None:
                grouped_pdf[key]["yoy_vals"].append(item["yoy"])
            if item["mom"] is not None:
                grouped_pdf[key]["mom_vals"].append(item["mom"])

        table_data = [["指标名称", "全国合计", "单位", "同比(平均)", "环比(平均)"]]
        for code, info in sorted(grouped_pdf.items(), key=lambda x: x[1]["name"]):
            avg_yoy = round(sum(info["yoy_vals"]) / len(info["yoy_vals"]), 2) if info["yoy_vals"] else None
            avg_mom = round(sum(info["mom_vals"]) / len(info["mom_vals"]), 2) if info["mom_vals"] else None
            table_data.append([
                info["name"],
                str(round(info["total"], 2)),
                info["unit"],
                _format_rate(avg_yoy),
                _format_rate(avg_mom),
            ])
        tbl = Table(table_data, repeatRows=1)
        tbl.setStyle(TableStyle([
            ("BACKGROUND", (0, 0), (-1, 0), colors.HexColor("#2563EB")),
            ("TEXTCOLOR",  (0, 0), (-1, 0), colors.white),
            ("FONTNAME",   (0, 0), (-1, -1), FONT_NAME),
            ("FONTSIZE",   (0, 0), (-1, -1), 9),
            ("ROWBACKGROUNDS", (0, 1), (-1, -1), [colors.white, colors.HexColor("#F1F5F9")]),
            ("GRID",       (0, 0), (-1, -1), 0.5, colors.HexColor("#CBD5E1")),
            ("ALIGN",      (2, 1), (-1, -1), "CENTER"),
        ]))
        story.append(tbl)
    else:
        story.append(Paragraph(f"当月（{month}）暂无可展示的指标数据。", normal_style))

    story.append(Spacer(1, 0.8 * cm))

    # 第二节
    story.append(Paragraph("第二节  指标分析小结", h1_style))
    story.append(Spacer(1, 0.3 * cm))

    if indicator_data:
        # 按指标分组汇总
        from collections import defaultdict
        grouped = defaultdict(lambda: {"total": 0, "count": 0, "unit": "", "name": ""})
        for item in indicator_data:
            key = item["indicator_code"]
            grouped[key]["total"] += item["value"]
            grouped[key]["count"] += 1
            grouped[key]["unit"] = item["unit"]
            grouped[key]["name"] = item["indicator_name"]

        sorted_indicators = sorted(grouped.items(), key=lambda x: x[1]["total"], reverse=True)
        for code, info in sorted_indicators[:15]:
            avg_val = round(info["total"] / info["count"], 2) if info["count"] else 0
            summary = (
                f"{info['name']}：全国合计 {round(info['total'], 2)} {info['unit']}，"
                f"省均 {avg_val} {info['unit']}（{info['count']}省）"
            )
            story.append(Paragraph(f"• {summary}", normal_style))
            story.append(Spacer(1, 0.2 * cm))
    else:
        story.append(Paragraph("无数据，无法生成分析小结。", normal_style))

    doc.build(story)
    logger.info(f"[ReportService] PDF 报告已生成：{out_path}")
    return out_path
