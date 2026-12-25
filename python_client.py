# python_client.py (Run this on your computer or phone)
import requests
import time
import hashlib
import project_secrets

TARGET_IP = project_secrets.ESP32_IP # Your ESP32 IP address
SECRET_KEY = project_secrets.TEXT_KEY #Secret key in secrets file

# 1. Capture the current timestamp
timestamp = str(int(time.time()))

# 2. Combine and Hash using SHA-256
payload = timestamp + SECRET_KEY
generated_hash = hashlib.sha256(payload.encode()).hexdigest()

# 3. Transmit both variables securely
url = f"http://{TARGET_IP}/secure-unlock"
data_payload = {"timestamp": timestamp, "hash": generated_hash}
response = requests.post(url, json=data_payload)
print(response.text)