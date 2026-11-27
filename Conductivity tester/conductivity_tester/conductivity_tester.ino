// Conductivity Tester — ESP32 DevKit v1 (bottom row only)
// Wiring recap:
//   3V3      -> positive rail    (OLED VDD, Probe A, LED anodes are NOT on this rail — see below)
//   GND      -> negative rail    (OLED GND, all LED cathodes, 10k resistor leg 2)
//   D21 (SDA)-> OLED SDA
//   D22 (SCL)-> OLED SCL
//   D18      -> 220R -> Green LED anode
//   D19      -> 220R -> Yellow LED anode
//   D23      -> 220R -> Red LED anode
//   D4       -> Probe B / node X (also connects to 10k resistor leg 1)
//   Probe A  -> positive rail (3.3V)
//   10k resistor leg 2 -> negative rail (GND)

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------- Pin definitions ----------
#define PIN_SDA        21
#define PIN_SCL        22
#define PIN_LED_GREEN  18
#define PIN_LED_YELLOW 19
#define PIN_LED_RED    23
#define PIN_PROBE      4     // ADC2, node X (Probe B side)

// ---------- OLED setup ----------
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define OLED_ADDRESS  0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ---------- Circuit constants ----------
const float VCC       = 3.3;     // supply voltage feeding Probe A
const float R_REF     = 10000.0; // 10k reference resistor
const int   ADC_MAX   = 4095;    // 12-bit ADC
const int   NUM_SAMPLES = 32;    // averaging for stability

// ---------- Thresholds (tune these after testing real materials) ----------
const float THRESHOLD_CONDUCTIVE_MAX = 1000.0;    // below this  -> Conductive (green)
const float THRESHOLD_MILD_MAX       = 100000.0;  // below this  -> Mildly conductive (yellow)
                                                    // above this  -> Not conductive (red)

void setup() {
  Serial.begin(115200);

  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  digitalWrite(PIN_LED_GREEN, LOW);
  digitalWrite(PIN_LED_YELLOW, LOW);
  digitalWrite(PIN_LED_RED, LOW);

  Wire.begin(PIN_SDA, PIN_SCL);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("OLED not found — check wiring/address");
    while (true) { delay(1000); }
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Conductivity Tester");
  display.println("Starting...");
  display.display();
  delay(1000);
}

void loop() {
  int raw = readProbeAverage();
  float voltage = (raw / (float)ADC_MAX) * VCC;
  float resistance = calculateResistance(raw);

  String status;
  if (raw >= ADC_MAX - 5) {
    // Node pulled essentially to VCC -> open circuit / not conductive
    status = "CONDUCTIVE";
    setLEDs(false, false, true);
  } else if (resistance < THRESHOLD_CONDUCTIVE_MAX) {
    status = "NOT CONDUCTIVE";
    setLEDs(true, false, false);
  } else if (resistance < THRESHOLD_MILD_MAX) {
    status = "MILDLY CONDUCTIVE";
    setLEDs(false, true, false);
  } else {
    status = "NOT CONDUCTIVE";
    setLEDs(false, false, true);
  }

  updateDisplay(resistance, status, raw);

  Serial.print("Raw ADC: ");
  Serial.print(raw);
  Serial.print(" | Voltage: ");
  Serial.print(voltage, 3);
  Serial.print(" V | Resistance: ");
  Serial.print(resistance, 1);
  Serial.print(" ohm | Status: ");
  Serial.println(status);

  delay(300);
}

// Average several ADC readings for a stable value
int readProbeAverage() {
  long sum = 0;
  for (int i = 0; i < NUM_SAMPLES; i++) {
    sum += analogRead(PIN_PROBE);
    delay(2);
  }
  return sum / NUM_SAMPLES;
}

// Convert raw ADC reading at node X into an estimated material resistance
float calculateResistance(int raw) {
  if (raw <= 2) {
    // Node pulled essentially to GND -> near-zero resistance (dead short)
    return 0.0;
  }
  float vNode = (raw / (float)ADC_MAX) * VCC;
  float ratio = VCC / vNode;
  return R_REF * (ratio - 1.0);
}

void setLEDs(bool green, bool yellow, bool red) {
  digitalWrite(PIN_LED_GREEN, green ? HIGH : LOW);
  digitalWrite(PIN_LED_YELLOW, yellow ? HIGH : LOW);
  digitalWrite(PIN_LED_RED, red ? HIGH : LOW);
}

void updateDisplay(float resistance, String status, int raw) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Conductivity Tester");
  display.drawLine(0, 10, SCREEN_WIDTH, 10, SSD1306_WHITE);

  display.setCursor(0, 20);
  display.print("Resistance: ");
  if (resistance >= 1000000.0) {
    display.print("open");
  } else if (resistance >= 1000.0) {
    display.print(resistance / 1000.0, 1);
    display.print(" kOhm");
  } else {
    display.print(resistance, 0);
    display.print(" Ohm");
  }

  display.setCursor(0, 34);
  display.print("Status:");
  display.setTextSize(1);
  display.setCursor(0, 46);
  display.setTextSize(1);
  display.print(status);

  display.setCursor(0, 56);
  display.print("raw: ");
  display.print(raw);

  display.display();
}
