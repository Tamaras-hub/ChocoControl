
// Pines de velocidad
const int ENA = 9;
const int ENB = 10;

// Motor A
const int IN1 = 2;
const int IN2 = 3;

// Motor B
const int IN3 = 4;
const int IN4 = 5;

void setup() {
  Serial.begin(9600);

  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  detener();

  Serial.println("Sistema iniciado");
  Serial.println("---------------------");
}

void loop() {

  Serial.println("ACCION: ADELANTE");
  adelante(180);
  delay(3000);

  Serial.println("ACCION: DETENIDO");
  detener();
  delay(2000);

  Serial.println("ACCION: ATRAS");
  atras(180);
  delay(3000);

  Serial.println("ACCION: DETENIDO");
  detener();
  delay(2000);

  Serial.println("---------------------");
}


// -------------------------
// FUNCIONES DE MOVIMIENTO
// -------------------------

void adelante(int velocidad) {

  analogWrite(ENA, velocidad);
  analogWrite(ENB, velocidad);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  Serial.print("Velocidad: ");
  Serial.println(velocidad);
}


void atras(int velocidad) {
  // Detener ambos motores
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  delay(300);

  // Configurar ambos hacia atrás
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  // Arrancar ambos
  analogWrite(ENA, velocidad);
  analogWrite(ENB, velocidad);

  Serial.println("ACCION: ATRAS");
  Serial.print("Velocidad: ");
  Serial.println(velocidad);
}


void detener() {

  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}