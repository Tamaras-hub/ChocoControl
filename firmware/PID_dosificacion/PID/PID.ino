
#include <Arduino.h>
#include <math.h>
#include <stdlib.h>

// ==========================================
// CHOCONTROL - SIMULACION PID
// ESP32-S3 N16R8
// Arduino IDE
// ==========================================

// PARAMETROS PID (SIN CAMBIOS)
float Kp = 0.018f;
float Ki = 0.0006f;
float Kd = 0.007f;

// PARAMETROS DE SIMULACION
const float FLUJO_MAXIMO = 25.0f;     // g/s
const float VELOCIDAD_MOTOR = 0.8f;   // recorrido/s
float MARGEN_CIERRE = 0.15f;         // ajustar en montaje real

// LIMITES DE DOSIFICACION
const float PESO_MINIMO = 1.0f;
const float PESO_MAXIMO = 36.0f;

// TIEMPOS
const unsigned long PERIODO_CONTROL = 50;
const unsigned long PERIODO_GRAFICA = 250;
const unsigned long TIEMPO_MAXIMO = 60000;

// VARIABLES DE DOSIFICACION
float pesoObjetivo = 0.0f;
float pesoActual = 0.0f;

float aperturaCompuerta = 0.0f;
float aperturaDeseada = 0.0f;

// VARIABLES PID
float integral = 0.0f;
float errorAnterior = 0.0f;
float salidaPID = 0.0f;

// MOTOR SIMULADO
int direccionMotor = 0;
int pwmMotor = 0;

// ESTADOS
bool dosificando = false;
bool graficar = false;

// TIEMPOS
unsigned long ultimoControl = 0;
unsigned long ultimaGrafica = 0;
unsigned long inicioDosificacion = 0;

// ENTRADA SERIAL
String entrada = "";

// ==========================================
// SETUP
// ==========================================
void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println("CHOCONTROL - PID SIMULADO");
  Serial.println("ESP32-S3 N16R8");
  Serial.println("-------------------------");
  Serial.println("Peso permitido: 1 a 36 g");
  Serial.println("Escribe un peso y presiona ENTER");
  Serial.println("Ejemplos: 5, 10, 15, 20, 25, 30, 36");
  Serial.println("Escribe STOP para cancelar");
  Serial.println("-------------------------");

  ultimoControl = millis();
}

// ==========================================
// LOOP
// ==========================================
void loop() {
  leerSerial();

  unsigned long ahora = millis();

  if (ahora - ultimoControl >= PERIODO_CONTROL) {
    float dt = (ahora - ultimoControl) / 1000.0f;
    ultimoControl = ahora;

    if (dosificando) {

      actualizarPID(dt);
      actualizarMotor(dt);
      simularPeso(dt);

      if (pesoActual >= pesoObjetivo - MARGEN_CIERRE &&
          aperturaCompuerta <= 0.005f) {
        finalizarDosificacion();
      }

      if (dosificando &&
          ahora - inicioDosificacion >= TIEMPO_MAXIMO) {
        cancelarDosificacion();
      }
    }
  }

  if (dosificando &&
      ahora - ultimaGrafica >= PERIODO_GRAFICA) {

    ultimaGrafica = ahora;
    mostrarDatos();
  }
}

// ==========================================
// ENTRADA DEL MONITOR SERIE
// ==========================================
void leerSerial() {
  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\n' || c == '\r') {
      entrada.trim();

      if (entrada.length() > 0) {
        procesarEntrada(entrada);
        entrada = "";
      }

    } else if (entrada.length() < 24) {
      entrada += c;
    }
  }
}

void procesarEntrada(String texto) {
  texto.trim();

  if (texto.equalsIgnoreCase("STOP")) {
    cancelarDosificacion();
    return;
  }

  // Validar numero
  for (unsigned int i = 0; i < texto.length(); i++) {
    char c = texto.charAt(i);

    if (!isDigit(c) && c != '.') {
      Serial.println("ERROR: introduce un numero.");
      return;
    }
  }

  float objetivo = texto.toFloat();

  if (objetivo < PESO_MINIMO ||
      objetivo > PESO_MAXIMO) {
    Serial.println("ERROR: rango de 1 a 36 g.");
    return;
  }

  iniciarDosificacion(objetivo);
}

// ==========================================
// INICIAR
// ==========================================
void iniciarDosificacion(float objetivo) {
  pesoObjetivo = objetivo;
  pesoActual = 0.0f;

  aperturaCompuerta = 0.0f;
  aperturaDeseada = 0.0f;

  integral = 0.0f;
  errorAnterior = 0.0f;
  salidaPID = 0.0f;

  direccionMotor = 0;
  pwmMotor = 0;

  ultimoControl = millis();
  ultimaGrafica = millis();
  inicioDosificacion = millis();

  dosificando = true;

  Serial.println();
  Serial.println("NUEVA DOSIFICACION");
  Serial.print("Objetivo: ");
  Serial.print(pesoObjetivo, 2);
  Serial.println(" g");
  Serial.println("Peso,Objetivo,Apertura,PWM,Error");
}

// ==========================================
// PID
// ==========================================
void actualizarPID(float dt) {
  if (dt <= 0.0f) return;

  float error = pesoObjetivo - pesoActual;

  integral += error * dt;
  integral = constrain(integral, 0.0f, 100.0f);

  float derivada =
      (error - errorAnterior) / dt;

  errorAnterior = error;

  salidaPID =
      Kp * error +
      Ki * integral +
      Kd * derivada;

  aperturaDeseada =
      constrain(salidaPID, 0.0f, 1.0f);

  // CIERRE ANTICIPADO
  if (pesoActual >=
      pesoObjetivo - MARGEN_CIERRE) {

    aperturaDeseada = 0.0f;
    integral = 0.0f;
  }
}

// ==========================================
// MOTOR DC SIMULADO
// ==========================================
void actualizarMotor(float dt) {
  float diferencia =
      aperturaDeseada - aperturaCompuerta;

  if (fabsf(diferencia) < 0.005f) {
    direccionMotor = 0;
    pwmMotor = 0;
    return;
  }

  direccionMotor = (diferencia > 0) ? 1 : -1;

  float magnitud =
      constrain(fabsf(diferencia), 0.0f, 1.0f);

  pwmMotor =
      35 + (int)(magnitud * 50.0f);

  float desplazamiento =
      direccionMotor *
      (pwmMotor / 100.0f) *
      VELOCIDAD_MOTOR * dt;

  aperturaCompuerta += desplazamiento;

  if (direccionMotor == 1 &&
      aperturaCompuerta > aperturaDeseada) {
    aperturaCompuerta = aperturaDeseada;
  }

  if (direccionMotor == -1 &&
      aperturaCompuerta < aperturaDeseada) {
    aperturaCompuerta = aperturaDeseada;
  }

  aperturaCompuerta =
      constrain(aperturaCompuerta, 0.0f, 1.0f);
}

// ==========================================
// SIMULACION HX711
// ==========================================
void simularPeso(float dt) {
  float flujo =
      FLUJO_MAXIMO * aperturaCompuerta;

  pesoActual += flujo * dt;
}

// ==========================================
// DATOS PARA SERIAL PLOTTER
// ==========================================
void mostrarDatos() {

  // Formato CSV para visualizar graficas
  Serial.print(pesoActual, 2);
  Serial.print(",");

  Serial.print(pesoObjetivo, 2);
  Serial.print(",");

  Serial.print(aperturaCompuerta * 100.0f, 2);
  Serial.print(",");

  Serial.print(pwmMotor);
  Serial.print(",");

  Serial.println(pesoObjetivo - pesoActual, 2);
}

// ==========================================
// FINALIZAR
// ==========================================
void finalizarDosificacion() {
  dosificando = false;

  direccionMotor = 0;
  pwmMotor = 0;

  float errorAbsoluto =
      fabsf(pesoObjetivo - pesoActual);

  float errorPorcentaje =
      (errorAbsoluto / pesoObjetivo) * 100.0f;

  float tiempo =
      (millis() - inicioDosificacion) / 1000.0f;

  Serial.println();
  Serial.println("DOSIFICACION FINALIZADA");

  Serial.print("Objetivo: ");
  Serial.print(pesoObjetivo, 2);
  Serial.println(" g");

  Serial.print("Peso final: ");
  Serial.print(pesoActual, 2);
  Serial.println(" g");

  Serial.print("Error absoluto: ");
  Serial.print(errorAbsoluto, 2);
  Serial.println(" g");

  Serial.print("Error porcentual: ");
  Serial.print(errorPorcentaje, 2);
  Serial.println(" %");

  Serial.print("Tiempo: ");
  Serial.print(tiempo, 2);
  Serial.println(" segundos");

  Serial.println();
  Serial.println("Introduce otro peso.");
}

// ==========================================
// CANCELAR
// ==========================================
void cancelarDosificacion() {
  dosificando = false;

  direccionMotor = 0;
  pwmMotor = 0;

  aperturaDeseada = 0.0f;

  Serial.println("SIMULACION CANCELADA");
}
