#include <LiquidCrystal.h>

//LCD Connections 
// RS → D2, E → D3, D4 → D4, D5 → D5, D6 → D6, D7 → D7
// VSS → GND, VDD → 5V, VO → GND, RW → GND, A → 5V, K → GND
LiquidCrystal lcd(2, 3, 4, 5, 6, 7);

//Pin Configuration 
#define PH_PIN A0
#define TEMP_PIN A1
#define TURBIDITY_PIN A2
#define LED 13   // Using LED instead of buzzer

// Calibration Values 
float phOffset = 1.8;       // Adjust this after checking pH7 buffer
float phSlope = 3.5;        // Tune this value for calibration
float tempOffset = 0.0;     // Offset correction for LM35
float turbidityOffset = 0;  // Calibration offset for turbidity

// Thresholds 
const float PH_LOW = 6.5;
const float PH_HIGH = 8.5;
const float TEMP_HIGH = 35.0;
const float TURB_HIGH = 100.0;

void setup() {
  Serial.begin(9600);
  pinMode(LED, OUTPUT);
  digitalWrite(LED, LOW);

  // Initialize LCD 
  lcd.begin(16, 2);
  lcd.print("Water Monitor");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");
  delay(2000);
  lcd.clear();
}

// Function for averaging analog readings 
int readStable(int pin) {
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(pin);
    delay(10);
  }
  return sum / 10;
}

void loop() {
  // Temperature (LM35) 
  int tempRaw = readStable(TEMP_PIN);
  float tempVoltage = tempRaw * (5.0 / 1023.0);
  float temperature = (tempVoltage * 100.0) + tempOffset;
  if (temperature < 0 || temperature > 100) temperature = 25.0; // Clamp to realistic range

  // pH Sensor 
  int phRaw = readStable(PH_PIN);
  float phVoltage = phRaw * (5.0 / 1023.0);
  float phValue = 7 + ((2.5 - phVoltage + phOffset) / phSlope);
  if (phValue < 0) phValue = 0;
  if (phValue > 14) phValue = 14;

  //Turbidity Sensor 
  int turbRaw = readStable(TURBIDITY_PIN);
  float turbVoltage = turbRaw * (5.0 / 1023.0);
  float turbidity = -1120.4 * turbVoltage * turbVoltage + 5742.3 * turbVoltage - 4352.9 + turbidityOffset;
  if (turbidity < 0) turbidity = 0;
  if (turbidity > 400) turbidity = 400;

  // Alert Logic 
  bool alert = false;
  if (phValue < PH_LOW || phValue > PH_HIGH || temperature > TEMP_HIGH || turbidity > TURB_HIGH)
    alert = true;

  digitalWrite(LED, alert ? HIGH : LOW);

  // Serial Display 
  Serial.print("Temp: ");
  Serial.print(temperature, 1);
  Serial.print(" °C | pH: ");
  Serial.print(phValue, 2);
  Serial.print(" | Turbidity: ");
  Serial.print(turbidity, 0);
  Serial.println(" NTU");

  // LCD Display 
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("T:");
  lcd.print(temperature, 1);
  lcd.print("C ");
  lcd.print("pH:");
  lcd.print(phValue, 1);

  lcd.setCursor(0, 1);
  lcd.print("Tur:");
  lcd.print(turbidity, 0);
  lcd.print("NTU");

  if (alert) {
    lcd.setCursor(12, 1);
    lcd.print("ALRT");
  }

  delay(2000);
}
