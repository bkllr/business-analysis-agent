import sys
sys.path.insert(0, 'server')

from app.routers.query import _build_chart

class MockRow:
    def __init__(self, province_code, city_code, value, stat_period):
        self.province_code = province_code
        self.city_code = city_code
        self.value = value
        self.stat_period = stat_period

rows = [
    MockRow("GD", "GZ", 100, "2024-05"),
    MockRow("GD", "SZ", 200, "2024-05"),
    MockRow("JS", "NJ", 150, "2024-05"),
    MockRow("JS", "SZ", 50, "2024-05"),
    MockRow("SH", "SH", 300, "2024-05"),
]

result = _build_chart(rows, "rank", "revenue")
print(f"Chart type: {result.type}")
print(f"Labels: {result.labels}")
print(f"Values: {result.series[0].data}")
