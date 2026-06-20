# # ==========================================================
# # Imports
# # ==========================================================
# from fastapi import FastAPI, HTTPException
# from pydantic import BaseModel
# from typing import Optional, List
# from fastapi.middleware.cors import CORSMiddleware
# import requests
# import random
# import threading
# import time
# from datetime import datetime
# import json
# import os

# # ==========================================================
# # FastAPI Init
# # ==========================================================
# app = FastAPI(title="IMU + FSR + Stairs Medical Analysis Server")

# app.add_middleware(
#     CORSMiddleware,
#     allow_origins=["*"],
#     allow_methods=["*"],
#     allow_headers=["*"],
# )

# # ==========================================================
# # Firebase Config
# # ==========================================================
# FIREBASE_BASE_URL = "https://smart-shoes-555ee-default-rtdb.firebaseio.com"
# DEVICE_MAP_PATH = "device_patient_map.json"

# OFFLINE_FILE = "offline_data.json"


# # ==========================================================
# # Sensor Schema
# # ==========================================================
# class SensorData(BaseModel):
#     device_id: str
#     leg: str
#     phase: str
#     fsr: int
#     pitch: float
#     roll: float
#     step_interval: Optional[int] = 0
#     abnormal_imu: str
#     abnormal_fsr: str
#     imu_abnormal_count: int
#     fsr_abnormal_count: int
#     detection: Optional[str] = "normal"


# # ==========================================================
# # Storage
# # ==========================================================
# data_storage: List[dict] = []


# # ==========================================================
# # LOCAL STORAGE FUNCTIONS (NEW)
# # ==========================================================
# def save_offline(data):
#     if not os.path.exists(OFFLINE_FILE):
#         with open(OFFLINE_FILE, "w") as f:
#             json.dump([], f)

#     with open(OFFLINE_FILE, "r") as f:
#         current = json.load(f)

#     current.append(data)

#     with open(OFFLINE_FILE, "w") as f:
#         json.dump(current, f)

#     print("💾 Saved locally (offline mode)")


# def load_offline():
#     if not os.path.exists(OFFLINE_FILE):
#         return []

#     with open(OFFLINE_FILE, "r") as f:
#         return json.load(f)


# def clear_offline():
#     with open(OFFLINE_FILE, "w") as f:
#         json.dump([], f)


# # ==========================================================
# # INTERNET CHECK
# # ==========================================================
# def internet_available():
#     try:
#         requests.get("https://www.google.com", timeout=3)
#         return True
#     except:
#         return False


# # ==========================================================
# # Background Sync Thread (NEW)
# # ==========================================================
# def sync_offline_data():
#     while True:
#         if internet_available():
#             offline_data = load_offline()

#             if offline_data:
#                 print(f"🔄 Syncing {len(offline_data)} offline records...")

#                 for item in offline_data:
#                     try:
#                         send_to_firebase(item, item["patientId"])
#                     except:
#                         print("❌ Failed syncing item")

#                 clear_offline()
#                 print("✅ Sync completed")

#         time.sleep(10)


# threading.Thread(target=sync_offline_data, daemon=True).start()


# # ==========================================================
# # MAC Helpers
# # ==========================================================
# def normalize_mac(mac: str) -> str:
#     return mac.upper().strip()


# def reverse_mac(mac: str) -> str:
#     parts = mac.upper().split(":")
#     return ":".join(parts[::-1])


# # ==========================================================
# # Medical Analysis Functions
# # ==========================================================
# def analyze_balance(pitch, roll):
#     if abs(pitch) <= 10 and abs(roll) <= 10:
#         return "Stable"
#     elif abs(pitch) <= 20 and abs(roll) <= 20:
#         return "Moderate instability"
#     else:
#         return "Severe instability"


# def analyze_step_interval(step_interval):
#     if step_interval == 0:
#         return "Unknown"
#     if 400 <= step_interval <= 700:
#         return "Normal"
#     elif 300 <= step_interval < 400 or 700 < step_interval <= 900:
#         return "Slight abnormal"
#     else:
#         return "Abnormal"


# def analyze_pressure(fsr):
#     if fsr < 300:
#         return "Low pressure"
#     elif fsr <= 800:
#         return "Normal pressure"
#     else:
#         return "High pressure"


# def analyze_environment(detection):
#     if detection == "stairs":
#         return "Stairs detected"
#     return "Flat surface"


# def analyze_risk(balance, step, pressure, environment):
#     score = 0

#     if balance == "Severe instability":
#         score += 3
#     elif balance == "Moderate instability":
#         score += 2

#     if step == "Abnormal":
#         score += 2

#     if pressure != "Normal pressure":
#         score += 1

#     if environment == "Stairs detected":
#         score += 1

#     if score <= 1:
#         return "Low"
#     elif score <= 3:
#         return "Medium"
#     else:
#         return "High"


# def analyze_gait_phase(phase):
#     if phase.lower() == "stance":
#         return "Weight bearing"
#     elif phase.lower() == "swing":
#         return "Foot in air"
#     return "Unknown"


# # ==========================================================
# # Processing
# # ==========================================================
# def process_medical_analysis(sensor: SensorData):
#     return {
#         "gait_phase": sensor.phase,
#         "gait_description": analyze_gait_phase(sensor.phase),
#         "balance_status": analyze_balance(sensor.pitch, sensor.roll),
#         "step_interval_ms": sensor.step_interval,
#         "step_status": analyze_step_interval(sensor.step_interval),
#         "pressure": analyze_pressure(sensor.fsr),
#         "environment": analyze_environment(sensor.detection),
#         "risk_level": analyze_risk(
#             analyze_balance(sensor.pitch, sensor.roll),
#             analyze_step_interval(sensor.step_interval),
#             analyze_pressure(sensor.fsr),
#             analyze_environment(sensor.detection),
#         ),
#         "imu_abnormal_count": sensor.imu_abnormal_count,
#         "fsr_abnormal_count": sensor.fsr_abnormal_count,
#     }


# # ==========================================================
# # Fetch DEVICE ↔ PATIENT mapping from Firebase
# # ==========================================================
# def get_device_patient_map():
#     try:
#         url = f"{FIREBASE_BASE_URL}/{DEVICE_MAP_PATH}"
#         resp = requests.get(url, timeout=3)

#         if resp.status_code == 200:
#             print("🌐 Using Firebase device map")
#             return resp.json() or {}

#     except Exception as e:
#         print("⚠️ Firebase not available, switching to LOCAL map")

#     # fallback to local file
#     try:
#         with open("device_patient_map_local.json", "r") as f:
#             print("💾 Using LOCAL device map")
#             return json.load(f)
#     except:
#         print("❌ No local device map found")
#         return {}


# # ==========================================================
# # Firebase
# # ==========================================================
# def send_to_firebase(data, patient_id):
#     try:
#         now = datetime.now()
#         date_str = now.strftime("%Y-%m-%d")
#         leg = data["leg"]

#         url = f"{FIREBASE_BASE_URL}/sensor-data/{patient_id}/{date_str}/{leg}.json"
#         response = requests.post(url, json=data)

#         if response.status_code == 200:
#             print(f"✅ Sent to Firebase → {patient_id}")
#         else:
#             raise Exception("Firebase failed")

#     except:
#         save_offline(data)


# # ==========================================================
# # Endpoint
# # ==========================================================
# @app.post("/sensor-data")
# async def receive_data(sensor: SensorData):
#     device_id_raw = sensor.device_id

#     device_id_1 = normalize_mac(device_id_raw)
#     device_id_2 = reverse_mac(device_id_raw)

#     device_map = get_device_patient_map()

#     matched = None

#     for k, v in device_map.items():
#         key_norm = normalize_mac(k)
#         if device_id_1 == key_norm or device_id_2 == key_norm:
#             matched = v
#             break

#     if not matched:
#         raise HTTPException(status_code=404, detail="Device not registered")

#     patient_id = matched["patient_id"]

#     final_data = {
#         "timestamp": int(time.time()),
#         "patientId": patient_id,
#         "leg": matched["leg"],
#         "raw": sensor.dict(),
#         "medical": process_medical_analysis(sensor),
#     }

#     data_storage.append(final_data)

#     send_to_firebase(final_data, patient_id)

#     return {
#     "status": "success",
#     "patient": patient_id,
#     "medical_analysis": process_medical_analysis(sensor),
#     "raw_data": sensor.dict()
# }


# # ==========================================================
# # GET APIs
# # ==========================================================
# @app.get("/sensor-data")
# async def get_all():
#     return data_storage


# @app.get("/latest")
# async def get_latest():
#     if not data_storage:
#         raise HTTPException(status_code=404, detail="No data")
#     return data_storage[-1]


# ==========================================================
# Imports
# ==========================================================
from fastapi import FastAPI, HTTPException
from pydantic import BaseModel
from typing import Optional, List
from fastapi.middleware.cors import CORSMiddleware
import requests
import random
import threading
import time
from datetime import datetime
import json
import os

# ==========================================================
# FastAPI Init
# ==========================================================
app = FastAPI(title="IMU + FSR + Stairs Medical Analysis Server")

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)

# ==========================================================
# Firebase Config
# ==========================================================
FIREBASE_BASE_URL = "https://smart-shoes-555ee-default-rtdb.firebaseio.com"
DEVICE_MAP_PATH = "device_patient_map.json"

OFFLINE_FILE = "offline_data.json"


# ==========================================================
# Sensor Schema
# ==========================================================
class SensorData(BaseModel):
    device_id: str
    leg: str
    phase: str
    fsr: int
    pitch: float
    roll: float
    step_interval: Optional[int] = 0
    abnormal_imu: str
    abnormal_fsr: str
    imu_abnormal_count: int
    fsr_abnormal_count: int
    detection: Optional[str] = "normal"


# ==========================================================
# Storage
# ==========================================================
data_storage: List[dict] = []


# ==========================================================
# LOCAL STORAGE FUNCTIONS (NEW)
# ==========================================================
def save_offline(data):
    try:
        current = load_offline()
        current.append(data)

        with open(OFFLINE_FILE, "w") as f:
            json.dump(current, f)

        print("💾 Saved locally (offline mode)")

    except Exception as e:
        print("❌ Error saving offline:", e)


def load_offline():
    if not os.path.exists(OFFLINE_FILE):
        return []

    try:
        with open(OFFLINE_FILE, "r") as f:
            content = f.read().strip()
            if not content:
                return []
            return json.loads(content)
    except:
        print("⚠️ Corrupted offline file, resetting...")
        return []


def clear_offline():
    with open(OFFLINE_FILE, "w") as f:
        json.dump([], f)


# ==========================================================
# INTERNET CHECK
# ==========================================================
def internet_available():
    try:
        requests.get("https://www.google.com", timeout=3)
        return True
    except:
        return False


# ==========================================================
# Background Sync Thread (NEW)
# ==========================================================
def sync_offline_data():
    while True:
        try:
            if internet_available():
                offline_data = load_offline()

                if offline_data:
                    print(f"🔄 Syncing {len(offline_data)} offline records...")

                    for item in offline_data:
                        try:
                            send_to_firebase(item, item["patientId"])
                        except:
                            print("❌ Failed syncing item")

                    clear_offline()
                    print("✅ Sync completed")

        except Exception as e:
            print("❌ Sync thread error:", e)

        time.sleep(10)


threading.Thread(target=sync_offline_data, daemon=True).start()


# ==========================================================
# MAC Helpers
# ==========================================================
def normalize_mac(mac: str) -> str:
    return mac.upper().strip()


def reverse_mac(mac: str) -> str:
    parts = mac.upper().split(":")
    return ":".join(parts[::-1])


# ==========================================================
# Medical Analysis Functions
# ==========================================================
def analyze_balance(pitch, roll):
    if abs(pitch) <= 10 and abs(roll) <= 10:
        return "Stable"
    elif abs(pitch) <= 20 and abs(roll) <= 20:
        return "Moderate instability"
    else:
        return "Severe instability"


def analyze_step_interval(step_interval):
    if step_interval == 0:
        return "Unknown"
    if 400 <= step_interval <= 700:
        return "Normal"
    elif 300 <= step_interval < 400 or 700 < step_interval <= 900:
        return "Slight abnormal"
    else:
        return "Abnormal"


def analyze_pressure(fsr):
    if fsr < 300:
        return "Low pressure"
    elif fsr <= 800:
        return "Normal pressure"
    else:
        return "High pressure"


def analyze_environment(detection):
    if detection == "stairs":
        return "Stairs detected"
    return "Flat surface"


def analyze_risk(balance, step, pressure, environment):
    score = 0

    if balance == "Severe instability":
        score += 3
    elif balance == "Moderate instability":
        score += 2

    if step == "Abnormal":
        score += 2

    if pressure != "Normal pressure":
        score += 1

    if environment == "Stairs detected":
        score += 1

    if score <= 1:
        return "Low"
    elif score <= 3:
        return "Medium"
    else:
        return "High"


def analyze_gait_phase(phase):
    if phase.lower() == "stance":
        return "Weight bearing"
    elif phase.lower() == "swing":
        return "Foot in air"
    return "Unknown"


# ==========================================================
# Processing
# ==========================================================
def process_medical_analysis(sensor: SensorData):
    return {
        "gait_phase": sensor.phase,
        "gait_description": analyze_gait_phase(sensor.phase),
        "balance_status": analyze_balance(sensor.pitch, sensor.roll),
        "step_interval_ms": sensor.step_interval,
        "step_status": analyze_step_interval(sensor.step_interval),
        "pressure": analyze_pressure(sensor.fsr),
        "environment": analyze_environment(sensor.detection),
        "risk_level": analyze_risk(
            analyze_balance(sensor.pitch, sensor.roll),
            analyze_step_interval(sensor.step_interval),
            analyze_pressure(sensor.fsr),
            analyze_environment(sensor.detection),
        ),
        "imu_abnormal_count": sensor.imu_abnormal_count,
        "fsr_abnormal_count": sensor.fsr_abnormal_count,
    }


# ==========================================================
# Fetch DEVICE ↔ PATIENT mapping from Firebase
# ==========================================================
def get_device_patient_map():
    try:
        url = f"{FIREBASE_BASE_URL}/{DEVICE_MAP_PATH}"
        resp = requests.get(url, timeout=3)

        if resp.status_code == 200:
            print("🌐 Using Firebase device map")
            return resp.json() or {}

    except Exception as e:
        print("⚠️ Firebase not available, switching to LOCAL map")

    try:
        with open("device_patient_map_local.json", "r") as f:
            print("💾 Using LOCAL device map")
            return json.load(f)
    except:
        print("❌ No local device map found")
        return {}


# ==========================================================
# Firebase
# ==========================================================
def send_to_firebase(data, patient_id):
    try:
        now = datetime.now()
        date_str = now.strftime("%Y-%m-%d")
        leg = data["leg"]

        url = f"{FIREBASE_BASE_URL}/sensor-data/{patient_id}/{date_str}/{leg}.json"
        response = requests.post(url, json=data)

        if response.status_code == 200:
            print(f"✅ Sent to Firebase → {patient_id}")
        else:
            raise Exception("Firebase failed")

    except:
        save_offline(data)


# ==========================================================
# Endpoint
# ==========================================================
@app.post("/sensor-data")
async def receive_data(sensor: SensorData):
    device_id_raw = sensor.device_id

    device_id_1 = normalize_mac(device_id_raw)
    device_id_2 = reverse_mac(device_id_raw)

    device_map = get_device_patient_map()

    matched = None

    for k, v in device_map.items():
        key_norm = normalize_mac(k)
        if device_id_1 == key_norm or device_id_2 == key_norm:
            matched = v
            break

    if not matched:
        raise HTTPException(status_code=404, detail="Device not registered")

    patient_id = matched["patient_id"]

    final_data = {
        "timestamp": int(time.time()),
        "patientId": patient_id,
        "leg": matched["leg"],
        "raw": sensor.dict(),
        "medical": process_medical_analysis(sensor),
    }

    # 🔥 الإضافة الوحيدة (طباعة الداتا)
    print("📥 Received Data:")
    print(json.dumps(final_data, indent=2))

    data_storage.append(final_data)

    send_to_firebase(final_data, patient_id)

    return {
        "status": "success",
        "patient": patient_id,
        "medical_analysis": process_medical_analysis(sensor),
        "raw_data": sensor.dict()
    }


# ==========================================================
# GET APIs
# ==========================================================
@app.get("/sensor-data")
async def get_all():
    return data_storage


@app.get("/latest")
async def get_latest():
    if not data_storage:
        raise HTTPException(status_code=404, detail="No data")
    return data_storage[-1]