// Velostat pressure reader — no resistor, serial calibration UI
// Wiring: 3.3V → velostat thread A | velostat thread B → GPIO1
// Calibration persists across reboots via NVS

#include <Preferences.h>

#define VELOSTAT_PIN   1
#define ADC_RES        4095.0
#define VCC            3.3f
#define SAMPLES        32

Preferences prefs;

float calMin = 0.0;
float calMax = 3.3;
bool  calibrating = false;

// ── helpers ──────────────────────────────────────────────────────────────────

float readVoltage() {
  long sum = 0;
  for (int i = 0; i < SAMPLES; i++) {
    sum += analogRead(VELOSTAT_PIN);
    delayMicroseconds(50);
  }
  return (sum / (float)SAMPLES / ADC_RES) * VCC;
}

float voltsToPressure(float v) {
  if (calMax >= calMin) return 0;  // with pullup: no-press=high V, press=low V
  float p = (calMin - v) / (calMin - calMax) * 100.0;
  return constrain(p, 0.0, 100.0);
}

void saveCalibration() {
  prefs.begin("velcal", false);
  prefs.putFloat("min", calMin);
  prefs.putFloat("max", calMax);
  prefs.end();
  Serial.printf("  Saved -> min=%.4fV  max=%.4fV\n", calMin, calMax);
}

void loadCalibration() {
  prefs.begin("velcal", true);
  calMin = prefs.getFloat("min", 0.0);
  calMax = prefs.getFloat("max", 3.3);
  prefs.end();
}

void printBar(float pct) {
  int filled = (int)(pct / 5.0);
  Serial.print("  [");
  for (int i = 0; i < 20; i++) Serial.print(i < filled ? '#' : '-');
  Serial.printf("] %5.1f%%\n", pct);
}

void printHelp() {
  Serial.println("\n-- Calibration Commands ------------------");
  Serial.println("  setmin        -> set current reading as 0% (no press)");
  Serial.println("  setmax        -> set current reading as 100% (full press)");
  Serial.println("  setmin <v>    -> set 0% voltage manually  e.g. setmin 0.45");
  Serial.println("  setmax <v>    -> set 100% voltage manually e.g. setmax 2.80");
  Serial.println("  cal           -> guided calibration wizard");
  Serial.println("  show          -> print current calibration values");
  Serial.println("  reset         -> reset to defaults (0V-3.3V)");
  Serial.println("  help          -> show this menu");
  Serial.println("------------------------------------------\n");
}

void handleCommand(String cmd);

// ── setup ─────────────────────────────────────────────────────────────────────

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(VELOSTAT_PIN, INPUT_PULLUP);  // internal ~45kΩ to 3.3V — acts as the missing resistor
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  loadCalibration();

  Serial.println("\n+=====================================+");
  Serial.println("|  Velostat Pressure Reader  v2.0     |");
  Serial.println("+=====================================+");
  Serial.printf("  Loaded cal: min=%.4fV  max=%.4fV\n", calMin, calMax);
  printHelp();
}

// ── main loop ─────────────────────────────────────────────────────────────────

String inputBuf = "";
unsigned long lastPrint = 0;

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      inputBuf.trim();
      if (inputBuf.length() > 0) handleCommand(inputBuf);
      inputBuf = "";
    } else {
      inputBuf += c;
    }
  }

  if (!calibrating && millis() - lastPrint > 150) {
    lastPrint = millis();
    float v   = readVoltage();
    int   raw = analogRead(VELOSTAT_PIN);
    float pct = voltsToPressure(v);
    Serial.printf("ADC: %4d  |  %.4f V  |  Pressure:", raw, v);
    printBar(pct);
  }
}

// ── command parser ─────────────────────────────────────────────────────────

void handleCommand(String cmd) {
  cmd.toLowerCase();

  if (cmd == "help") {
    printHelp();

  } else if (cmd == "show") {
    Serial.printf("  Current cal -> min=%.4fV (0%%)  max=%.4fV (100%%)\n", calMin, calMax);

  } else if (cmd == "reset") {
    calMin = 0.0; calMax = 3.3;
    saveCalibration();
    Serial.println("  Reset to defaults.");

  } else if (cmd == "setmin") {
    calMin = readVoltage();
    Serial.printf("  0%% set to current reading: %.4fV\n", calMin);
    saveCalibration();

  } else if (cmd == "setmax") {
    calMax = readVoltage();
    Serial.printf("  100%% set to current reading: %.4fV\n", calMax);
    saveCalibration();

  } else if (cmd.startsWith("setmin ")) {
    float v = cmd.substring(7).toFloat();
    if (v >= 0.0 && v <= 3.3) {
      calMin = v;
      Serial.printf("  0%% set to: %.4fV\n", calMin);
      saveCalibration();
    } else {
      Serial.println("  Error: voltage must be 0.0-3.3");
    }

  } else if (cmd.startsWith("setmax ")) {
    float v = cmd.substring(7).toFloat();
    if (v >= 0.0 && v <= 3.3) {
      calMax = v;
      Serial.printf("  100%% set to: %.4fV\n", calMax);
      saveCalibration();
    } else {
      Serial.println("  Error: voltage must be 0.0-3.3");
    }

  } else if (cmd == "cal") {
    calibrating = true;
    Serial.println("\n-- Calibration Wizard --------------------");
    Serial.println("  Step 1: NO pressure on velostat.");
    Serial.println("          Press Enter when ready...");
    while (Serial.available()) Serial.read();
    while (!Serial.available()) delay(10);
    while (Serial.available()) Serial.read();
    calMin = readVoltage();
    Serial.printf("  0%% = %.4fV\n", calMin);

    Serial.println("\n  Step 2: Apply MAXIMUM pressure.");
    Serial.println("          Press Enter when ready...");
    while (Serial.available()) Serial.read();
    while (!Serial.available()) delay(10);
    while (Serial.available()) Serial.read();
    calMax = readVoltage();
    Serial.printf("  100%% = %.4fV\n", calMax);

    saveCalibration();
    Serial.println("  Calibration complete!\n");
    calibrating = false;

  } else {
    Serial.printf("  Unknown command: '%s'  (type 'help')\n", cmd.c_str());
  }
}
