import mysql.connector

cnx = mysql.connector.connect(user='root', password='root', host='localhost', database='business_analysis')
cursor = cnx.cursor()

cursor.execute("SELECT province_code, city_code, stat_period, value FROM indicator_wide_table WHERE indicator_code = 'revenue' ORDER BY stat_period DESC LIMIT 20")
rows = cursor.fetchall()

print("province_code | city_code | stat_period | value")
print("-" * 50)
for r in rows:
    print(f"{r[0]:<14} | {r[1]:<10} | {r[2]:<12} | {r[3]}")

cursor.close()
cnx.close()
