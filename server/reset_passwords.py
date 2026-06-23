"""重置所有用户密码"""
from app.database import SessionLocal
from app.models.orm_models import User
from app.auth.jwt_utils import get_password_hash

db = SessionLocal()

admin_hash = get_password_hash("admin123")
user_hash = get_password_hash("123456")

# 更新 admin 密码
db.query(User).filter(User.username == "admin").update(
    {"hashed_password": admin_hash}
)
# 更新其他用户密码
db.query(User).filter(User.username != "admin").update(
    {"hashed_password": user_hash}
)
db.commit()

# 验证
for user in db.query(User).all():
    print(f"  {user.username:20s} | {user.role.value:20s} | hash={user.hashed_password[:20]}...")

db.close()
print("\n密码重置完成！")
print("  admin → admin123")
print("  其他用户 → 123456")
