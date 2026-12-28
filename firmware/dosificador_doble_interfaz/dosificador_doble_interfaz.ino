
#include <Arduino.h>
#include <HX711.h>
#include <math.h>
#include <ArduinoJson.h>

// ==========================================
// PINES ESP32-S3
// ==========================================

#define SERVO1 4
#define SERVO2 10
#define SERVO3 6
#define SERVO4 7

#define FRECUENCIA 50
#define RESOLUCION 14

#define HX_DOUT 8
#define HX_SCK 9

// Banda: controlador de motor con IN1 e IN2 (ej. puente H)
#define MOTOR_IN1 41
#define MOTOR_IN2 42
#define SENSOR_IR 15
const int IR_DETECTADO = LOW; // Cambiar a HIGH si el modulo funciona al reves
const unsigned long FILTRO_IR_MS = 80;
const unsigned long ESPERA_SALIDA_MS = 300;

// ==========================================
// POSICIONES ORIGINALES
// ==========================================

const int S1_CERRADO = 0;
const int S1_ABIERTO = 180;

const int S2_CERRADO = 170;
const int S2_ABIERTO = 60;

const int S3_REPOSO = 0;

const int S4_CERRADO = 175;
const int S4_ABIERTO = 95;

// ==========================================
// CONFIGURACION DE MEZCLADO
// ==========================================

// El servo 3 permanece quieto durante cacao y azucar.

// Mezcla final y durante descarga
const int PASO_MEZCLA_FINAL = 9;
const unsigned long PAUSA_MEZCLA_FINAL_MS = 15;

// Ciclos de mezclado
const int CICLOS_MEZCLA_FINAL = 4;
const int CICLOS_MEZCLA_DESCARGA = 2;

// Tiempos adicionales
const unsigned long ESPERA_DESCARGA_INICIAL_MS = 500;
const unsigned long ESPERA_DESCARGA_FINAL_MS = 1000;

// ==========================================
// BALANZA HX711
// ==========================================

const float FACTOR_CALIBRACION = -1077.6f;

const float PESO_TOTAL_G = 40.0f;

// Anticipaciones independientes para cada receta (gramos)
const float ANTICIPACION_CACAO_50_G  = 16.0f;
const float ANTICIPACION_AZUCAR_50_G = 14.0f;
const float ANTICIPACION_CACAO_70_G  = 19.0f;
const float ANTICIPACION_AZUCAR_70_G = 6.0f;
const float ANTICIPACION_CACAO_100_G = 12.0f;
// En 100% no se dosifica azucar.

float anticipacionCacaoActualG = 0.0f;
float anticipacionAzucarActualG = 0.0f;

const unsigned long MAX_DOSIFICACION_MS = 45000UL;
const unsigned long MAX_SIN_DATOS_MS = 2500UL;
const unsigned long INTERVALO_MEDICION_MS = 105UL;

const float MAX_PESO_INICIAL_G = 2.0f;

HX711 balanza;

bool taraHecha = false;

bool vasoPosicionado = false;
bool bandaEnMarcha = false;
bool esperandoSalida = false;
unsigned long instanteSalida = 0;
bool lecturaIRAnterior = false;
bool lecturaIREstable = false;
unsigned long cambioIR = 0;

float pesoGramos = 0.0f;
float objetivoCacao = 0.0f;

unsigned long inicioFase = 0;
unsigned long ultimaMedicion = 0;
unsigned long ultimaLecturaValida = 0;

// ==========================================
// ESTADOS
// ==========================================

enum Estado {
  LISTO,
  CACAO,
  AZUCAR,
  MEZCLANDO_DESCARGANDO,
  ALARMA
};

Estado estado = LISTO;


// Comunicacion USB Serial JSON sin WiFi y sin sensores ultrasonicos.
String ordenPendiente = "";
int porcentajePendiente = 0;
bool mezclaActiva = false;
bool descargaAbierta = false;
int pasoActual = 0;
int recetaActual = 0;
String ultimoError = "";
unsigned long ultimaTelemetria = 0;
void atenderRed() { /* Sin red: USB Serial */ }
void pausaRed(unsigned long ms) {delay(ms);}
void emitirEstado() {
  JsonDocument d;
  // Sin sensores ultrasonicos en este firmware: valores desconocidos, no inventados.
  d["peso"] = isfinite(pesoGramos) ? pesoGramos : 0.0f;
  d["limite"] = vasoPosicionado;
  d["ocupado"] = (estado==CACAO || estado==AZUCAR || estado==MEZCLANDO_DESCARGANDO);
  d["paso"] = pasoActual;
  if (recetaActual) d["seleccion"] = recetaActual;
  else d["seleccion"] = nullptr;
  d["tara"] = taraHecha;
  d["alarma"] = estado==ALARMA;
  if (ultimoError.length()) d["mensaje"] = ultimoError;
  JsonObject objetivo = d["objetivo"].to<JsonObject>();
  objetivo["cacao"] = objetivoCacao;
  objetivo["azucar"] = PESO_TOTAL_G-objetivoCacao;
  JsonObject motores = d["motores"].to<JsonObject>();
  motores["banda"] = bandaEnMarcha;
  motores["cacao"] = estado==CACAO;
  motores["azucar"] = estado==AZUCAR;
  motores["mezcla"] = mezclaActiva;
  motores["compuerta"] = descargaAbierta;
  String payload; serializeJson(d,payload);
  Serial.print("@STATUS:"); Serial.println(payload);
}
// Comandos JSON de la pagina: una linea comienza con @CMD:.
void recibirComandoUsb(const String &linea){
  if (!linea.startsWith("@CMD:")) return;
  JsonDocument d;
  if(deserializeJson(d,linea.substring(5)))return;
  String cmd=d["cmd"] | "";
  if(cmd=="dosificar"){
    int p=d["porcentaje"] | 0;
    if(p==50||p==70||p==100){porcentajePendiente=p;ordenPendiente="dosificar";}
  }else if(cmd=="tara"||cmd=="rearmar"||cmd=="detener")ordenPendiente=cmd;
  // El peso se mantiene en 40 g.
}
void comando(char c); // Declaracion adelantada para procesarUsb
String lineaUsb="";
// Un solo firmware sirve para Arduino Monitor Serial y para la web.
// Monitor: t,s,5,7,1,x,r con o sin fin de linea.
// Web: @CMD:{"cmd":"tara"} seguido de salto de linea.
void procesarUsb(){
 while(Serial.available()){
   char c=(char)Serial.read();
   if(c=='\n'||c=='\r'){
      if(lineaUsb.startsWith("@CMD:")) recibirComandoUsb(lineaUsb);
      else if(lineaUsb.length()==1) comando(lineaUsb[0]);
      lineaUsb="";
   }else if(lineaUsb.isEmpty() &&
            (c=='t'||c=='T'||c=='s'||c=='S'||c=='5'||c=='7'||c=='1'||
             c=='x'||c=='X'||c=='r'||c=='R'||c=='?')){
      // El monitor puede estar configurado como "Sin ajuste de linea".
      // Procesar al instante, sin esperar Enter o newline.
      comando(c);
   }else if(lineaUsb.length()<220){
      lineaUsb+=c;
   }else{
      lineaUsb="";
      Serial.println("Comando demasiado largo; descartado.");
   }
 }
}

void iniciar(int porcentaje);
void comando(char c);
void ejecutarOrdenPendiente() {
  if(!ordenPendiente.length())return;
  String o=ordenPendiente; ordenPendiente="";
  if(o=="dosificar") iniciar(porcentajePendiente);
  else if(o=="tara") comando('t');
  else if(o=="rearmar") comando('r');
  else if(o=="detener") comando('x');
  emitirEstado();
}

void motorBanda(bool avanzar) {
  bandaEnMarcha = avanzar;
  digitalWrite(MOTOR_IN1, avanzar ? HIGH : LOW);
  digitalWrite(MOTOR_IN2, LOW);
}

void actualizarBanda() {
  bool lectura = (digitalRead(SENSOR_IR) == IR_DETECTADO);
  unsigned long ahora = millis();
  if (lectura != lecturaIRAnterior) {
    lecturaIRAnterior = lectura;
    cambioIR = ahora;
  }
  if (ahora - cambioIR >= FILTRO_IR_MS) lecturaIREstable = lectura;

  if (estado == ALARMA) {
    if (bandaEnMarcha) motorBanda(false);
    return;
  }

  if (esperandoSalida) {
    // No admitir un segundo vaso hasta que el primero abandone el sensor.
    if (!lecturaIREstable && ahora - instanteSalida >= ESPERA_SALIDA_MS) {
      esperandoSalida = false;
      pasoActual=0; recetaActual=0; objetivoCacao=0;
      vasoPosicionado = false;
      Serial.println("Vaso salio del sensor. Esperando siguiente vaso.");
    }
    return;
  }

  if (estado == LISTO && !vasoPosicionado && lecturaIREstable) {
    motorBanda(false);
    vasoPosicionado = true;
    pasoActual=0; emitirEstado();
    Serial.println("VASO DETECTADO: banda detenida. Haga tara y elija receta.");
  }
}




// ==========================================
// PWM SERVOS
// ==========================================

uint32_t calcularDuty(int grados) {

  grados = constrain(grados, 0, 180);

  int pulso = map(grados, 0, 180, 600, 2400);

  return (uint32_t)(
    (pulso * 16383.0f) / 20000.0f
  );
}

void moverServo(int pin, int angulo) {

  ledcWrite(pin, calcularDuty(angulo));

}

// ==========================================
// CERRAR COMPUERTAS
// ==========================================

void cerrarCompuertas() {

  moverServo(SERVO1, S1_CERRADO);
  moverServo(SERVO2, S2_CERRADO);
  moverServo(SERVO4, S4_CERRADO);

}

// ==========================================
// MOVIMIENTO SUAVE
// ==========================================

void moverSuave(
  int pin,
  int desde,
  int hasta,
  int paso = 3
) {

  int incremento = (hasta >= desde) ? paso : -paso;

  for (
    int angulo = desde;
    incremento > 0 ? angulo <= hasta : angulo >= hasta;
    angulo += incremento
  ) {

    moverServo(pin, angulo);
    pausaRed(15);

  }

  moverServo(pin, hasta);
}

// ==========================================
// ALARMA
// ==========================================

void alarma(const char *motivo) {
  ultimoError = motivo;
  mezclaActiva=false; descargaAbierta=false;

  // Cerrar compuertas
  moverServo(SERVO1, S1_CERRADO);
  moverServo(SERVO2, S2_CERRADO);
  moverServo(SERVO4, S4_CERRADO);

  // Regresar mezclador a reposo solo en caso de alarma
  moverServo(SERVO3, S3_REPOSO);

  estado = ALARMA;
  motorBanda(false);
  taraHecha = false;

  Serial.println("==========================");
  Serial.println("ALARMA DEL DOSIFICADOR");
  Serial.println(motivo);
  Serial.println("COMPUERTAS CERRADAS");
  Serial.println("DOSIFICACION DETENIDA");
  Serial.println("==========================");

  Serial.println("Escriba r para rearmar.");
  Serial.println("Luego escriba t para tara.");
}

// ==========================================
// LEER PESO
// ==========================================

bool leerPeso(int muestras = 1) {

  if (!balanza.wait_ready_timeout(900)) {
    return false;
  }

  pesoGramos = balanza.get_units(muestras);

  return (
    isfinite(pesoGramos) &&
    pesoGramos >= -5.0f &&
    pesoGramos < 950.0f
  );
}

// ==========================================
// CICLOS COMPLETOS SERVO 3
// 0 -> 180 -> 0
// ==========================================

void ejecutarCiclosMezclador(
  int cantidadCiclos,
  const char *descripcion
) {

  Serial.println(descripcion);

  for (int ciclo = 0;
       ciclo < cantidadCiclos;
       ciclo++) {

    // Recorrido 0 a 180
    for (
      int grados = 0;
      grados <= 180;
      grados += PASO_MEZCLA_FINAL
    ) {

      moverServo(SERVO3, grados);
      pausaRed(PAUSA_MEZCLA_FINAL_MS);
    }

    moverServo(SERVO3, 180);

    // Recorrido 180 a 0
    for (
      int grados = 180;
      grados >= 0;
      grados -= PASO_MEZCLA_FINAL
    ) {

      moverServo(SERVO3, grados);
      pausaRed(PAUSA_MEZCLA_FINAL_MS);
    }

    moverServo(SERVO3, 0);

    Serial.printf(
      "Ciclo %d de %d completado\n",
      ciclo + 1,
      cantidadCiclos
    );
  }
}

// ==========================================
// MEZCLA FINAL Y DESCARGA
// ==========================================

void finalizarMezcla() {

  estado = MEZCLANDO_DESCARGANDO;
  pasoActual = 2;
  mezclaActiva=true;

  // Cerrar compuertas de ingredientes
  moverServo(SERVO1, S1_CERRADO);
  moverServo(SERVO2, S2_CERRADO);

  pausaRed(500);

  if (leerPeso(3)) {

    Serial.print("Peso antes de mezclar: ");
    Serial.print(pesoGramos, 2);
    Serial.println(" g");
  }

  // ======================================
  // ETAPA 1: MEZCLADO FINAL
  // SERVO 4 CERRADO
  // ======================================

  ejecutarCiclosMezclador(
    CICLOS_MEZCLA_FINAL,
    "MEZCLA FINAL: 4 CICLOS, PASOS DE 9 GRADOS"
  );

  pausaRed(1500);

  // ======================================
  // ETAPA 2: ABRIR DESCARGA
  // ======================================

  Serial.println("ABRIENDO SERVO 4...");
  pasoActual=3; descargaAbierta=true;

  moverSuave(
    SERVO4,
    S4_CERRADO,
    S4_ABIERTO,
    4
  );

  pausaRed(ESPERA_DESCARGA_INICIAL_MS);

  // ======================================
  // ETAPA 3: MEZCLADO DURANTE DESCARGA
  // SERVO 4 ABIERTO
  // ======================================

  ejecutarCiclosMezclador(
    CICLOS_MEZCLA_DESCARGA,
    "DESCARGANDO: 2 CICLOS, PASOS DE 9 GRADOS"
  );

  // Mantener abierta para completar salida
  pausaRed(ESPERA_DESCARGA_FINAL_MS);

  // ======================================
  // ETAPA 4: CERRAR DESCARGA
  // ======================================

  Serial.println("CERRANDO SERVO 4...");

  moverSuave(
    SERVO4,
    S4_ABIERTO,
    S4_CERRADO,
    1
  );

  moverServo(SERVO3, S3_REPOSO);
  mezclaActiva=false; descargaAbierta=false; pasoActual=4;

  taraHecha = false;
  estado = LISTO;
  // El servo 4 ya cerro; ahora sale el vaso.
  esperandoSalida = true;
  instanteSalida = millis();
  motorBanda(true);
  Serial.println("BANDA REANUDADA: saliendo vaso.");
  emitirEstado();

  Serial.println("==========================");
  Serial.println("CICLO TERMINADO");
  Serial.println("SERVO 4 CERRADO");
  Serial.println("VERIFIQUE CAMARA VACIA");
  Serial.println("REALICE TARA CON t");
  Serial.println("==========================");
}

// ==========================================
// INICIAR AZUCAR
// ==========================================

void empezarAzucar() {

  if (!leerPeso(3)) {

    alarma("HX711 sin lectura despues del cacao");
    return;
  }

  Serial.print("Cacao asentado: ");
  Serial.print(pesoGramos, 2);
  Serial.println(" g");

  if (
    pesoGramos >=
    PESO_TOTAL_G - anticipacionAzucarActualG
  ) {

    Serial.println("Peso total alcanzado.");
    finalizarMezcla();
    return;
  }

  Serial.println("Abriendo azucar...");

  estado = AZUCAR;

  inicioFase = millis();
  ultimaLecturaValida = millis();
  ultimaMedicion = 0;

  moverSuave(
    SERVO2,
    S2_CERRADO,
    S2_ABIERTO
  );
}

// ==========================================
// INICIAR DOSIFICACION
// ==========================================

void iniciar(int porcentaje) {

  if (estado != LISTO) {

    Serial.println("Sistema ocupado o en alarma.");
    return;
  }

  if (!vasoPosicionado || esperandoSalida || bandaEnMarcha) {
    Serial.println("Espere a que el infrarrojo detecte y detenga un vaso.");
    return;
  }

  if (!taraHecha) {

    Serial.println("Primero realice tara con t.");
    return;
  }

  if (!leerPeso(5)) {

    alarma("Lectura HX711 invalida");
    return;
  }

  if (fabsf(pesoGramos) > MAX_PESO_INICIAL_G) {

    Serial.println("Camara con peso residual.");
    Serial.println("Revise y haga tara.");
    return;
  }

  // Seleccionar anticipaciones segun la receta
  switch (porcentaje) {
    case 50:
      anticipacionCacaoActualG = ANTICIPACION_CACAO_50_G;
      anticipacionAzucarActualG = ANTICIPACION_AZUCAR_50_G;
      break;
    case 70:
      anticipacionCacaoActualG = ANTICIPACION_CACAO_70_G;
      anticipacionAzucarActualG = ANTICIPACION_AZUCAR_70_G;
      break;
    case 100:
      anticipacionCacaoActualG = ANTICIPACION_CACAO_100_G;
      anticipacionAzucarActualG = 0.0f;
      break;
    default:
      Serial.println("Porcentaje no valido.");
      return;
  }

  objetivoCacao =
    PESO_TOTAL_G * porcentaje / 100.0f;

  Serial.printf("Anticipacion cacao: %.2f g, azucar: %.2f g\n",
                anticipacionCacaoActualG, anticipacionAzucarActualG);
  if (objetivoCacao - anticipacionCacaoActualG <= 0.0f) {
    Serial.println("ADVERTENCIA: anticipacion de cacao >= objetivo; cerrara casi de inmediato.");
  }

  Serial.printf(
    "RECETA %d%%: cacao %.2f g, azucar %.2f g, total %.2f g\n",
    porcentaje,
    objetivoCacao,
    PESO_TOTAL_G - objetivoCacao,
    PESO_TOTAL_G
  );

  // El servo 3 se mantiene en reposo durante las dosificaciones.
  // Solo se movera al ejecutar la mezcla final y la descarga.

  estado = CACAO;
  pasoActual=1; recetaActual=porcentaje; ultimoError="";

  inicioFase = millis();

  Serial.println("ABRIENDO SERVO 1...");

  moverSuave(
    SERVO1,
    S1_CERRADO,
    S1_ABIERTO
  );

  // Reiniciar temporizador después de abrir el servo
  ultimaLecturaValida = millis();
  ultimaMedicion = 0;

  Serial.println("SERVO 1 ABIERTO");
  Serial.println("Iniciando lectura del HX711...");
}

// ==========================================
// COMANDOS SERIAL
// ==========================================

void comando(char c) {

  if (c == '\n' || c == '\r' || c == ' ') {
    return;
  }

  if (c == 'x' || c == 'X') {

    alarma("Parada solicitada");
    return;
  }

  if (c == 'r' || c == 'R') {

    if (estado != ALARMA) {

      Serial.println("Sin alarma activa.");
      return;
    }

    if (!balanza.wait_ready_timeout(2000)) {

      Serial.println("HX711 no responde.");
      return;
    }

    cerrarCompuertas();

    estado = LISTO;
    ultimoError=""; pasoActual=0; recetaActual=0; mezclaActiva=false; descargaAbierta=false;
    taraHecha = false;
    vasoPosicionado = false;
    esperandoSalida = false;
    // Rearme manual: el motor vuelve a avanzar.
    motorBanda(true);

    Serial.println("Rearmado. Haga tara.");
    return;
  }

  if (c == 't' || c == 'T') {

    if (estado != LISTO) {

      Serial.println("No se permite tara ahora.");
      return;
    }

    if (!vasoPosicionado || esperandoSalida || bandaEnMarcha) {
      Serial.println("Tara bloqueada: espere el vaso debajo del dosificador.");
      return;
    }

    if (!balanza.wait_ready_timeout(2500)) {

      alarma("HX711 no responde");
      return;
    }

    balanza.tare(20);

    taraHecha = true;
    pesoGramos = 0.0f;

    Serial.println("TARA COMPLETADA");
    Serial.println("Seleccione 5, 7 o 1.");

    return;
  }

  if (c == 's' || c == 'S') {

    if (estado == LISTO && leerPeso(5)) {

      Serial.print("Peso actual: ");
      Serial.print(pesoGramos, 2);
      Serial.println(" g");
    }

    Serial.print("Tara: ");
    Serial.println(taraHecha ? "SI" : "NO");

    Serial.print("Estado: ");

    switch (estado) {

      case LISTO:
        Serial.println("LISTO");
        break;

      case CACAO:
        Serial.println("DOSIFICANDO CACAO");
        break;

      case AZUCAR:
        Serial.println("DOSIFICANDO AZUCAR");
        break;

      case MEZCLANDO_DESCARGANDO:
        Serial.println("MEZCLANDO/DESCARGANDO");
        break;

      case ALARMA:
        Serial.println("ALARMA");
        break;
    }

    return;
  }

  if (c == '5') {
    iniciar(50);
  }
  else if (c == '7') {
    iniciar(70);
  }
  else if (c == '1') {
    iniciar(100);
  }
  else {

    Serial.println("COMANDOS:");
    Serial.println("t = tara");
    Serial.println("s = estado");
    Serial.println("5 = 50%");
    Serial.println("7 = 70%");
    Serial.println("1 = 100%");
    Serial.println("x = parada");
    Serial.println("r = rearmar");
    Serial.println("? = ayuda");
  }
}

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);
  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);
  motorBanda(false);
  pinMode(SENSOR_IR, INPUT_PULLUP);
  pausaRed(1200);

  bool ok1 = ledcAttach(
    SERVO1, FRECUENCIA, RESOLUCION
  );

  bool ok2 = ledcAttach(
    SERVO2, FRECUENCIA, RESOLUCION
  );

  bool ok3 = ledcAttach(
    SERVO3, FRECUENCIA, RESOLUCION
  );

  bool ok4 = ledcAttach(
    SERVO4, FRECUENCIA, RESOLUCION
  );

  if (!(ok1 && ok2 && ok3 && ok4)) {

    estado = ALARMA;
    Serial.println("ERROR: LEDC SERVOS");
  }

  moverServo(SERVO1, S1_CERRADO);
  moverServo(SERVO2, S2_CERRADO);
  moverServo(SERVO3, S3_REPOSO);
  moverServo(SERVO4, S4_CERRADO);

  balanza.begin(HX_DOUT, HX_SCK);

  balanza.set_scale(FACTOR_CALIBRACION);

  if (!balanza.wait_ready_timeout(3000)) {

    alarma("HX711 no detectado");
  }

  Serial.println("==========================");
  Serial.println("DOSIFICADOR DE 40 GRAMOS");
  Serial.println("ESP32-S3");
  Serial.println("4 SERVOS + HX711");
  Serial.println("SERVO 3 QUIETO DURANTE CACAO Y AZUCAR");
  Serial.println("==========================");

  Serial.println("t = tara");
  Serial.println("5 = 50% cacao");
  Serial.println("7 = 70% cacao");
  Serial.println("1 = 100% cacao");
  Serial.println("s = estado");
  Serial.println("x = parada");
  Serial.println("r = rearmar");
  Serial.println("INTERFAZ DUAL: Monitor Serial O pagina HTML; nunca ambos a la vez.");
  Serial.println("Monitor Serial: 115200; t / s / 5 / 7 / 1 / x / r (sin newline tambien funciona).");
  Serial.println("HTML: Chrome o Edge, Web Serial USB a 115200.");
  if (estado != ALARMA) motorBanda(true);
}

// ==========================================
// LOOP PRINCIPAL
// ==========================================

void loop() {
  procesarUsb();
  ejecutarOrdenPendiente();
  if(millis()-ultimaTelemetria>=300) {ultimaTelemetria=millis(); emitirEstado();}

  actualizarBanda();

  if (estado != CACAO && estado != AZUCAR) {

    pausaRed(5);
    return;
  }

  unsigned long ahora = millis();

  // Tiempo maximo por ingrediente
  if (
    ahora - inicioFase >=
    MAX_DOSIFICACION_MS
  ) {

    alarma("Tiempo maximo de 45 segundos alcanzado");
    return;
  }

  // Sin datos de la balanza
  if (
    ahora - ultimaLecturaValida >
    MAX_SIN_DATOS_MS
  ) {

    alarma("Sin datos del HX711");
    return;
  }

  if (
    ahora - ultimaMedicion <
    INTERVALO_MEDICION_MS
  ) {
    return;
  }

  ultimaMedicion = ahora;

  if (!balanza.is_ready()) {
    return;
  }

  pesoGramos = balanza.get_units(1);

  if (
    !isfinite(pesoGramos) ||
    pesoGramos < -5.0f ||
    pesoGramos >= 950.0f
  ) {

    alarma("Lectura de peso invalida");
    return;
  }

  ultimaLecturaValida = millis();

  Serial.print("Peso acumulado: ");
  Serial.print(pesoGramos, 2);
  Serial.println(" g");

  // ======================================
  // CIERRE DE CACAO
  // ======================================

  if (
    estado == CACAO &&
    pesoGramos >=
    objetivoCacao - anticipacionCacaoActualG
  ) {

    Serial.println("CERRANDO SERVO 1...");

    // El servo 3 no se mueve durante el cierre de cacao.
    moverSuave(
      SERVO1,
      S1_ABIERTO,
      S1_CERRADO
    );

    pausaRed(500);

    if (
      objetivoCacao >=
      PESO_TOTAL_G - 0.01f
    ) {

      finalizarMezcla();

    } else {

      empezarAzucar();

    }
  }

  // ======================================
  // CIERRE DE AZUCAR
  // ======================================

  else if (
    estado == AZUCAR &&
    pesoGramos >=
    PESO_TOTAL_G - anticipacionAzucarActualG
  ) {

    Serial.println("CERRANDO SERVO 2...");

    moverSuave(
      SERVO2,
      S2_ABIERTO,
      S2_CERRADO
    );

    finalizarMezcla();
  }
}