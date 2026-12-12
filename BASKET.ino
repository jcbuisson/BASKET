
#include <Arduino.h>
#include <HardwareSerial.h>
#include <DFRobotDFPlayerMini.h>

HardwareSerial mp3Serial(2);
DFRobotDFPlayerMini player;
bool playerReady = false;
constexpr uint8_t BUTTON_PIN = 27; // Normally open button between GPIO27 and GND.
constexpr uint8_t SHOCK_PIN = 26; // Bare SW-520D: one terminal -> GPIO26, the other -> GND.
constexpr unsigned long DEBOUNCE_MS = 40;
constexpr unsigned long SHOCK_QUIET_MS = 150; // Let the balls settle before rearming.
constexpr unsigned long SHOCK_MIN_INTERVAL_MS = 300; // Ignore late rebounds from the same impact.
int lastButtonReading = HIGH;
int stableButtonState = HIGH;
unsigned long buttonChangedAt = 0;
volatile bool shockPending = false;
volatile uint32_t shockPulseCount = 0;
portMUX_TYPE shockMux = portMUX_INITIALIZER_UNLOCKED;
bool shockArmed = true;
unsigned long lastShockAt = 0;
unsigned long lastAcceptedShockAt = 0;

void ARDUINO_ISR_ATTR onShock() {
  portENTER_CRITICAL_ISR(&shockMux);
  shockPending = true;
  ++shockPulseCount;
  portEXIT_CRITICAL_ISR(&shockMux);
}
constexpr uint16_t trackCount = 5; // Actual numbered audio tracks; whole-card count is unreliable.
uint16_t nextTrack = 1;

void playSound() {
  if (!playerReady) {
    Serial.println("Cannot play: DFPlayer initialization failed.");
    return;
  }
  player.playMp3Folder(nextTrack);
  Serial.printf("Requested /mp3/%04u.mp3.\n", static_cast<unsigned int>(nextTrack));
  nextTrack = (nextTrack % trackCount) + 1;
  Serial.printf("Next track: %u (cycle length %u).\n",
                static_cast<unsigned int>(nextTrack), static_cast<unsigned int>(trackCount));
}

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(SHOCK_PIN, INPUT_PULLUP);
  Serial.begin(115200);
  delay(2000);
  Serial.println("ESP32 started. Initializing DFPlayer on RX=16, TX=17...");

  mp3Serial.begin(9600, SERIAL_8N1, 16, 17);
  delay(1000); // Allow the DFPlayer and SD card to power up.

  if (!player.begin(mp3Serial)) {
    Serial.println("DFPlayer not found!");
    Serial.println("Check 5V, common GND, TX/RX wiring, and the inserted SD card.");
    return;
  }

  playerReady = true;
  Serial.println("DFPlayer connected. Waiting for SD card to settle...");
  // The module can acknowledge initialization before it accepts playback.
  delay(2000);
  player.volume(30);
  delay(500);
  int detectedCount = -1;
  for (uint8_t attempt = 0; attempt < 3; ++attempt) {
    detectedCount = player.readFileCounts(DFPLAYER_DEVICE_SD);
    if (detectedCount > 0) {
      break;
    }
    delay(500);
  }
  Serial.printf("DFPlayer reports %d SD files (diagnostic only).\n", detectedCount);
  Serial.printf("Playback cycle: %u tracks, 1 through 5, then back to 1.\n",
                static_cast<unsigned int>(trackCount));
  Serial.println("Use /mp3/0001.mp3 through /mp3/0005.mp3.");
  playSound();
  Serial.println("Ready. Press GPIO27, move the SW-520D on GPIO26, or send p for the next track.");
  // Catch opening and closing: either resting orientation is supported.
  attachInterrupt(digitalPinToInterrupt(SHOCK_PIN), onShock, CHANGE);
}

void loop() {
  const unsigned long now = millis();
  const int buttonReading = digitalRead(BUTTON_PIN);
  if (buttonReading != lastButtonReading) {
    lastButtonReading = buttonReading;
    buttonChangedAt = now;
  }
  if (now - buttonChangedAt >= DEBOUNCE_MS && buttonReading != stableButtonState) {
    stableButtonState = buttonReading;
    if (stableButtonState == LOW) {
      playSound();
    }
  }

  portENTER_CRITICAL(&shockMux);
  const bool shockDetected = shockPending;
  shockPending = false;
  portEXIT_CRITICAL(&shockMux);
  if (shockDetected) {
    lastShockAt = now;
    if (shockArmed) {
      shockArmed = false;
      lastAcceptedShockAt = now;
      Serial.println("SW-520D: shock detected.");
      playSound();
    }
  } else if (!shockArmed && now - lastShockAt >= SHOCK_QUIET_MS &&
             now - lastAcceptedShockAt >= SHOCK_MIN_INTERVAL_MS) {
    // Group contact bounce, then rearm regardless of the resting pin level.
    shockArmed = true;
  }

  if (playerReady && Serial.available()) {
    if (Serial.read() == 'p') {
      playSound();
    }
  }

  if (playerReady && player.available()) {
    const uint8_t type = player.readType();
    const int value = player.read();
    Serial.printf("DFPlayer event: type=%u, value=%d\n", type, value);
    if (type == DFPlayerError) {
      Serial.println("DFPlayer error: check /mp3/0001.mp3 through /mp3/0005.mp3. Cycle remains 5 tracks.");
    } else if (type == DFPlayerPlayFinished) {
      Serial.println("Playback finished. Press the button or send p for the next track.");
    }
  }

  static unsigned long lastStatus = 0;
  if (millis() - lastStatus >= 5000) {
    lastStatus = millis();
    portENTER_CRITICAL(&shockMux);
    const uint32_t pulses = shockPulseCount;
    portEXIT_CRITICAL(&shockMux);
    Serial.printf("Shock input: %lu raw pulses; GPIO26=%d; armed=%s.\n",
                  static_cast<unsigned long>(pulses), digitalRead(SHOCK_PIN),
                  shockArmed ? "yes" : "no");
    Serial.println(playerReady ? "ESP32 running; DFPlayer initialized."
                               : "ESP32 running; DFPlayer initialization failed. Reset to retry.");
  }
}
