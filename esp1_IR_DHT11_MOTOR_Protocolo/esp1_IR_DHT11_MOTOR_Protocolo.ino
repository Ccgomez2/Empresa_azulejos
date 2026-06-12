#include <DHTesp.h>

// ----------- PINES SENSORES -----------
#define BOTON 2
#define IR_SENSOR 18
#define MOTOR 48
#define DHTPIN 7

// ----------- PINES RS485 -----------
#define RXD2 16
#define TXD2 17

DHTesp dht;

bool sistemaEnMarcha = false;
bool botonAnterior = LOW;

int contadorPiezas = 0;

unsigned long ultimoEnvio = 0;
const unsigned long intervaloEnvio = 2000; /

void setup() {
  Serial.begin(115200);

  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);

  pinMode(BOTON, INPUT);
  pinMode(IR_SENSOR, INPUT);
  pinMode(MOTOR, OUTPUT);

  digitalWrite(MOTOR, LOW);

  dht.setup(DHTPIN, DHTesp::DHT11);

  Serial.println("ESP32 1 - Maestro iniciado");
}

void loop() {
  leerBoton();

  if (sistemaEnMarcha) {
    digitalWrite(MOTOR, HIGH);
    detectarPieza();
  } else {
    digitalWrite(MOTOR, LOW);
  }

  enviarDatosRS485();
}

void leerBoton() {
  bool botonActual = digitalRead(BOTON);

  if (botonActual == HIGH && botonAnterior == LOW) {
    sistemaEnMarcha = !sistemaEnMarcha;

    if (sistemaEnMarcha) {
      Serial.println(">>> SISTEMA EN MARCHA");
    } else {
      Serial.println(">>> SISTEMA PARADO");
    }

    delay(300);
  }

  botonAnterior = botonActual;
}

void detectarPieza() {
  bool piezaDetectada = digitalRead(IR_SENSOR) == LOW;

  if (piezaDetectada) {
    contadorPiezas++;

    Serial.print(">>> PIEZA DETECTADA | CONTADOR = ");
    Serial.println(contadorPiezas);

    delay(2000); 
  }
}

void enviarDatosRS485() {
  if (millis() - ultimoEnvio >= intervaloEnvio) {
    ultimoEnvio = millis();

    TempAndHumidity datos = dht.getTempAndHumidity();

    float temperatura = datos.temperature;
    float humedad = datos.humidity;

    bool piezaDetectada = digitalRead(IR_SENSOR) == LOW;

    String trama =
      "ESTADO:" + String(sistemaEnMarcha ? "MARCHA" : "PARADO") +
      ";TEMP:" + String(temperatura, 1) +
      ";HUM:" + String(humedad, 1) +
      ";PIEZA:" + String(piezaDetectada ? 1 : 0) +
      ";CONTADOR:" + String(contadorPiezas);

    Serial2.println(trama);

    Serial.println("Enviado por RS485:");
    Serial.println(trama);
    Serial.println("--------------------");
  }
}