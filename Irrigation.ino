#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const int SOIL_AO = A0;     
const int MOSFET_PIN = 7;   
const int FLOW_PIN = 2;     

volatile unsigned int flowPulseCount = 0;

int soilValue = 0;
bool pumpState = false;
bool isDry = false;

float flowRate = 0;          
unsigned long oldTime = 0;

// Flow sensor ISR
void flowISR() {
  flowPulseCount++;
}

void setup() {
  Serial.begin(9600);

  lcd.init();
  lcd.backlight();
  lcd.clear();

  pinMode(SOIL_AO, INPUT);
  pinMode(MOSFET_PIN, OUTPUT);
  pinMode(FLOW_PIN, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(FLOW_PIN), flowISR, RISING);

  digitalWrite(MOSFET_PIN, LOW);   // Pump OFF
}

void loop() {

  soilValue = analogRead(SOIL_AO);

  // ----- SIMPLE CONDITIONS -----
  if (soilValue > 400) {      // Dry
    pumpState = true;
    isDry = true;
  }
  else if (soilValue < 300) { // Wet
    pumpState = false;
    isDry = false;
  }

  // ----- Pump control -----
  digitalWrite(MOSFET_PIN, pumpState ? HIGH : LOW);

  // ----- Flow calculation every 1 second -----
  if (millis() - oldTime > 1000) {

    flowRate = (flowPulseCount / 7.5);   // Approx L/min (YF-S201)
    flowPulseCount = 0;
    oldTime = millis();
  }

  // ----- LCD DISPLAY -----
  lcd.clear();

  lcd.setCursor(0,0);
  lcd.print("Soil:");
  lcd.print(soilValue);

  lcd.setCursor(0,1);
  lcd.print(isDry ? "DRY " : "WET ");

  lcd.setCursor(6,1);
  lcd.print("F:");
  lcd.print(flowRate,1);
  lcd.print("L");

  // ----- Serial Debug -----
  Serial.print("Soil:");
  Serial.print(soilValue);
  Serial.print(isDry ? " DRY " : " WET ");
  Serial.print(" Pump:");
  Serial.print(pumpState ? "ON " : "OFF ");
  Serial.print(" Flow:");
  Serial.print(flowRate);
  Serial.println(" L/m");

  delay(300);
}
