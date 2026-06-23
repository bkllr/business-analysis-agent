-- 将2024年数据复制到2023年（作为同比基准），并随机调整值以产生变化
-- 大多数省份2023年值低于2024年（正常增长），少数省份高于2024年（异常下降）

INSERT INTO business_analysis.indicator_wide_table
    (indicator_code, stat_period, province_code, city_code, department_code, value, created_at)
SELECT
    indicator_code,
    CONCAT('2023', SUBSTRING(stat_period, 5)) AS stat_period,
    province_code,
    city_code,
    department_code,
    CASE
        -- GD/GS/YN 同比下降超过20%（触发异常检测）
        WHEN province_code IN ('GD', 'GS', 'YN') THEN ROUND(value * 1.35, 2)
        -- XJ/NM 同比增长超过20%（触发异常检测）
        WHEN province_code IN ('XJ', 'NM') THEN ROUND(value * 0.72, 2)
        -- 其他省份正常增长（5~15%）
        ELSE ROUND(value * (0.88 + 0.07 * (ORD(province_code) % 3)), 2)
    END AS value,
    created_at
FROM business_analysis.indicator_wide_table
WHERE stat_period BETWEEN '2024-01' AND '2024-06';
