from ultralytics import YOLO

model = YOLO("models/yolov8n.pt")

train_results = model.train(
    data="datasets/data.yaml",
    epochs=100,
    imgsz=640,
    device="cpu",
    workers=0,
    # batch=16,
    # name="yolov8n_custom",
    # exist_ok=True
)

metrics = model.val()