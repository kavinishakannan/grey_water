#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Pins
#define TDS_PIN 34
#define TURB_PIN 35
#define RELAY_PUMP 26
#define VALVE1 27   // PURIFY
#define VALVE2 25   // WASTE

float tdsValue = 0;
float turbidity = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  pinMode(RELAY_PUMP, OUTPUT);
  pinMode(VALVE1, OUTPUT);
  pinMode(VALVE2, OUTPUT);

  digitalWrite(RELAY_PUMP, HIGH);
  digitalWrite(VALVE1, HIGH);
  digitalWrite(VALVE2, HIGH);

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED FAIL");
    while(1);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
}

// ===== FUNCTION: READ SENSORS =====
void readSensors() {
  int tdsRaw = analogRead(TDS_PIN);
  float voltage = tdsRaw * (3.3 / 4095.0);

  tdsValue = (133.42 * voltage * voltage * voltage 
            - 255.86 * voltage * voltage 
            + 857.39 * voltage) * 0.5;

  int turbRaw = analogRead(TURB_PIN);
  float turbVolt = turbRaw * (3.3 / 4095.0);

  turbidity = -1120.4 * turbVolt * turbVolt 
            + 5742.3 * turbVolt 
            - 4352.9;

  // avoid negative values
  if (turbidity < 0) turbidity = 0;
}

// ===== FUNCTION: DISPLAY =====
void showDisplay(String status) {
  display.clearDisplay();

  display.setCursor(0,0);
  display.print("TDS: ");
  display.print((int)tdsValue);
  display.println(" ppm");

  display.setCursor(0,10);
  display.print("Turb: ");
  display.print((int)turbidity);
  display.println(" NTU");

  display.setCursor(0,20);
  display.print(status);

  display.display();
}

// ===== MAIN LOOP =====
void loop() {

  // Step 1: Read sensors
  readSensors();

  // Step 2: Decide water quality
  bool isClean = (tdsValue < 500 && turbidity < 50);

  // Step 3: Show decision
  if (isClean) {
    showDisplay("Water: GOOD");
  } else {
    showDisplay("Water: BAD");
  }

  Serial.print("TDS: "); Serial.print(tdsValue);
  Serial.print(" | Turb: "); Serial.println(turbidity);

  delay(2000);

  // Step 4: Open valve
  if (isClean) {
    digitalWrite(VALVE1, LOW);   // PURIFY
    digitalWrite(VALVE2, HIGH);
    showDisplay("Flow: PURIFY");
  } else {
    digitalWrite(VALVE1, HIGH);
    digitalWrite(VALVE2, LOW);   // WASTE
    showDisplay("Flow: WASTE");
  }

  delay(2000);

  // Step 5: Start pump
  digitalWrite(RELAY_PUMP, LOW);
  showDisplay("Pump: ON");

  delay(20000); // 20 sec

  // Step 6: Stop pump
  digitalWrite(RELAY_PUMP, HIGH);

  // Step 7: Close valves
  digitalWrite(VALVE1, HIGH);
  digitalWrite(VALVE2, HIGH);

  showDisplay("Cycle Done");

  delay(3000); // short break → LOOP AGAIN
}
