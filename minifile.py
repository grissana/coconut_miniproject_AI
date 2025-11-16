from ultralytics import YOLO
import cv2
import paho.mqtt.client as mqtt
import json
import os
import datetime
from supabase import create_client, Client

# ------------------------------ NETPIE ------------------------------
CLIENT_ID = "d62b294d-0bb5-46a9-82df-fbf2279e33f6"
TOKEN = "s6W82vfBBYRoXgJBdBeB8RRz29AUsNQ1"
SECRET = "3vQvfyTUsaxMszH2rwzHMSjkDruNmkx7"
HOST = "mqtt.netpie.io"
PORT = 1883

client = mqtt.Client(client_id=CLIENT_ID)
client.username_pw_set(TOKEN, SECRET)

def on_connect(client, userdata, flags, rc):
    if rc == 0:
        print("✅ Connected to NETPIE2020")
    else:
        print("❌ Failed to connect:", rc)

def on_message(client, userdata, msg):
    print(f"📩 {msg.topic}: {msg.payload.decode()}")

client.on_connect = on_connect
client.on_message = on_message
client.connect(HOST, PORT, 60)
client.loop_start()

# ------------------------------ Supabase ------------------------------
SUPABASE_URL = "https://uwibqlluzrlzidjlhbjt.supabase.co"
SUPABASE_KEY = "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiJzdXBhYmFzZSIsInJlZiI6InV3aWJxbGx1enJsemlkamxoYmp0Iiwicm9sZSI6ImFub24iLCJpYXQiOjE3NjI5NDgwOTEsImV4cCI6MjA3ODUyNDA5MX0.fZvBomXhZPl_uVB0BA2YcpOd_Uwh6CpSBtX2kFSU1yg"
supabase: Client = create_client(SUPABASE_URL, SUPABASE_KEY)

# ------------------------------ YOLO ------------------------------
model = YOLO("best.pt")
CONF_THRESHOLD = 0.6

# ------------------------------ อ่านภาพจากโฟลเดอร์ test ------------------------------
folder_path = r"D:\Grissana\Yolov11\test"
if not os.path.exists(folder_path):
    print("❌ ไม่พบโฟลเดอร์ test")
    exit()

image_files = [f for f in os.listdir(folder_path) if f.lower().endswith(('.jpg', '.png', '.jpeg'))]
if not image_files:
    print("⚠️ ไม่พบไฟล์ภาพในโฟลเดอร์")
    exit()

print("✅ เริ่มตรวจจับภาพในโฟลเดอร์ test...")

# ------------------------------ แสดงผล ------------------------------
window_name = "YOLO + NETPIE + Supabase"
cv2.namedWindow(window_name, cv2.WINDOW_NORMAL)
cv2.resizeWindow(window_name, 600, 600)

index = 0  # สำหรับเลื่อนภาพ
while 0 <= index < len(image_files):
    image_file = image_files[index]
    image_path = os.path.join(folder_path, image_file)
    frame = cv2.imread(image_path)

    if frame is None:
        print(f"⚠️ ไม่สามารถอ่านภาพ: {image_file}")
        index += 1
        continue

    # ------------------------------ ตรวจจับวัตถุ ------------------------------
    results = model(frame, verbose=False)
    boxes = results[0].boxes
    annotated_frame = results[0].plot()

    if boxes is not None and len(boxes) > 0:
        confs = boxes.conf
        indices = [i for i, c in enumerate(confs) if c >= CONF_THRESHOLD]

        if len(indices) > 0:
            names = model.names
            first_index = indices[0]
            cls_id = int(boxes[first_index].cls[0])
            conf = float(boxes[first_index].conf[0])
            label = str(names[cls_id])
            confidence = round(conf * 100, 1)

            # ------------------------------ เตรียมข้อมูลส่ง NETPIE ------------------------------
            detected_objects = []
            count_per_layer = {}

            for i in indices:
                cls = int(boxes[i].cls[0])
                conf_val = round(float(boxes[i].conf[0]) * 100, 1)
                obj_label = str(names[cls])
                detected_objects.append({"object": obj_label, "confidence": conf_val})

                # นับจำนวนลูกต่อชั้น เช่น "coco_1.5" -> "1.5"
                if "_" in obj_label:
                    layer = obj_label.split("_")[1]
                    count_per_layer[layer] = count_per_layer.get(layer, 0) + 1

            # ------------------------------ ส่ง @msg ------------------------------
            client.publish("@msg/update", json.dumps({"detected": detected_objects}))
            print(f"🚀 ส่ง @msg: {detected_objects}")

            # ------------------------------ ส่ง @shadow ------------------------------
            shadow_data = {"data": {"object": label, "confidence": confidence, "counts": count_per_layer}}
            client.publish("@shadow/data/update", json.dumps(shadow_data))
            print(f"💾 ส่ง @shadow: {shadow_data}")

            # ------------------------------ ส่ง Supabase ------------------------------
            for layer, count in count_per_layer.items():
                data = {
                    "created_at": datetime.datetime.now().isoformat(),
                    "count": count,
                    "layer": layer,
                    "confidence": confidence
                }
                response = supabase.table("coconut_detection").insert(data).execute()
                if response.data is not None and len(response.data) > 0:
                    print(f"📤 ส่ง Supabase สำเร็จ: {data}")
                else:
                    print(f"❌ ส่ง Supabase ล้มเหลว: {data}")

    # ------------------------------ แสดงภาพและควบคุมการเลื่อน ------------------------------
    cv2.imshow(window_name, annotated_frame)
    key = cv2.waitKey(0) & 0xFF

    if key == ord('q'):
        print("🚪 ออกจากโปรแกรม")
        break
    elif key == ord('n'):  # กด n -> ภาพถัดไป
        index += 1
    elif key == ord('b'):  # กด b -> ย้อนกลับ
        index -= 1
    else:
        print("⚠️ กด 'n' ถัดไป, 'b' ย้อนกลับ, 'q' ออก")

cv2.destroyAllWindows()
client.loop_stop()
client.disconnect()
print("🛑 โปรแกรมสิ้นสุดการทำงาน")
