import jwt
import requests
from datetime import datetime, timezone, timedelta

payload = {'user_id':1, 'username':'admin', 'role':'platform_admin', 'province_codes':['BJ','SH','TJ'], 'exp':datetime.now(timezone.utc)+timedelta(hours=8), 'type':'access'}
token = jwt.encode(payload, 'your-super-secret-key-change-in-production', algorithm='HS256')

headers = {'Authorization': f'Bearer {token}', 'Content-Type': 'application/json'}
body = {'query_text': '各省营收排名', 'session_id': 'test789', 'context_rounds': []}

response = requests.post('http://localhost:8000/api/query/natural', json=body, headers=headers)
result = response.json()

chart = result['data']['chart']
print(f'Chart type: {chart["type"]}')
print(f'Labels count: {len(chart["labels"])}')
print('Labels:', chart['labels'])