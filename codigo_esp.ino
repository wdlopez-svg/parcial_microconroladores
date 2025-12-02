#include <WiFi.h>
#include <PubSubClient.h>

/* ---------------- CONFIGURACIÓN WiFi & MQTT ---------------- */
const char* ssid = "ELAG_PIME";
const char* password = "IngenieriaMecatronica";
const char* mqtt_server = "192.168.0.102";

WiFiClient espClient;
PubSubClient client(espClient);

bool mqttConectado = false;

/* --------- NUEVA BANDERA PARA SOLICITAR CRUCE PEATONAL ---------- */
volatile bool peatonSolicitado = false;

/* ----------- NUEVOS PINES SOLICITADOS ----------- */
#define S0_RED     4
#define S0_YELLOW  5
#define S0_GREEN   18

#define S1_RED     15
#define S1_YELLOW  16
#define S1_GREEN   17

#define S2_RED     19
#define S2_YELLOW  22
#define S2_GREEN   21

/* ---------------- PINES SEMÁFOROS (REMAPEADOS) ---------------- */
#define R1 S0_RED
#define Y1 S0_YELLOW
#define G1 S0_GREEN

#define R2 S1_RED
#define Y2 S1_YELLOW
#define G2 S1_GREEN

#define R3 S2_RED
#define Y3 S2_YELLOW
#define G3 S2_GREEN

/* ---------------- BOTÓN PEATONAL ---------------- */
#define BOTON 26   // Cambiado de 4 → 26

/* -------- DATOS RECIBIDOS: CARROS DETECTADOS -------- */
int c1 = 0, c2 = 0, c3 = 0;

/* ---------------- FUNCIONES SEMÁFOROS ---------------- */
void apagarTodos() {
  digitalWrite(R1, HIGH); digitalWrite(Y1, LOW); digitalWrite(G1, LOW);
  digitalWrite(R2, HIGH); digitalWrite(Y2, LOW); digitalWrite(G2, LOW);
  digitalWrite(R3, HIGH); digitalWrite(Y3, LOW); digitalWrite(G3, LOW);
}

void setSemaforo(int n, int estado) {
  int R, Y, G;
  if (n == 1) { R = R1; Y = Y1; G = G1; }
  else if (n == 2) { R = R2; Y = Y2; G = G2; }
  else { R = R3; Y = Y3; G = G3; }

  if (estado == 0) {
    digitalWrite(R, HIGH); digitalWrite(Y, LOW); digitalWrite(G, LOW);
  } else if (estado == 1) {
    digitalWrite(R, LOW); digitalWrite(Y, HIGH); digitalWrite(G, LOW);
  } else {
    digitalWrite(R, LOW); digitalWrite(Y, LOW); digitalWrite(G, HIGH);
  }
}

/* ---------------- FUNCION PARA SINCRONIZAR LEDS FISICOS ---------------- */
void actualizarLeds(int s1, int s2, int s3) {
  // Semáforo 1
  if (s1 == 0) { digitalWrite(R1, HIGH); digitalWrite(Y1, LOW);  digitalWrite(G1, LOW); }
  if (s1 == 1) { digitalWrite(R1, LOW);  digitalWrite(Y1, HIGH); digitalWrite(G1, LOW); }
  if (s1 == 2) { digitalWrite(R1, LOW);  digitalWrite(Y1, LOW);  digitalWrite(G1, HIGH); }

  // Semáforo 2
  if (s2 == 0) { digitalWrite(R2, HIGH); digitalWrite(Y2, LOW);  digitalWrite(G2, LOW); }
  if (s2 == 1) { digitalWrite(R2, LOW);  digitalWrite(Y2, HIGH); digitalWrite(G2, LOW); }
  if (s2 == 2) { digitalWrite(R2, LOW);  digitalWrite(Y2, LOW);  digitalWrite(G2, HIGH); }

  // Semáforo 3
  if (s3 == 0) { digitalWrite(R3, HIGH); digitalWrite(Y3, LOW);  digitalWrite(G3, LOW); }
  if (s3 == 1) { digitalWrite(R3, LOW);  digitalWrite(Y3, HIGH); digitalWrite(G3, LOW); }
  if (s3 == 2) { digitalWrite(R3, LOW);  digitalWrite(Y3, LOW);  digitalWrite(G3, HIGH); }
}

/* ---------------- IMPRESIÓN EN CONSOLA ---------------- */
void imprimirSemaforos(int s1, int s2, int s3, int t1, int t2, int t3) {
  actualizarLeds(s1, s2, s3);   // 🔥 enciende los LEDs reales

  String r1 = (s1 == 0) ? "🔴" : "⚫";  
  String a1 = (s1 == 1) ? "🟡" : "⚫";
  String v1 = (s1 == 2) ? "🟢" : "⚫";

  String r2 = (s2 == 0) ? "🔴" : "⚫";
  String a2 = (s2 == 1) ? "🟡" : "⚫";
  String v2 = (s2 == 2) ? "🟢" : "⚫";

  String r3 = (s3 == 0) ? "🔴" : "⚫";
  String a3 = (s3 == 1) ? "🟡" : "⚫";
  String v3 = (s3 == 2) ? "🟢" : "⚫";

  Serial.println("-------------------------------------------");
  Serial.println("sem1   sem2   sem3");
  Serial.println(r1 + "      " + r2 + "      " + r3);
  Serial.println(a1 + "      " + a2 + "      " + a3);
  Serial.println(v1 + "      " + v2 + "      " + v3);
  Serial.println("");

  char buffer[64];
  sprintf(buffer, "%-7s %-7s %-7s",
        (String(t1) + "s").c_str(),
        (String(t2) + "s").c_str(),
        (String(t3) + "s").c_str());
  Serial.println(buffer);

  Serial.println("-------------------------------------------\n");
}

/* ---------------- MQTT CALLBACK ---------------- */
void callback(char* topic, byte* message, unsigned int len) {
  String msg;
  for (int i = 0; i < len; i++) msg += (char)message[i];

  if (msg.startsWith("CUENTAS:")) {
    int p1 = msg.indexOf(':') + 1;
    int p2 = msg.indexOf(',');
    int p3 = msg.indexOf(',', p2 + 1);

    c1 = msg.substring(p1, p2).toInt();
    c2 = msg.substring(p2 + 1, p3).toInt();
    c3 = msg.substring(p3 + 1).toInt();
  }
}

/* ---------------- CONEXIÓN MQTT ---------------- */
void reconnect() {
  while (!client.connected()) {
    if (client.connect("esp32_control")) {
      client.subscribe("semaforo/prioridad");
      mqttConectado = true;
    } else {
      mqttConectado = false;
      delay(2000);
    }
  }
}

/* ------------------ TAREA 1: SIN MQTT ------------------ */
void tareaNoMQTT(void *p) {
  for (;;) {
    if (!mqttConectado) {

      // semáforo 1
      setSemaforo(1, 1); imprimirSemaforos(1,0,0,0,0,0); vTaskDelay(1000);
      setSemaforo(1, 2); imprimirSemaforos(2,0,0,5,0,0); vTaskDelay(5000);

      // semáforo 2
      setSemaforo(2, 1); imprimirSemaforos(0,1,0,0,0,0); vTaskDelay(1000);
      setSemaforo(2, 2); imprimirSemaforos(0,2,0,0,5,0); vTaskDelay(5000);

      // semáforo 3
      setSemaforo(3, 1); imprimirSemaforos(0,0,1,0,0,0); vTaskDelay(1000);
      setSemaforo(3, 2); imprimirSemaforos(0,0,2,0,0,5); vTaskDelay(5000);

      /* ---- AL FINAL DEL CICLO: ¿SOLICITAR PEATÓN? ---- */
      if (peatonSolicitado) {
        apagarTodos();
        imprimirSemaforos(0,0,0,0,0,0);
        vTaskDelay(10000 / portTICK_PERIOD_MS);
        peatonSolicitado = false;
      }
    }

    vTaskDelay(50 / portTICK_PERIOD_MS);
  }
}

/* ------------------ TAREA 2: CON MQTT ------------------ */
void tareaConVehiculos(void *p) {
  for (;;) {
    if (mqttConectado) {

      int t1 = 5 + (c1 * 3);
      int t2 = 5 + (c2 * 3);
      int t3 = 5 + (c3 * 3);

      // semáforo 1
      setSemaforo(1, 1); imprimirSemaforos(1,0,0,0,0,0); vTaskDelay(1000);
      setSemaforo(1, 2); imprimirSemaforos(2,0,0,t1,0,0); vTaskDelay(t1*1000);

      // semáforo 2
      setSemaforo(2, 1); imprimirSemaforos(0,1,0,0,0,0); vTaskDelay(1000);
      setSemaforo(2, 2); imprimirSemaforos(0,2,0,0,t2,0); vTaskDelay(t2*1000);

      // semáforo 3
      setSemaforo(3, 1); imprimirSemaforos(0,0,1,0,0,0); vTaskDelay(1000);
      setSemaforo(3, 2); imprimirSemaforos(0,0,2,0,0,t3); vTaskDelay(t3*1000);

      /* ---- AL FINAL DEL CICLO: ¿SOLICITAR PEATÓN? ---- */
      if (peatonSolicitado) {
        apagarTodos();
        imprimirSemaforos(0,0,0,0,0,0);
        vTaskDelay(10000 / portTICK_PERIOD_MS);
        peatonSolicitado = false;
      }
    }

    vTaskDelay(50 / portTICK_PERIOD_MS);
  }
}

/* ------------------ TAREA 3: BOTÓN PEATONAL ------------------ */
void tareaPeaton(void *p) {
  pinMode(BOTON, INPUT_PULLUP);

  for (;;) {
    if (digitalRead(BOTON) == LOW) {
      peatonSolicitado = true;
      vTaskDelay(300); // anti-rebote
    }
    vTaskDelay(50 / portTICK_PERIOD_MS);
  }
}

/* ---------------- SETUP ---------------- */
void setup() {
  Serial.begin(115200);

  pinMode(R1, OUTPUT); pinMode(Y1, OUTPUT); pinMode(G1, OUTPUT);
  pinMode(R2, OUTPUT); pinMode(Y2, OUTPUT); pinMode(G2, OUTPUT);
  pinMode(R3, OUTPUT); pinMode(Y3, OUTPUT); pinMode(G3, OUTPUT);

  apagarTodos();

  WiFi.begin(ssid, password);
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);

  xTaskCreate(tareaNoMQTT, "tarea1", 5000, NULL, 1, NULL);
  xTaskCreate(tareaConVehiculos, "tarea2", 5000, NULL, 1, NULL);
  xTaskCreate(tareaPeaton, "peaton", 4096, NULL, 1, NULL);
}

/* ---------------- LOOP ---------------- */
void loop() {
  if (!client.connected()) reconnect();
  client.loop();
}
