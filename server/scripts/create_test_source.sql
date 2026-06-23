-- ============================================================
-- 数据接入模块测试数据库
-- 用途：作为外部数据源，测试数据接入的连接、同步功能
-- ============================================================

CREATE DATABASE IF NOT EXISTS test_source_db
    DEFAULT CHARACTER SET utf8mb4
    DEFAULT COLLATE utf8mb4_unicode_ci;

USE test_source_db;

-- 1. 销售订单表
CREATE TABLE IF NOT EXISTS sales_orders (
    id INT AUTO_INCREMENT PRIMARY KEY,
    order_no VARCHAR(32) NOT NULL COMMENT '订单编号',
    customer_name VARCHAR(64) NOT NULL COMMENT '客户名称',
    product_name VARCHAR(128) NOT NULL COMMENT '产品名称',
    quantity INT NOT NULL COMMENT '数量',
    unit_price DECIMAL(10,2) NOT NULL COMMENT '单价',
    total_amount DECIMAL(12,2) NOT NULL COMMENT '总金额',
    order_date DATE NOT NULL COMMENT '订单日期',
    status VARCHAR(20) DEFAULT 'completed' COMMENT '状态',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_order_date (order_date),
    INDEX idx_customer (customer_name)
) ENGINE=InnoDB COMMENT='销售订单表';

-- 2. 库存表
CREATE TABLE IF NOT EXISTS inventory (
    id INT AUTO_INCREMENT PRIMARY KEY,
    product_code VARCHAR(32) NOT NULL COMMENT '产品编码',
    product_name VARCHAR(128) NOT NULL COMMENT '产品名称',
    category VARCHAR(64) COMMENT '类别',
    stock_qty INT NOT NULL DEFAULT 0 COMMENT '库存数量',
    warehouse VARCHAR(64) COMMENT '仓库',
    last_updated TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    UNIQUE KEY uk_product (product_code)
) ENGINE=InnoDB COMMENT='库存表';

-- 3. 员工表
CREATE TABLE IF NOT EXISTS employees (
    id INT AUTO_INCREMENT PRIMARY KEY,
    emp_no VARCHAR(16) NOT NULL COMMENT '工号',
    name VARCHAR(32) NOT NULL COMMENT '姓名',
    department VARCHAR(64) COMMENT '部门',
    position VARCHAR(64) COMMENT '职位',
    salary DECIMAL(10,2) COMMENT '月薪',
    hire_date DATE COMMENT '入职日期',
    UNIQUE KEY uk_emp_no (emp_no)
) ENGINE=InnoDB COMMENT='员工表';

-- ============================================================
-- 插入测试数据
-- ============================================================

-- 销售订单（20条）
INSERT INTO sales_orders (order_no, customer_name, product_name, quantity, unit_price, total_amount, order_date, status) VALUES
('SO2024001', '华为技术有限公司', '服务器A100', 5, 28000.00, 140000.00, '2024-01-15', 'completed'),
('SO2024002', '阿里巴巴集团', '交换机S200', 20, 3500.00, 70000.00, '2024-01-18', 'completed'),
('SO2024003', '腾讯科技有限公司', '存储阵列D500', 3, 85000.00, 255000.00, '2024-02-05', 'completed'),
('SO2024004', '字节跳动', '防火墙F300', 10, 12000.00, 120000.00, '2024-02-20', 'completed'),
('SO2024005', '京东集团', '服务器A100', 8, 28000.00, 224000.00, '2024-03-01', 'completed'),
('SO2024006', '美团科技', 'UPS电源U100', 15, 4500.00, 67500.00, '2024-03-10', 'completed'),
('SO2024007', '百度在线', '交换机S200', 30, 3500.00, 105000.00, '2024-03-22', 'completed'),
('SO2024008', '小米科技', '服务器A100', 12, 28000.00, 336000.00, '2024-04-05', 'completed'),
('SO2024009', '网易公司', '存储阵列D500', 2, 85000.00, 170000.00, '2024-04-18', 'completed'),
('SO2024010', '拼多多', '防火墙F300', 6, 12000.00, 72000.00, '2024-05-02', 'completed'),
('SO2024011', '华为技术有限公司', '存储阵列D500', 4, 85000.00, 340000.00, '2024-05-15', 'completed'),
('SO2024012', '阿里巴巴集团', '服务器A100', 10, 28000.00, 280000.00, '2024-05-28', 'completed'),
('SO2024013', '腾讯科技有限公司', 'UPS电源U100', 25, 4500.00, 112500.00, '2024-06-01', 'completed'),
('SO2024014', '字节跳动', '交换机S200', 15, 3500.00, 52500.00, '2024-06-10', 'completed'),
('SO2024015', '京东集团', '防火墙F300', 8, 12000.00, 96000.00, '2024-06-15', 'completed'),
('SO2024016', '中国移动', '服务器A100', 20, 26000.00, 520000.00, '2024-01-25', 'completed'),
('SO2024017', '中国电信', '交换机S200', 50, 3200.00, 160000.00, '2024-02-14', 'completed'),
('SO2024018', '中国银行', '存储阵列D500', 6, 82000.00, 492000.00, '2024-03-30', 'completed'),
('SO2024019', '工商银行', '防火墙F300', 12, 11500.00, 138000.00, '2024-04-22', 'completed'),
('SO2024020', '建设银行', 'UPS电源U100', 30, 4200.00, 126000.00, '2024-05-10', 'completed');

-- 库存（10条）
INSERT INTO inventory (product_code, product_name, category, stock_qty, warehouse) VALUES
('SVR-A100', '服务器A100', '计算设备', 45, '北京仓'),
('SVR-A200', '服务器A200', '计算设备', 30, '北京仓'),
('SW-S200',  '交换机S200',  '网络设备', 120, '上海仓'),
('SW-S300',  '交换机S300',  '网络设备', 80,  '上海仓'),
('STR-D500', '存储阵列D500', '存储设备', 18, '广州仓'),
('STR-D600', '存储阵列D600', '存储设备', 12, '广州仓'),
('FW-F300',  '防火墙F300',  '安全设备', 55, '北京仓'),
('FW-F400',  '防火墙F400',  '安全设备', 40, '深圳仓'),
('UPS-U100', 'UPS电源U100', '供电设备', 200, '上海仓'),
('UPS-U200', 'UPS电源U200', '供电设备', 150, '深圳仓');

-- 员工（8条）
INSERT INTO employees (emp_no, name, department, position, salary, hire_date) VALUES
('EMP001', '张三', '销售部', '销售经理', 18000.00, '2020-03-15'),
('EMP002', '李四', '销售部', '销售专员', 12000.00, '2021-06-01'),
('EMP003', '王五', '技术部', '技术总监', 25000.00, '2019-01-10'),
('EMP004', '赵六', '技术部', '开发工程师', 16000.00, '2022-03-20'),
('EMP005', '孙七', '财务部', '财务经理', 20000.00, '2020-08-05'),
('EMP006', '周八', '人事部', 'HR专员', 10000.00, '2023-01-15'),
('EMP007', '吴九', '运营部', '运营总监', 22000.00, '2019-05-20'),
('EMP008', '郑十', '运营部', '运营专员', 11000.00, '2023-07-01');
