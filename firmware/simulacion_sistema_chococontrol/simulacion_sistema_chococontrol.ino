
#include <Arduino.h>

// =============================================
// CHOCOCONTROL - SIMULACION COMPLETA
// ESP32-S3 N16R8
// 6 MOTORES
// =============================================

// CONFIGURACION GENERAL

const float PESO_TOTAL = 36.0;
const int CANTIDAD_VASOS = 3;

// TIEMPOS (milisegundos)

const unsigned long T_DESCARGA_BASCULA = 2000;
const unsigned long T_MEZCLADO = 5000;
const unsigned long T_DESCARGA_VASO = 2000;
const unsigned long T_BANDA = 4000;

// VELOCIDADES SIMULADAS (g/s)

const float VELOCIDAD_AZUCAR = 18.0;
const float VELOCIDAD_CACAO = 15.0;

// MOTORES

enum Motor {
  MOTOR_AZUCAR = 1,
  MOTOR_CACAO,
  MOTOR_BASCULA,
  MOTOR_MEZCLADOR,
  MOTOR_VASO,
  MOTOR_BANDA
};

bool motores[7] = {false};

// ESTADOS

enum Estado {
  ESPERANDO_SELECCION,
  DOSIFICAR_AZUCAR,
  DOSIFICAR_CACAO,
  TRANSFERIR_MEZCLADOR,
  MEZCLANDO,
  DESCARGAR_VASO,
  TRANSPORTAR_VASO,
  FINALIZADO
};

Estado estadoActual = ESPERANDO_SELECCION;

// VARIABLES

float porcentajeCacao = 0;
float porcentajeAzucar = 0;

float pesoCacaoObjetivo = 0;
float pesoAzucarObjetivo = 0;

float pesoActual = 0;

int vasoActual = 1;

unsigned long tiempoEstado = 0;
unsigned long ultimaActualizacion = 0;
unsigned long ultimaImpresion = 0;

// =============================================
// CONTROL DE MOTORES
// =============================================

void controlarMotor(int numero, bool activar) {

  if (motores[numero] == activar) return;

  motores[numero] = activar;

  Serial.print("MOTOR ");
  Serial.print(numero);

  Serial.println(activar ? " ACTIVADO" : " DETENIDO");
}

// =============================================
// MENU DE SELECCION
// =============================================

void mostrarMenu() {

  Serial.println("\n================================");
  Serial.println("       CHOCOCONTROL");
  Serial.println("================================");

  Serial.println("Seleccione el porcentaje de cacao:");
  Serial.println("1. Chocolate 50% cacao");
  Serial.println("2. Chocolate 70% cacao");
  Serial.println("3. Chocolate 100% cacao");

  Serial.println("Ingrese 1, 2 o 3:");
}

// =============================================
// CAMBIAR ESTADO
// =============================================

void cambiarEstado(Estado nuevoEstado) {

  estadoActual = nuevoEstado;

  tiempoEstado = millis();
  ultimaActualizacion = millis();
  ultimaImpresion = millis();

  switch (estadoActual) {

    case DOSIFICAR_AZUCAR:

      if (pesoAzucarObjetivo > 0) {
        Serial.println("\n--- DOSIFICANDO AZUCAR ---");
        controlarMotor(MOTOR_AZUCAR, true);
      } else {
        cambiarEstado(DOSIFICAR_CACAO);
      }
      break;

    case DOSIFICAR_CACAO:

      Serial.println("\n--- DOSIFICANDO CACAO ---");
      controlarMotor(MOTOR_CACAO, true);
      break;

    case TRANSFERIR_MEZCLADOR:

      Serial.println("\n--- TRANSFERENCIA A MEZCLADOR ---");
      controlarMotor(MOTOR_BASCULA, true);
      break;

    case MEZCLANDO:

      Serial.println("\n--- INICIANDO MEZCLADO ---");
      controlarMotor(MOTOR_MEZCLADOR, true);
      break;

    case DESCARGAR_VASO:

      Serial.println("\n--- DESCARGANDO CHOCOLATE ---");
      controlarMotor(MOTOR_VASO, true);
      break;

    case TRANSPORTAR_VASO:

      Serial.println("\n--- TRANSPORTANDO VASO ---");
      controlarMotor(MOTOR_BANDA, true);
      break;

    case FINALIZADO:

      Serial.println("\n================================");
      Serial.println(" PRODUCCION FINALIZADA");
      Serial.println("================================");

      Serial.print("Vasos preparados: ");
      Serial.println(CANTIDAD_VASOS);

      Serial.println("Todos los motores detenidos.");
      Serial.println("\nIngrese una nueva seleccion para comenzar.");
      mostrarMenu();
      break;

    default:
      break;
  }
}

// =============================================
// LEER SELECCION DEL USUARIO
// =============================================


void leerSeleccion() {

  if (estadoActual != ESPERANDO_SELECCION) {
    return;
  }

  if (Serial.available()) {

    char seleccion = Serial.read();

    if (seleccion == '1' ||
        seleccion == '2' ||
        seleccion == '3') {

      if (seleccion == '1') porcentajeCacao = 50;
      if (seleccion == '2') porcentajeCacao = 70;
      if (seleccion == '3') porcentajeCacao = 100;

      porcentajeAzucar = 100 - porcentajeCacao;

      pesoCacaoObjetivo =
          PESO_TOTAL * porcentajeCacao / 100.0;

      pesoAzucarObjetivo =
          PESO_TOTAL * porcentajeAzucar / 100.0;

      pesoActual = 0;

      Serial.println("\n--- NUEVA CONFIGURACION ---");

      Serial.print("Porcentaje cacao: ");
      Serial.print(porcentajeCacao);
      Serial.println("%");

      Serial.print("Porcentaje azucar: ");
      Serial.print(porcentajeAzucar);
      Serial.println("%");

      Serial.print("Cacao: ");
      Serial.print(pesoCacaoObjetivo);
      Serial.println(" g");

      Serial.print("Azucar: ");
      Serial.print(pesoAzucarObjetivo);
      Serial.println(" g");

      Serial.println("Peso total: 36 g");

      cambiarEstado(DOSIFICAR_AZUCAR);

    } else if (seleccion != '\n' &&
               seleccion != '\r') {

      Serial.println("Seleccione 1, 2 o 3.");
    }
  }
}

// =============================================
// MOSTRAR PESO
// =============================================

void mostrarPeso() {

  if (millis() - ultimaImpresion >= 500) {

    ultimaImpresion = millis();

    Serial.print("Peso medido: ");
    Serial.print(pesoActual, 2);
    Serial.print(" / ");
    Serial.print(PESO_TOTAL);
    Serial.println(" g");
  }
}

// =============================================
// CONFIGURACION INICIAL
// =============================================

void setup() {

  Serial.begin(115200);
  delay(1000);

  mostrarMenu();
}

// =============================================
// CICLO PRINCIPAL
// =============================================

void loop() {

  unsigned long ahora = millis();

  leerSeleccion();

  switch (estadoActual) {

    // DOSIFICAR AZUCAR

    case DOSIFICAR_AZUCAR: {

      float dt = (ahora - ultimaActualizacion) / 1000.0;
      ultimaActualizacion = ahora;

      pesoActual += VELOCIDAD_AZUCAR * dt;

      if (pesoActual >= pesoAzucarObjetivo) {

        pesoActual = pesoAzucarObjetivo;

        controlarMotor(MOTOR_AZUCAR, false);

        Serial.println("Azucar dosificada correctamente.");

        cambiarEstado(DOSIFICAR_CACAO);

      } else {
        mostrarPeso();
      }

      break;
    }

    // DOSIFICAR CACAO

    case DOSIFICAR_CACAO: {

      float dt = (ahora - ultimaActualizacion) / 1000.0;
      ultimaActualizacion = ahora;

      pesoActual += VELOCIDAD_CACAO * dt;

      float pesoObjetivo =
          pesoAzucarObjetivo + pesoCacaoObjetivo;

      if (pesoActual >= pesoObjetivo) {

        pesoActual = pesoObjetivo;

        controlarMotor(MOTOR_CACAO, false);

        Serial.println("Cacao dosificado correctamente.");

        Serial.print("PESO TOTAL: ");
        Serial.print(pesoActual);
        Serial.println(" g");

        cambiarEstado(TRANSFERIR_MEZCLADOR);

      } else {
        mostrarPeso();
      }

      break;
    }

    // TRANSFERENCIA A MEZCLADOR

    case TRANSFERIR_MEZCLADOR:

      if (ahora - tiempoEstado >= T_DESCARGA_BASCULA) {

        controlarMotor(MOTOR_BASCULA, false);

        Serial.println("Ingredientes transferidos.");

        cambiarEstado(MEZCLANDO);
      }

      break;

    // MEZCLADO

    case MEZCLANDO:

      if (ahora - tiempoEstado >= T_MEZCLADO) {

        controlarMotor(MOTOR_MEZCLADOR, false);

        Serial.println("Mezclado terminado.");

        cambiarEstado(DESCARGAR_VASO);
      }

      break;

    // DESCARGAR AL VASO

    case DESCARGAR_VASO:

      if (ahora - tiempoEstado >= T_DESCARGA_VASO) {

        controlarMotor(MOTOR_VASO, false);

        Serial.println("Chocolate descargado.");

        cambiarEstado(TRANSPORTAR_VASO);
      }

      break;

    // BANDA TRANSPORTADORA

    case TRANSPORTAR_VASO:

      if (ahora - tiempoEstado >= T_BANDA) {

        controlarMotor(MOTOR_BANDA, false);

        Serial.println("Vaso transportado.");

        Serial.print("Vaso terminado: ");
        Serial.print(vasoActual);
        Serial.print(" de ");
        Serial.println(CANTIDAD_VASOS);

        if (vasoActual < CANTIDAD_VASOS) {

          vasoActual++;
          

          Serial.println("\n================================");
          Serial.println("   CONFIGURAR SIGUIENTE VASO");
          Serial.println("================================");

          cambiarEstado(ESPERANDO_SELECCION);
          mostrarMenu();

        } else {

          cambiarEstado(FINALIZADO);
        }
      }

      break;

    default:
      break;
  }
}
