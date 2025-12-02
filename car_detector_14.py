import cv2
import time
import paho.mqtt.client as mqtt
from ultralytics import YOLO
from pygrabber.dshow_graph import FilterGraph

# ============================================================
# 🔧 CONFIGURACIÓN GENERAL
# ============================================================
MODEL_PATH = "yolov8n.pt"      # Modelo YOLO Nano
MAX_CAMERAS = 3                # Máximo de cámaras USB
VEHICLE_CLASSES = [2, 3, 5, 7] # car, motorcycle, bus, truck
TIEMPO_ESTABILIDAD = 0.5       # segundos (500 ms)

# ============================================================
# 🌐 CONEXIÓN MQTT
# ============================================================
BROKER = "192.168.0.102"
PORT = 1883
TOPIC = "semaforo/prioridad"

print("Conectando al broker MQTT...")
mqtt_client = mqtt.Client(client_id="detector_vehiculos")
mqtt_client.connect(BROKER, PORT, 60)
mqtt_client.loop_start()
print(f"✅ Conectado a MQTT ({BROKER}:{PORT}) - publicando en '{TOPIC}'")

# ============================================================
# 🧠 MODELO YOLO
# ============================================================
print("Cargando modelo YOLO...")
model = YOLO(MODEL_PATH, verbose=False)
print("Modelo cargado.")

# ============================================================
# 🎥 DETECCIÓN DE CÁMARAS USB
# ============================================================
print("\n🔍 Buscando cámaras USB...")

graph = FilterGraph()
devices = graph.get_input_devices()

print("Cámaras detectadas:")
for i, name in enumerate(devices):
    print(f" [{i}] {name}")

# --- Filtrar solo cámaras USB ---
usb_indices = [
    i for i, name in enumerate(devices)
    if ("USB" in name.upper()) or ("GENERAL" in name.upper()) or ("WEBCAM" in name.upper())
]

# --- Excluir cámaras integradas ---
usb_indices = [
    i for i in usb_indices
    if not any(x in devices[i].upper() for x in ["INTEGRATED", "VGA", "HD CAMERA"])
]

usb_indices = usb_indices[:MAX_CAMERAS]

if not usb_indices:
    print("❌ No se detectaron cámaras USB.")
    exit()

print("\n✅ Cámaras seleccionadas:")
for i in usb_indices:
    print(f" [{i}] {devices[i]}")

caps = [cv2.VideoCapture(i, cv2.CAP_DSHOW) for i in usb_indices]
time.sleep(2)

# ============================================================
# 🔁 BUCLE PRINCIPAL
# ============================================================
ultimo_envio = ""
mensaje_pendiente = None
tiempo_cambio = None

while True:
    conteos = []
    frames = []

    # ============================================================
    # 🖼️ CAPTURA Y DETECCIÓN
    # ============================================================
    for cap in caps:
        ret, frame = cap.read()
        if not ret:
            conteos.append(0)
            frames.append(None)
            continue

        # YOLO optimizado
        results = model.predict(frame, imgsz=640, conf=0.35, verbose=False)

        conteo = 0
        for r in results:
            clases = r.boxes.cls.tolist()
            conteo += sum(clases.count(cls) for cls in VEHICLE_CLASSES)

        conteos.append(conteo)
        frames.append(frame)

    # ============================================================
    # 📨 FORMAR MENSAJE MQTT
    # ============================================================
    # Ejemplo: CUENTAS:3,0,5
    mensaje = "CUENTAS:" + ",".join(str(c) for c in conteos)

    # ============================================================
    # 🕒 FILTRO DE ESTABILIDAD (500 ms)
    # ============================================================
    if mensaje != ultimo_envio:
        if mensaje_pendiente != mensaje:
            mensaje_pendiente = mensaje
            tiempo_cambio = time.time()

        elif time.time() - tiempo_cambio >= TIEMPO_ESTABILIDAD:
            try:
                mqtt_client.publish(TOPIC, mensaje)
                print(f"📤 Enviado MQTT: {mensaje}  | Conteos: {conteos}")
                ultimo_envio = mensaje
                mensaje_pendiente = None
                tiempo_cambio = None
            except Exception as e:
                print("⚠️ Error publicando MQTT:", e)
                break

    # ============================================================
    # 🖼️ VISUALIZACIÓN EN TIEMPO REAL
    # ============================================================
    for i, frame in enumerate(frames):
        if frame is None:
            continue

        color = (0, 255, 0) if conteos[i] > 0 else (0, 0, 255)
        texto_estado = f"{conteos[i]} vehiculos"

        cv2.putText(frame, f"Cam{i}: {texto_estado}",
                    (30, 40), cv2.FONT_HERSHEY_SIMPLEX, 1, color, 2)

        cv2.imshow(f"Cam {i}", frame)

    # Salir con ESC
    if cv2.waitKey(1) & 0xFF == 27:
        break

# ============================================================
# 🔚 LIMPIEZA
# ============================================================
for cap in caps:
    cap.release()

mqtt_client.loop_stop()
mqtt_client.disconnect()
cv2.destroyAllWindows()

print("🔚 Cámaras liberadas y desconectado de MQTT.")
