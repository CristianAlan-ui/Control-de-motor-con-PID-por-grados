#include <TimerOne.h>

// --- Encoder ---
volatile long pulseCount = 0;
const int encoderPinA = 2;
const int encoderPinB = 3;

// Últimos estados del encoder
volatile bool lastA = LOW;
volatile bool lastB = LOW;

// --- Pines del puente H ---
const int pin1 = 4;
const int pin2 = 5;
int lastDirection = 0; // 0 = pin1 activo, 1 = pin2 activo

// --- Temporización ---
const unsigned long totalSamplingTime = 20000; // 20 segundos
unsigned long startTime = 0;
volatile unsigned long elapsedTime = 0;

// --- Control de muestreo ---
volatile bool sampleReady = false;
bool stopped = false;

// --- Control de cambio de dirección seguro ---
enum CambioEstado { NORMAL, REPOSO };
CambioEstado estadoCambio = NORMAL;
unsigned long lastChangeTime = 0;
unsigned long nextChangeInterval = 0;
unsigned long changePauseStart = 0;
const unsigned long changePauseDuration = 10; // ms

// --- Declaraciones ---
void encoderISR();
void timerISR();

void setup() {
  // Encoder
  pinMode(encoderPinA, INPUT_PULLUP);
  pinMode(encoderPinB, INPUT_PULLUP);
  lastA = digitalRead(encoderPinA);
  lastB = digitalRead(encoderPinB);

  attachInterrupt(digitalPinToInterrupt(encoderPinA), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(encoderPinB), encoderISR, CHANGE);

  // Motor
  pinMode(pin1, OUTPUT);
  pinMode(pin2, OUTPUT);
  digitalWrite(pin1, HIGH);
  digitalWrite(pin2, LOW);

  // Serial
  Serial.begin(115200);
  while (!Serial);
  Serial.println("Tiempo (ms), Pin encendido, Pulsos contados");

  // Temporización
  startTime = millis();
  nextChangeInterval = random(1000, 2000);  // Ahora entre 1 y 2 segundos

  // Timer1 para muestreo cada 10 ms
  Timer1.initialize(10000);
  Timer1.attachInterrupt(timerISR);
}

void loop() {
  unsigned long currentTime = millis();

  // Muestreo cada 10 ms
  if (sampleReady && !stopped) {
    sampleReady = false;

    noInterrupts();
    long currentCount = pulseCount;
    interrupts();

    String activePin = (digitalRead(pin1) == HIGH) ? "10.54" : "-10.27";

    Serial.print(elapsedTime);
    Serial.print(", ");
    Serial.print(activePin);
    Serial.print(", ");
    Serial.println(currentCount);

    if (elapsedTime >= totalSamplingTime) {
      stopped = true;
      Timer1.detachInterrupt();
      digitalWrite(pin1, LOW);
      digitalWrite(pin2, LOW);
      Serial.println("Muestreo detenido tras 20 segundos.");
    }
  }

  // Cambio de dirección
  if (!stopped) {
    switch (estadoCambio) {
      case NORMAL:
        if (currentTime - lastChangeTime >= nextChangeInterval) {
          digitalWrite(pin1, LOW);
          digitalWrite(pin2, LOW);
          changePauseStart = currentTime;
          estadoCambio = REPOSO;
        }
        break;

      case REPOSO:
        if (currentTime - changePauseStart >= changePauseDuration) {
          if (lastDirection == 0) {
            digitalWrite(pin2, HIGH);
            lastDirection = 1;
          } else {
            digitalWrite(pin1, HIGH);
            lastDirection = 0;
          }
          lastChangeTime = currentTime;
          nextChangeInterval = random(1000, 2000);  // Ahora entre 1 y 2 segundos
          estadoCambio = NORMAL;
        }
        break;
    }
  }
}

// --- Lectura robusta del encoder de cuadratura ---
void encoderISR() {
  bool a = digitalRead(encoderPinA);
  bool b = digitalRead(encoderPinB);

  // Tabla de transición de cuadratura
  if (lastA != a || lastB != b) {
    if (lastA == b) {
      pulseCount++;
    } else {
      pulseCount--;
    }
    lastA = a;
    lastB = b;
  }
}

// --- Interrupción del temporizador cada 10 ms ---
void timerISR() {
  elapsedTime += 10;
  sampleReady = true;
}
