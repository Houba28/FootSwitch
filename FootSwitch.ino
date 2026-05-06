#include <bluefruit.h>


BLEDis bledis;
BLEHidAdafruit blehid;

// Configuration
const int PAIR_BUTTON_PIN = D2; 
const int PEDAL_BUTTON_PIN = D3;
const int LED_PAIRING_PIN = LED_BLUE;
const int LED_SUCCESS_PIN = LED_GREEN;
bool isPairingMode = false;
bool pairingSuccessfull = false;

void setup() {
  Serial.begin(115200);
  while ( !Serial ) delay(10);
  pinMode(PAIR_BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PAIRING_PIN, OUTPUT);
  pinMode(LED_SUCCESS_PIN, OUTPUT);
  digitalWrite(LED_PAIRING_PIN, HIGH); // LED off (active low)

  Bluefruit.begin();
  Bluefruit.setName("FootSwitch");
  
  // Set up your HID service here
  bledis.setManufacturer("Seeed");
  bledis.setModel("Xiao Nrf52840");
  bledis.begin();
  
  // Start the pairing mode by default on boot
  startPairingMode();
}

void loop() {
  static bool lastKeyState = HIGH;
  bool keyState = digitalRead(PEDAL_BUTTON_PIN);

  if (lastKeyState == HIGH && keyState == LOW) {
    if (Bluefruit.connected()) {
      blehid.keyPress(HID_KEY_PAGE_DOWN);
      delay(10);
      blehid.keyRelease();
    }
  }
  lastKeyState = keyState;

  // Check if button is pressed to trigger pairing mode
  if (digitalRead(PAIR_BUTTON_PIN) == LOW) {
    delay(50); // Simple debounce
    if (digitalRead(PAIR_BUTTON_PIN) == LOW) {
      startPairingMode();
    }
  }

  // Handle LED blinking if in pairing mode
  if (isPairingMode) {
    static unsigned long lastBlink = 0;
    if (millis() - lastBlink > 500) {
      digitalWrite(LED_PAIRING_PIN, !digitalRead(LED_PAIRING_PIN)); // Toggle
      lastBlink = millis();
    }
  }
}

void startPairingMode() {
  isPairingMode = true;
  
  // 1. Force Disconnect if connected
  if (Bluefruit.connected()) {
    Bluefruit.disconnect(0); 
    delay(500); // Give time for disconnect to register
  }

  // 2. Clear existing bond (This clears previous pairing data)
  // Note: This assumes you are using the Bond Manager
  Bluefruit.Periph.clearBonds();

  // 3. Start Advertising
  Bluefruit.Advertising.stop();
  Bluefruit.Advertising.restartOnDisconnect(false); // Don't auto-advertise
  // Advertising packet
  Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
  Bluefruit.Advertising.addTxPower();
  Bluefruit.Advertising.addAppearance(BLE_APPEARANCE_HID_KEYBOARD);
  
  // Include BLE HID service
  Bluefruit.Advertising.addService(blehid);

  // There is enough room for the dev name in the advertising packet
  Bluefruit.Advertising.addName();
  Bluefruit.Advertising.setInterval(32, 244);    // in unit of 0.625 ms
  Bluefruit.Advertising.setFastTimeout(30);      // number of seconds in fast mode


  Bluefruit.Advertising.start(0); // Start advertising indefinitely
  
  Serial.println("Pairing Mode Started");
}

// Callback for when a connection is established
void connect_callback(uint16_t conn_handle) {
  isPairingMode = false;
  digitalWrite(LED_PAIRING_PIN, HIGH); // Turn off blinker
  Serial.println("Connected!");
}