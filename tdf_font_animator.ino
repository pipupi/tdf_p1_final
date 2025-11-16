// ===== Libraries =====
#include <Wire.h>
#include "MPU6050.h"

// ===== Pin map (your wiring & requested behavior) =====
// Buttons -> GND (use INPUT_PULLUP; pressed = LOW)
constexpr int BTN_PITCH = 14; // Button 1: A0 / D14 -> toggles PITCH
constexpr int BTN_ROLL  = 32; // Button 2: A1 / D32 -> toggles ROLL
constexpr int BTN_YAW   = 15; // Button 3: A2 / D15 -> toggles YAW

// LEDs (anode -> pin, cathode -> 220Ω -> GND)
constexpr int LED_PITCH = 33; // A3 / D33 RED   -> shows PITCH state
constexpr int LED_ROLL  = 27; // A4 / D27 BLUE  -> shows ROLL state
constexpr int LED_YAW   = 12; // A5 / D12 GREEN -> shows YAW state

// ===== IMU =====
MPU6050 accelgyro;
int16_t ax, ay, az;
int16_t gx, gy, gz;

// ===== Axis enable states =====
bool enRoll  = true;  // controls ax & gx
bool enPitch = true;  // controls ay & gy
bool enYaw   = true;  // controls az & gz

// ===== Debounce =====
struct Btn {
  int pin;
  bool state = HIGH;       // debounced logical level
  bool lastRead = HIGH;    // last instantaneous read
  uint32_t lastChange = 0; // for debounce timing
};
Btn bRoll{BTN_ROLL}, bPitch{BTN_PITCH}, bYaw{BTN_YAW};
constexpr uint16_t DEBOUNCE_MS = 25;
static uint32_t lastToggleMS = 0;     // global toggle spacing

void deb(Btn &b) {
  bool r = digitalRead(b.pin);
  if (r != b.lastRead) {
    b.lastRead = r;
    b.lastChange = millis();
  }
  if (millis() - b.lastChange > DEBOUNCE_MS) {
    b.state = r;
  }
}

bool pressEdgeLOW(Btn &b, bool &edgeLatch) {
  // Detect HIGH -> LOW (pressed with INPUT_PULLUP) with simple rate limit
  bool edge = (b.state == LOW && edgeLatch == false && (millis() - lastToggleMS) > 150);
  if (b.state == LOW) edgeLatch = true; else edgeLatch = false;
  if (edge) lastToggleMS = millis();
  return edge;
}

void setup() {
  // Serial at your original baud
  Serial.begin(38400);

  // Buttons (to GND)
  pinMode(BTN_ROLL,  INPUT_PULLUP);
  pinMode(BTN_PITCH, INPUT_PULLUP);
  pinMode(BTN_YAW,   INPUT_PULLUP);

  // LEDs
  pinMode(LED_ROLL,  OUTPUT);
  pinMode(LED_PITCH, OUTPUT);
  pinMode(LED_YAW,   OUTPUT);

  // Start with all ON (all axes enabled)
  digitalWrite(LED_ROLL,  HIGH);
  digitalWrite(LED_PITCH, HIGH);
  digitalWrite(LED_YAW,   HIGH);

  // IMU init
  Wire.begin();
  accelgyro.initialize();
  // Optional: sanity message
  // Serial.println(accelgyro.testConnection() ? "MPU6050 OK" : "MPU6050 FAIL");
}

void loop() {
  // --- Read IMU raw values (always read; gating only affects print) ---
  accelgyro.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

  // --- Debounce buttons & toggle states ---
  deb(bPitch); deb(bRoll); deb(bYaw);

  static bool latchPitch=false, latchRoll=false, latchYaw=false;
  if (pressEdgeLOW(bPitch, latchPitch)) {
    enPitch = !enPitch;
    digitalWrite(LED_PITCH, enPitch ? HIGH : LOW);
  }
  if (pressEdgeLOW(bRoll, latchRoll)) {
    enRoll = !enRoll;
    digitalWrite(LED_ROLL, enRoll ? HIGH : LOW);
  }
  if (pressEdgeLOW(bYaw, latchYaw)) {
    enYaw = !enYaw;
    digitalWrite(LED_YAW, enYaw ? HIGH : LOW);
  }

  // --- Print EXACT sample format; replace disabled axis fields with "off" ---
  // raw a/g:  ax   ay   az   gx   gy   gz
  Serial.print("raw a/g:\t");

  // ax (roll) or off
  if (enRoll) Serial.print(ax); else Serial.print("off");
  Serial.print("\t");

  // ay (pitch) or off
  if (enPitch) Serial.print(ay); else Serial.print("off");
  Serial.print("\t");

  // az (yaw) or off
  if (enYaw) Serial.print(az); else Serial.print("off");
  Serial.print("\t");

  // gx (roll) or off
  if (enRoll) Serial.print(gx); else Serial.print("off");
  Serial.print("\t");

  // gy (pitch) or off
  if (enPitch) Serial.print(gy); else Serial.print("off");
  Serial.print("\t");

  // gz (yaw) or off
  if (enYaw) Serial.println(gz); else Serial.println("off");

  // Small delay to keep output readable (tune as you like)
  delay(50);
}
