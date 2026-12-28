
// ESP32-S3 N16R8
// Banda transportadora + TB6612FNG + final de carrera

#define PWMA 20
#define AIN1 48
#define AIN2 47

#define FINAL_CARRERA 8

#define PWM_FRECUENCIA 1000
#define PWM_RESOLUCION 8

int velocidad = 40; // 0-255

void detenerMotor() {
  ledcWrite(PWMA, 0);
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, LOW);
}

void encenderMotor() {
  digitalWrite(AIN1, HIGH);
  digitalWrite(AIN2, LOW);
  ledcWrite(PWMA, velocidad);
}

void setup() {
  Serial.begin(115200);

  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);

  pinMode(FINAL_CARRERA, INPUT_PULLUP);

  ledcAttach(PWMA, PWM_FRECUENCIA, PWM_RESOLUCION);

  detenerMotor();

  delay(500);

  if (digitalRead(FINAL_CARRERA) == LOW) {
    Serial.println("Final de carrera activado al iniciar");
    Serial.println("Motor detenido");
  }
  else {
    Serial.println("Banda transportadora iniciada");
    encenderMotor();
  }
}

void loop() {
  if (digitalRead(FINAL_CARRERA) == LOW) {
    detenerMotor();

    Serial.println("RECIPIENTE DETECTADO");
    Serial.println("BANDA DETENIDA");

    while (true) {
      delay(100);
    }
  }
}
