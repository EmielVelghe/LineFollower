// Start-stop-interrupt voor de Arduino Nano ESP32 met DRV8833.
// Sluit een normaal open drukknop aan tussen D6 en GND.
// Test met beide wielen vrij. De robot start altijd in stilstand.
// Een druk schakelt beide motoren aan, de volgende druk schakelt ze uit.
const int knopPin = D6;
const int linksIn1 = D2, linksIn2 = D3;
const int rechtsIn1 = D4, rechtsIn2 = D5;
const int testPwm = 120;  // Onder de projectlimiet van 180/255
const unsigned long ontdenderMs = 35;

portMUX_TYPE knopSlot = portMUX_INITIALIZER_UNLOCKED;
volatile bool knopGewijzigd = false;
bool controleNodig = true;
bool vrijgegeven = false;
bool rijden = false;
unsigned long laatsteWijziging = 0;

void ARDUINO_ISR_ATTR knopInterrupt() {
  portENTER_CRITICAL_ISR(&knopSlot);
  knopGewijzigd = true;
  portEXIT_CRITICAL_ISR(&knopSlot);
}

void stuurMotoren() {
  // Geteste voorwaartse richting: links PWM op IN2, rechts PWM op IN3.
  analogWrite(linksIn1, 0);
  analogWrite(rechtsIn2, 0);
  analogWrite(linksIn2, rijden ? testPwm : 0);
  analogWrite(rechtsIn1, rijden ? testPwm : 0);
}

void setup() {
  Serial.begin(115200);
  for (int pin : {linksIn1, linksIn2, rechtsIn1, rechtsIn2}) pinMode(pin, OUTPUT);
  stuurMotoren();
  pinMode(knopPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(knopPin), knopInterrupt, CHANGE);
  laatsteWijziging = millis();
  Serial.println("STOP");
}

void loop() {
  portENTER_CRITICAL(&knopSlot);
  bool gewijzigd = knopGewijzigd;
  knopGewijzigd = false;
  portEXIT_CRITICAL(&knopSlot);

  unsigned long nu = millis();
  if (gewijzigd) {
    laatsteWijziging = nu;
    controleNodig = true;
  }
  if (!controleNodig || nu - laatsteWijziging < ontdenderMs) return;
  controleNodig = false;

  if (digitalRead(knopPin) == HIGH) {
    vrijgegeven = true;
  } else if (vrijgegeven) {
    vrijgegeven = false;
    rijden = !rijden;
    stuurMotoren();
    Serial.println(rijden ? "START" : "STOP");
  }
}
