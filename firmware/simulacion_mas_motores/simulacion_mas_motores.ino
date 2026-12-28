
#include <Arduino.h>

// =================================================
// CHOCOCONTROL
// ESP32-S3 N16R8
// 6 MOTORES DC - 3 TB6612FNG
// =================================================

// ---------------- CONFIGURACION ----------------

const float PESO_TOTAL = 36.0;

const int CANTIDAD_VASOS = 3;

// Velocidad PWM solicitada: 0-255
const int VELOCIDAD_PWM = 60;

// Tiempos provisionales de movimiento de compuertas
const unsigned long T_APERTURA = 500;
const unsigned long T_CIERRE = 500;

// Tiempos de proceso
const unsigned long T_TRANSFERENCIA = 2000;
const unsigned long T_MEZCLADO = 5000;
const unsigned long T_DESCARGA = 2000;
const unsigned long T_BANDA = 4000;

// Velocidad de pesaje SIMULADO (g/s)
const float VELOCIDAD_AZUCAR = 18.0;
const float VELOCIDAD_CACAO = 15.0;

// ---------------- PINES DE MOTORES ----------------

// Motor 1: Compuerta azucar
#define M1_IN1 41
#define M1_IN2 42
#define M1_PWM 47

// Motor 2: Compuerta cacao
#define M2_IN1 1
#define M2_IN2 2
#define M2_PWM 38

// Motor 3: Compuerta bascula
#define M3_IN1 17
#define M3_IN2 18
#define M3_PWM 10

// Motor 4: Compuerta mezclador hacia vaso
#define M4_IN1 39
#define M4_IN2 40
#define M4_PWM 11

// Motor 5: Banda transportadora
#define M5_IN1 12
#define M5_IN2 13
#define M5_PWM 21

// Motor 6: Mezclador
#define M6_IN1 9
#define M6_IN2 14
#define M6_PWM 20

// ---------------- ESTRUCTURA DE MOTORES ----------------

struct MotorDC {
  int IN1;
  int IN2;
  int PWM;
};

MotorDC motor[7] = {
  {0, 0, 0},
  {M1_IN1, M1_IN2, M1_PWM},
  {M2_IN1, M2_IN2, M2_PWM},
  {M3_IN1, M3_IN2, M3_PWM},
  {M4_IN1, M4_IN2, M4_PWM},
  {M5_IN1, M5_IN2, M5_PWM},
  {M6_IN1, M6_IN2, M6_PWM}
};

// ---------------- VARIABLES DEL PROCESO ----------------

enum Estado {

  ESPERANDO_SELECCION,

  ABRIR_AZUCAR,
  DOSIFICAR_AZUCAR,
  CERRAR_AZUCAR,

  ABRIR_CACAO,
  DOSIFICAR_CACAO,
  CERRAR_CACAO,

  ABRIR_BASCULA,
  TRANSFERIR_MEZCLADOR,
  CERRAR_BASCULA,

  MEZCLANDO,

  ABRIR_DESCARGA,
  DESCARGAR_VASO,
  CERRAR_DESCARGA,

  TRANSPORTAR_VASO,

  FINALIZADO
};

Estado estadoActual = ESPERANDO_SELECCION;

// ---------------- VARIABLES DE PESO ----------------

float porcentajeCacao = 0;
float porcentajeAzucar = 0;

float pesoCacaoObjetivo = 0;
float pesoAzucarObjetivo = 0;

float pesoActual = 0;

int vasoActual = 1;

// ---------------- VARIABLES DE TIEMPO ----------------

unsigned long tiempoEstado = 0;
unsigned long ultimaActualizacion = 0;
unsigned long ultimaImpresion = 0;

// =================================================
// CONTROL DE MOTORES
// =================================================

// Direccion:
//  1 = abrir / giro adelante
// -1 = cerrar / giro inverso
//  0 = detener

void controlarMotor(int numero, int direccion) {

  if (direccion == 0) {

    analogWrite(motor[numero].PWM, 0);

    digitalWrite(motor[numero].IN1, LOW);
    digitalWrite(motor[numero].IN2, LOW);

    Serial.print("Motor ");
    Serial.print(numero);
    Serial.println(" DETENIDO");

    return;
  }

  if (direccion == 1) {

    digitalWrite(motor[numero].IN1, HIGH);
    digitalWrite(motor[numero].IN2, LOW);

  } else {

    digitalWrite(motor[numero].IN1, LOW);
    digitalWrite(motor[numero].IN2, HIGH);
  }

  analogWrite(motor[numero].PWM, VELOCIDAD_PWM);

  Serial.print("Motor ");
  Serial.print(numero);

  Serial.print(" ACTIVADO - PWM: ");
  Serial.println(VELOCIDAD_PWM);
}

// =================================================
// DETENER TODOS LOS MOTORES
// =================================================

void detenerTodos() {

  for (int i = 1; i <= 6; i++) {
    controlarMotor(i, 0);
  }
}

// =================================================
// MOSTRAR MENU
// =================================================

void mostrarMenu() {

  Serial.println("\n================================");
  Serial.println("         CHOCOCONTROL");
  Serial.println("================================");

  Serial.println("Seleccione el porcentaje de cacao:");

  Serial.println("1. Chocolate 50%");
  Serial.println("2. Chocolate 70%");
  Serial.println("3. Chocolate 100%");

  Serial.println("Ingrese 1, 2 o 3:");
}

// =================================================
// CAMBIO DE ESTADO
// =================================================

void cambiarEstado(Estado nuevoEstado) {

  estadoActual = nuevoEstado;

  tiempoEstado = millis();
  ultimaActualizacion = millis();
  ultimaImpresion = millis();

  Serial.println("\n--------------------------------");

  switch (estadoActual) {

    case ABRIR_AZUCAR:

      Serial.println("ABRIENDO COMPUERTA DE AZUCAR");
      controlarMotor(1, 1);
      break;

    case DOSIFICAR_AZUCAR:

      Serial.println("DOSIFICANDO AZUCAR");
      break;

    case CERRAR_AZUCAR:

      Serial.println("CERRANDO COMPUERTA DE AZUCAR");
      controlarMotor(1, -1);
      break;

    case ABRIR_CACAO:

      Serial.println("ABRIENDO COMPUERTA DE CACAO");
      controlarMotor(2, 1);
      break;

    case DOSIFICAR_CACAO:

      Serial.println("DOSIFICANDO CACAO");
      break;

    case CERRAR_CACAO:

      Serial.println("CERRANDO COMPUERTA DE CACAO");
      controlarMotor(2, -1);
      break;

    case ABRIR_BASCULA:

      Serial.println("ABRIENDO COMPUERTA DE BASCULA");
      controlarMotor(3, 1);
      break;

    case TRANSFERIR_MEZCLADOR:

      Serial.println("TRANSFIRIENDO INGREDIENTES");
      break;

    case CERRAR_BASCULA:

      Serial.println("CERRANDO COMPUERTA DE BASCULA");
      controlarMotor(3, -1);
      break;

    case MEZCLANDO:

      Serial.println("MEZCLANDO CACAO Y AZUCAR");
      controlarMotor(6, 1);
      break;

    case ABRIR_DESCARGA:

      Serial.println("ABRIENDO COMPUERTA DEL MEZCLADOR");
      controlarMotor(4, 1);
      break;

    case DESCARGAR_VASO:

      Serial.println("DESCARGANDO CHOCOLATE AL VASO");
      break;

    case CERRAR_DESCARGA:

      Serial.println("CERRANDO COMPUERTA DE DESCARGA");
      controlarMotor(4, -1);
      break;

    case TRANSPORTAR_VASO:

      Serial.println("ACTIVANDO BANDA TRANSPORTADORA");
      controlarMotor(5, 1);
      break;

    case FINALIZADO:

      detenerTodos();

      Serial.println("\nPRODUCCION FINALIZADA");

      Serial.print("Total de vasos: ");
      Serial.println(CANTIDAD_VASOS);

      break;

    default:
      break;
  }
}

// =================================================
// CONFIGURACION DEL PORCENTAJE
// =================================================

void leerSeleccion() {

  if (estadoActual != ESPERANDO_SELECCION) {
    return;
  }

  if (!Serial.available()) {
    return;
  }

  char seleccion = Serial.read();

  if (seleccion == '\n' || seleccion == '\r') {
    return;
  }

  if (seleccion == '1') {
    porcentajeCacao = 50;
  }

  else if (seleccion == '2') {
    porcentajeCacao = 70;
  }

  else if (seleccion == '3') {
    porcentajeCacao = 100;
  }

  else {

    Serial.println("Opcion incorrecta. Ingrese 1, 2 o 3.");
    return;
  }

  porcentajeAzucar = 100 - porcentajeCacao;

  pesoCacaoObjetivo =
      PESO_TOTAL * porcentajeCacao / 100.0;

  pesoAzucarObjetivo =
      PESO_TOTAL * porcentajeAzucar / 100.0;

  pesoActual = 0;

  Serial.println("\nCONFIGURACION DEL VASO:");

  Serial.print("Cacao: ");
  Serial.print(pesoCacaoObjetivo);
  Serial.println(" g");

  Serial.print("Azucar: ");
  Serial.print(pesoAzucarObjetivo);
  Serial.println(" g");

  Serial.print("Peso total: ");
  Serial.println(PESO_TOTAL);

  Serial.print("Vaso: ");
  Serial.print(vasoActual);
  Serial.print(" de ");
  Serial.println(CANTIDAD_VASOS);

  // Si no hay azucar, se omite M1
  if (pesoAzucarObjetivo > 0) {
    cambiarEstado(ABRIR_AZUCAR);
  } else {
    cambiarEstado(ABRIR_CACAO);
  }
}

// =================================================
// MOSTRAR PESO SIMULADO
// =================================================

void mostrarPeso() {

  if (millis() - ultimaImpresion >= 500) {

    ultimaImpresion = millis();

    Serial.print("Peso: ");
    Serial.print(pesoActual, 2);
    Serial.print(" / ");
    Serial.print(PESO_TOTAL);
    Serial.println(" g");
  }
}

// =================================================
// CONFIGURACION INICIAL
// =================================================

void setup() {

  Serial.begin(115200);

  delay(1000);

  // Configurar los 18 pines de los motores

  for (int i = 1; i <= 6; i++) {

    pinMode(motor[i].IN1, OUTPUT);
    pinMode(motor[i].IN2, OUTPUT);
    pinMode(motor[i].PWM, OUTPUT);
  }

  detenerTodos();

  Serial.println("\nCHOCONTROL INICIADO");

  Serial.println("Seis motores configurados.");
  Serial.println("Velocidad PWM: 40");

  mostrarMenu();
}

// =================================================
// CICLO PRINCIPAL
// =================================================

void loop() {

  unsigned long ahora = millis();

  leerSeleccion();

  switch (estadoActual) {

    // ---------------------------------------------
    // ABRIR AZUCAR
    // ---------------------------------------------

    case ABRIR_AZUCAR:

      if (ahora - tiempoEstado >= T_APERTURA) {

        controlarMotor(1, 0);

        cambiarEstado(DOSIFICAR_AZUCAR);
      }

      break;

    // ---------------------------------------------
    // DOSIFICAR AZUCAR
    // ---------------------------------------------

    case DOSIFICAR_AZUCAR: {

      float dt =
          (ahora - ultimaActualizacion) / 1000.0;

      ultimaActualizacion = ahora;

      pesoActual += VELOCIDAD_AZUCAR * dt;

      if (pesoActual >= pesoAzucarObjetivo) {

        pesoActual = pesoAzucarObjetivo;

        cambiarEstado(CERRAR_AZUCAR);

      } else {

        mostrarPeso();
      }

      break;
    }

    // ---------------------------------------------
    // CERRAR AZUCAR
    // ---------------------------------------------

    case CERRAR_AZUCAR:

      if (ahora - tiempoEstado >= T_CIERRE) {

        controlarMotor(1, 0);

        cambiarEstado(ABRIR_CACAO);
      }

      break;

    // ---------------------------------------------
    // ABRIR CACAO
    // ---------------------------------------------

    case ABRIR_CACAO:

      if (ahora - tiempoEstado >= T_APERTURA) {

        controlarMotor(2, 0);

        cambiarEstado(DOSIFICAR_CACAO);
      }

      break;

    // ---------------------------------------------
    // DOSIFICAR CACAO
    // ---------------------------------------------

    case DOSIFICAR_CACAO: {

      float dt =
          (ahora - ultimaActualizacion) / 1000.0;

      ultimaActualizacion = ahora;

      pesoActual += VELOCIDAD_CACAO * dt;

      if (pesoActual >= PESO_TOTAL) {

        pesoActual = PESO_TOTAL;

        Serial.println("PESO OBJETIVO ALCANZADO");

        cambiarEstado(CERRAR_CACAO);

      } else {

        mostrarPeso();
      }

      break;
    }

    // ---------------------------------------------
    // CERRAR CACAO
    // ---------------------------------------------

    case CERRAR_CACAO:

      if (ahora - tiempoEstado >= T_CIERRE) {

        controlarMotor(2, 0);

        cambiarEstado(ABRIR_BASCULA);
      }

      break;

    // ---------------------------------------------
    // ABRIR BASCULA
    // ---------------------------------------------

    case ABRIR_BASCULA:

      if (ahora - tiempoEstado >= T_APERTURA) {

        controlarMotor(3, 0);

        cambiarEstado(TRANSFERIR_MEZCLADOR);
      }

      break;

    // ---------------------------------------------
    // TRANSFERENCIA A MEZCLADOR
    // ---------------------------------------------

    case TRANSFERIR_MEZCLADOR:

      if (ahora - tiempoEstado >= T_TRANSFERENCIA) {

        cambiarEstado(CERRAR_BASCULA);
      }

      break;

    // ---------------------------------------------
    // CERRAR BASCULA
    // ---------------------------------------------

    case CERRAR_BASCULA:

      if (ahora - tiempoEstado >= T_CIERRE) {

        controlarMotor(3, 0);

        cambiarEstado(MEZCLANDO);
      }

      break;

    // ---------------------------------------------
    // MEZCLAR
    // ---------------------------------------------

    case MEZCLANDO:

      if (ahora - tiempoEstado >= T_MEZCLADO) {

        controlarMotor(6, 0);

        Serial.println("MEZCLADO TERMINADO");

        cambiarEstado(ABRIR_DESCARGA);
      }

      break;

    // ---------------------------------------------
    // ABRIR COMPUERTA DE DESCARGA
    // ---------------------------------------------

    case ABRIR_DESCARGA:

      if (ahora - tiempoEstado >= T_APERTURA) {

        controlarMotor(4, 0);

        cambiarEstado(DESCARGAR_VASO);
      }

      break;

    // ---------------------------------------------
    // DESCARGAR AL VASO
    // ---------------------------------------------

    case DESCARGAR_VASO:

      if (ahora - tiempoEstado >= T_DESCARGA) {

        cambiarEstado(CERRAR_DESCARGA);
      }

      break;

    // ---------------------------------------------
    // CERRAR COMPUERTA DE DESCARGA
    // ---------------------------------------------

    case CERRAR_DESCARGA:

      if (ahora - tiempoEstado >= T_CIERRE) {

        controlarMotor(4, 0);

        cambiarEstado(TRANSPORTAR_VASO);
      }

      break;

    // ---------------------------------------------
    // BANDA TRANSPORTADORA
    // ---------------------------------------------

    case TRANSPORTAR_VASO:

      if (ahora - tiempoEstado >= T_BANDA) {

        controlarMotor(5, 0);

        Serial.println("VASO TRANSPORTADO");

        if (vasoActual < CANTIDAD_VASOS) {

          vasoActual++;

          Serial.println("\nSIGUIENTE VASO");

          cambiarEstado(ESPERANDO_SELECCION);

          mostrarMenu();

        } else {

          cambiarEstado(FINALIZADO);
        }
      }

      break;

    // ---------------------------------------------
    // ESPERAR
    // ---------------------------------------------

    case ESPERANDO_SELECCION:

      break;

    case FINALIZADO:

      break;
  }
}
