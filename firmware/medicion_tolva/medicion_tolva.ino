
#include <Arduino.h>

// =====================================
// PINES ULTRASONICOS
// =====================================

#define TRIG_1 6
#define ECHO_1 7

#define TRIG_2 15
#define ECHO_2 16

// =====================================
// DIMENSIONES DE LA TOLVA (mm)
// =====================================

const float ANCHO_SUP = 161.55 / 2.0;
const float LARGO_SUP = 161.55;

const float ANCHO_INF = 38.0 / 2.0;
const float LARGO_INF = 38.0;

const float ALTURA_INCLINADA = 107.0;
const float ALTURA_RECTA = 70.0;
const float ALTURA_TOTAL = 177.0;

// Distancia desde sensor al fondo (mm)
// Calibrar con cada compartimiento vacio
const float DISTANCIA_VACIO_1 = 177.0;
const float DISTANCIA_VACIO_2 = 177.0;

// Margen de seguridad: 2 cm
const float MARGEN_VACIO = 20.0;

// =====================================
// CALCULO DEL VOLUMEN
// =====================================

float volumenInclinado(float h) {

  h = constrain(h, 0.0f, ALTURA_INCLINADA);

  float a = (ANCHO_SUP - ANCHO_INF)
            / ALTURA_INCLINADA;

  float b = (LARGO_SUP - LARGO_INF)
            / ALTURA_INCLINADA;

  return (
      ANCHO_INF * LARGO_INF * h
      + (ANCHO_INF * b + LARGO_INF * a)
        * h * h / 2.0f
      + a * b * h * h * h / 3.0f
  );
}

float volumenTotal() {
  return volumenInclinado(ALTURA_INCLINADA)
      + ANCHO_SUP * LARGO_SUP * ALTURA_RECTA;
}

float calcularVolumen(float altura) {

  altura = constrain(altura, 0.0f, ALTURA_TOTAL);

  if (altura <= ALTURA_INCLINADA) {
    return volumenInclinado(altura);
  }

  return volumenInclinado(ALTURA_INCLINADA)
      + ANCHO_SUP * LARGO_SUP
      * (altura - ALTURA_INCLINADA);
}

// =====================================
// MEDIR DISTANCIA (mm)
// =====================================

float medirDistancia(int trig, int echo) {

  float lecturas[3];
  int validas = 0;

  for (int i = 0; i < 3; i++) {

    digitalWrite(trig, LOW);
    delayMicroseconds(5);

    digitalWrite(trig, HIGH);
    delayMicroseconds(10);
    digitalWrite(trig, LOW);

    unsigned long duracion =
        pulseIn(echo, HIGH, 30000UL);

    if (duracion > 0) {

      float distancia = duracion * 0.343f / 2.0f;

      if (distancia >= 20.0f &&
          distancia <= 4000.0f) {

        lecturas[validas++] = distancia;
      }
    }

    delay(70);
  }

  if (validas == 0) {
    return -1.0f;
  }

  // Ordenar las lecturas
  for (int i = 0; i < validas - 1; i++) {
    for (int j = i + 1; j < validas; j++) {
      if (lecturas[j] < lecturas[i]) {
        float aux = lecturas[i];
        lecturas[i] = lecturas[j];
        lecturas[j] = aux;
      }
    }
  }

  return lecturas[validas / 2];
}

// =====================================
// EVALUAR COMPARTIMIENTO
// =====================================

void evaluarCompartimiento(
    int numero,
    float distancia,
    float distanciaVacio
) {

  Serial.println();
  Serial.print("COMPARTIMIENTO ");
  Serial.println(numero);

  if (distancia < 0) {
    Serial.println("ERROR: SENSOR SIN LECTURA");
    return;
  }

  float altura = distanciaVacio - distancia;

  altura = constrain(
      altura, 0.0f, ALTURA_TOTAL
  );

  float volumen = calcularVolumen(altura);

  float porcentaje =
      (volumen / volumenTotal()) * 100.0f;

  Serial.print("Altura material: ");
  Serial.print(altura / 10.0f, 1);
  Serial.println(" cm");

  Serial.print("Llenado: ");
  Serial.print(porcentaje, 1);
  Serial.println(" %");

  Serial.print("Volumen: ");
  Serial.print(volumen / 1000000.0f, 3);
  Serial.println(" L");

  // ===================================
  // ALERTA DE MATERIAL BAJO
  // ===================================

  if (altura <= MARGEN_VACIO) {

    Serial.println("************************");

    Serial.print("ALERTA: COMPARTIMIENTO ");
    Serial.print(numero);
    Serial.println(" VACIO");

    Serial.println("RECARGAR MATERIAL");
    Serial.println("************************");

  } else {

    Serial.println("Estado: NIVEL NORMAL");
  }
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  pinMode(TRIG_1, OUTPUT);
  pinMode(ECHO_1, INPUT);

  pinMode(TRIG_2, OUTPUT);
  pinMode(ECHO_2, INPUT);

  digitalWrite(TRIG_1, LOW);
  digitalWrite(TRIG_2, LOW);

  Serial.println("SISTEMA DE CONTROL DE TOLVA");

  Serial.print("Capacidad por compartimiento: ");
  Serial.print(volumenTotal() / 1000000.0f, 3);
  Serial.println(" L");
}

// =====================================
// LOOP
// =====================================

void loop() {

  float distancia1 =
      medirDistancia(TRIG_1, ECHO_1);

  delay(150);

  float distancia2 =
      medirDistancia(TRIG_2, ECHO_2);

  Serial.println();
  Serial.println("===========================");
  Serial.println("ESTADO DE LA TOLVA");

  evaluarCompartimiento(
      1, distancia1, DISTANCIA_VACIO_1
  );

  evaluarCompartimiento(
      2, distancia2, DISTANCIA_VACIO_2
  );

  Serial.println("===========================");

  delay(1000);
}
