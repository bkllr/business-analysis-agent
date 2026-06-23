import requests

users = [
    ("admin", "admin123"),
    ("province_user", "123456"),
    ("ops_user", "123456"),
    ("indicator_admin", "123456"),
    ("platform_admin", "123456"),
    ("group_admin", "123456"),
    ("city_user", "123456"),
]

for username, password in users:
    r = requests.post("http://localhost:8000/api/auth/login",
                      json={"username": username, "password": password})
    status = "OK" if r.status_code == 200 else "FAIL"
    print(f"  {username:20s} | {status} | {r.status_code}")
