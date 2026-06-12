#include <WiFi.h>
#include <PubSubClient.h>

// ----------- WIFI -----------
const char* ssid = "IphoneCarlita";
const char* password = "Albertitoo22";

// ----------- MQTT -----------
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;

// ----------- RS485 -----------
#define RXD2 16
#define TXD2 17

// ----------- LEDS -----------
#define LED_VERDE 4
#define LED_AMARILLO 5
#define LED_ROJO 6

WiFiClient espClient;
PubSubClient client(espClient);

float temperatura = 0;
float humedad = 0;
int contador = 0;

void setup() {
  Serial.begin(115200);

  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);

  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_AMARILLO, OUTPUT);
  pinMode(LED_ROJO, OUTPUT);

  conectarWiFi();

  client.setServer(mqtt_server, mqtt_port);

  Serial.println("ESP32 2 - Gateway iniciado");
}

void loop() {
  if (!client.connected()) {
    reconectarMQTT();
  }

  client.loop();

  if (Serial2.available()) {
    String trama = Serial2.readStringUntil('\n');
    trama.trim();

    Serial.println("Datos recibidos:");
    Serial.println(trama);

    leerDatos(trama);
    controlarLEDs();
    publicarMQTT();

    Serial.println("----------------------");
  }
}

void conectarWiFi() {
  Serial.print("Conectando a WiFi");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi conectado");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

void reconectarMQTT() {
  while (!client.connected()) {
    Serial.print("Conectando a MQTT...");

    String clientId = "ESP32_Gateway_Ceramica_";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println(" conectado");
    } else {
      Serial.print(" error rc=");
      Serial.println(client.state());
      delay(2000);
    }
  }
}

void leerDatos(String trama) {
  temperatura = obtenerValor(trama, "TEMP:").toFloat();
  humedad = obtenerValor(trama, "HUM:").toFloat();
  contador = obtenerValor(trama, "CONTADOR:").toInt();

  Serial.print("Temperatura: ");
  Serial.println(temperatura);

  Serial.print("Humedad: ");
  Serial.println(humedad);

  Serial.print("Contador: ");
  Serial.println(contador);
}

String obtenerValor(String trama, String clave) {
  int inicio = trama.indexOf(clave);

  if (inicio == -1) return "0";

  inicio += clave.length();

  int fin = trama.indexOf(";", inicio);

  if (fin == -1) {
    fin = trama.length();
  }

  return trama.substring(inicio, fin);
}

void controlarLEDs() {
  digitalWrite(LED_VERDE, LOW);
  digitalWrite(LED_AMARILLO, LOW);
  digitalWrite(LED_ROJO, LOW);

  if (temperatura < 26) {
    digitalWrite(LED_VERDE, HIGH);
  } 
  else if (temperatura >= 26 && temperatura <= 28) {
    digitalWrite(LED_AMARILLO, HIGH);
  } 
  else {
    digitalWrite(LED_ROJO, HIGH);
  }
}

void publicarMQTT() {

  client.publish(
    "carlaynuria/azulejos/proyecto/temperatura",
    String(temperatura, 1).c_str()
  );

  client.publish(
    "carlaynuria/azulejos/proyecto/humedad",
    String(humedad, 1).c_str()
  );

  client.publish(
    "carlaynuria/azulejos/proyecto/contador",
    String(contador).c_str()
  );

  Serial.println("Datos publicados por MQTT");
}