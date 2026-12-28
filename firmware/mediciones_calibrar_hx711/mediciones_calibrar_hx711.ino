
#include <Arduino.h>
#include "HX711.h"

// Pines ESP32-S3
#define HX711_DOUT 4
#define HX711_SCK  5

HX711 balanza;

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("CHOCONTROL - PRUEBA HX711");

  balanza.begin(HX711_DOUT, HX711_SCK);

  Serial.println("Esperando HX711...");
}

void loop() {

  if (balanza.is_ready()) {

    long lectura = balanza.read();

    Serial.print("Lectura ADC: ");
    Serial.println(lectura);

  } else {

    Serial.println("ERROR: HX711 no detectado");

  }

  delay(300);
}
