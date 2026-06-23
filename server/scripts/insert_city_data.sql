-- 为主要省份插入市级数据（将省级数据按城市拆分）
-- 江苏(JS): 南京NJ, 苏州SZ, 无锡WX, 常州CZ, 南通NT
-- 广东(GD): 广州GZ, 深圳SZ2, 东莞DG, 佛山FS, 珠海ZH
-- 浙江(ZJ): 杭州HZ, 宁波NB, 温州WZ, 嘉兴JX2, 绍兴SX2
-- 四川(SC): 成都CD, 绵阳MY, 德阳DY, 宜宾YB
-- 山东(SD): 济南JN, 青岛QD, 烟台YT, 潍坊WF

-- 定义城市权重（占省总值的比例）
-- JS: NJ=0.25, SZ=0.35, WX=0.18, CZ=0.12, NT=0.10
-- GD: GZ=0.30, SZ2=0.40, DG=0.12, FS=0.10, ZH=0.08
-- ZJ: HZ=0.35, NB=0.25, WZ=0.18, JX2=0.12, SX2=0.10
-- SC: CD=0.45, MY=0.20, DY=0.15, YB=0.20
-- SD: JN=0.30, QD=0.35, YT=0.20, WF=0.15

-- 江苏城市数据
INSERT INTO business_analysis.indicator_wide_table
    (indicator_code, stat_period, province_code, city_code, department_code, value, created_at)
SELECT t.indicator_code, t.stat_period, t.province_code, cities.city_code, t.department_code,
       ROUND(t.value * cities.weight, 2), NOW()
FROM business_analysis.indicator_wide_table t
CROSS JOIN (
    SELECT 'NJ' AS city_code, 0.25 AS weight UNION ALL
    SELECT 'SZ', 0.35 UNION ALL
    SELECT 'WX', 0.18 UNION ALL
    SELECT 'CZ', 0.12 UNION ALL
    SELECT 'NT', 0.10
) cities
WHERE t.province_code = 'JS' AND (t.city_code IS NULL OR t.city_code = '');

-- 广东城市数据
INSERT INTO business_analysis.indicator_wide_table
    (indicator_code, stat_period, province_code, city_code, department_code, value, created_at)
SELECT t.indicator_code, t.stat_period, t.province_code, cities.city_code, t.department_code,
       ROUND(t.value * cities.weight, 2), NOW()
FROM business_analysis.indicator_wide_table t
CROSS JOIN (
    SELECT 'GZ' AS city_code, 0.30 AS weight UNION ALL
    SELECT 'SZG', 0.40 UNION ALL
    SELECT 'DG', 0.12 UNION ALL
    SELECT 'FS', 0.10 UNION ALL
    SELECT 'ZH', 0.08
) cities
WHERE t.province_code = 'GD' AND (t.city_code IS NULL OR t.city_code = '');

-- 浙江城市数据
INSERT INTO business_analysis.indicator_wide_table
    (indicator_code, stat_period, province_code, city_code, department_code, value, created_at)
SELECT t.indicator_code, t.stat_period, t.province_code, cities.city_code, t.department_code,
       ROUND(t.value * cities.weight, 2), NOW()
FROM business_analysis.indicator_wide_table t
CROSS JOIN (
    SELECT 'HZ' AS city_code, 0.35 AS weight UNION ALL
    SELECT 'NB', 0.25 UNION ALL
    SELECT 'WZ', 0.18 UNION ALL
    SELECT 'JXZ', 0.12 UNION ALL
    SELECT 'SXZ', 0.10
) cities
WHERE t.province_code = 'ZJ' AND (t.city_code IS NULL OR t.city_code = '');

-- 四川城市数据
INSERT INTO business_analysis.indicator_wide_table
    (indicator_code, stat_period, province_code, city_code, department_code, value, created_at)
SELECT t.indicator_code, t.stat_period, t.province_code, cities.city_code, t.department_code,
       ROUND(t.value * cities.weight, 2), NOW()
FROM business_analysis.indicator_wide_table t
CROSS JOIN (
    SELECT 'CD' AS city_code, 0.45 AS weight UNION ALL
    SELECT 'MY', 0.20 UNION ALL
    SELECT 'DY', 0.15 UNION ALL
    SELECT 'YB', 0.20
) cities
WHERE t.province_code = 'SC' AND (t.city_code IS NULL OR t.city_code = '');

-- 山东城市数据
INSERT INTO business_analysis.indicator_wide_table
    (indicator_code, stat_period, province_code, city_code, department_code, value, created_at)
SELECT t.indicator_code, t.stat_period, t.province_code, cities.city_code, t.department_code,
       ROUND(t.value * cities.weight, 2), NOW()
FROM business_analysis.indicator_wide_table t
CROSS JOIN (
    SELECT 'JNS' AS city_code, 0.30 AS weight UNION ALL
    SELECT 'QD', 0.35 UNION ALL
    SELECT 'YTS', 0.20 UNION ALL
    SELECT 'WFS', 0.15
) cities
WHERE t.province_code = 'SD' AND (t.city_code IS NULL OR t.city_code = '');
