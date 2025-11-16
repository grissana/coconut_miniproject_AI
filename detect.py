import cv2
from ultralytics import YOLO
from tkinter import Tk, filedialog
import os

# เปิด dialog ให้เลือกหลายไฟล์ภาพจากโฟลเดอร์ test
Tk().withdraw()
file_paths = filedialog.askopenfilenames(
    title="เลือกไฟล์ภาพ",
    initialdir=os.path.abspath("test"),
    filetypes=[("Image files", "*.jpg;*.jpeg;*.png")]
)

# กำหนดค่าความมั่นใจ (confidence threshold)
CONFIDENCE_THRESHOLD = 0.5  # สามารถปรับค่าได้ตามต้องการ

if file_paths:
    model = YOLO("models/best.pt")
    for file_path in file_paths:
        results = model(file_path, conf=CONFIDENCE_THRESHOLD)
        result_img = results[0].plot()
        resized_img = cv2.resize(result_img, (600, 600))
        cv2.imshow("YOLOv8 Detection", resized_img)
        key = cv2.waitKey(0)
        if key & 0xFF == ord('q'):
            break
    cv2.destroyAllWindows()
else:
    print("ไม่ได้เลือกรูปภาพ")