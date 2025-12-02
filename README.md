# Sistema de detección de vehículos a escala con YOLOv8 y microcontroladores usando WiFi, MQTT, interrupciones y tareas Programadas

Este proyecto fue desarrollado para la materia de microcontroladores y combina técnicas avanzadas de visión artificial mediante YOLOv8 con un sistema embebido basado en un microcontrolador (ESP32 o ESP8266). El objetivo principal es crear un sistema capaz de detectar vehículos a escala en tiempo real y enviar los eventos detectados al microcontrolador a través de MQTT, donde serán procesados mediante tareas programadas e interrupciones de hardware
---

# 📌 1. Objetivo General

Diseñar e implementar un sistema inteligente que detecte vehículos a escala mediante inteligencia artificial y que, a su vez, active acciones en un microcontrolador utilizando comunicación WiFi, manejo de interrupciones y tareas programadas.

---

# 🎯 2. Objetivos Específicos

- Aplicar un modelo de visión artificial (YOLOv8) capaz de identificar vehículos por medio de una cámara.
- Establecer comunicación WiFi entre una computadora y un microcontrolador.
- Implementar un esquema de mensajes MQTT para transmitir las detecciones en tiempo real.
- Diseñar e implementar interrupciones que reaccionen a eventos.
- Programar tareas periódicas (usando FreeRTOS) que supervisen el estado del sistema, procesen los mensajes MQTT y controlen actuadores.
- Integrar todos los componentes en un sistema funcional y estable.

---

# 🧠 3. Arquitectura General del Sistema

El sistema está compuesto por dos módulos principales:

---

## 🔹 **A. Visión Artificial (Python)**

- Cámara conectada a la PC.
- YOLOv8 configurado para detectar vehículos.
- Ajustes especiales para detectar objetos pequeños:
  - Tamaño de imagen incrementado (`imgsz = 960`)
  - Umbral de confianza reducido (`conf = 0.25`)
  - IOU ampliado (`iou = 0.7`)
- Envío inmediato del evento de detección mediante MQTT al microcontrolador.

---

## 🔹 **B. Módulo Microcontrolador (ESP32)**

- Conexión WiFi establecida al mismo router que la PC.
- Suscripción a un broker MQTT (local).
- Manejo de interrupciones por:
  - Timers internos  
  - Entradas digitales  
  - Cambios requeridos por la lógica del sistema  
- Ejecución de tareas programadas que:
  - Revisan el estado de MQTT
  - Controlan actuadores (semáforo)
  - Registran eventos

---

# 🚦 4. Flujo de Funcionamiento

1. **La cámara captura continuamente la escena.**
2. YOLOv8 procesa cada cuadro mediante:
   ```python
   results = model(frame, imgsz=960, conf=0.25, iou=0.7)
3. Comunicación
- Protocolo **MQTT**
- Topic:
  - `vehiculos/detectado`
4. Microcontrolador
- Biblioteca `PubSubClient` para MQTT
- Conexión WiFi mediante `WiFi.h`
- Manejo de interrupciones
- Tareas programadas con FreeRTOS
 
