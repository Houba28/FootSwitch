#include <bluefruit.h>


BLEDis bledis;
BLEHidAdafruit blehid;

// Configuration
const int PAIR_BUTTON_PIN = D2; 
const int PEDAL_BUTTON_PIN = D3;
const int LED_PAIRING_PIN = LED_BLUE;
const int LED_SUCCESS_PIN = LED_GREEN;


void setup() {
  Serial.begin(115200);
  while ( !Serial ) delay(10);
  pinMode(PAIR_BUTTON_PIN, INPUT_PULLUP);
  pinMode(PEDAL_BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PAIRING_PIN, OUTPUT);
  pinMode(LED_SUCCESS_PIN, OUTPUT);
  digitalWrite(LED_PAIRING_PIN, HIGH); // LED off (active low)

  Bluefruit.begin();
  Bluefruit.setTxPower(4);
  Bluefruit.setName("FootSwitch");
  Bluefruit.Periph.setConnectCallback(connect_callback);
  
  // Set up your HID service here
  bledis.setManufacturer("Seeed");
  bledis.setModel("Xiao Nrf52840");
  bledis.begin();
  
  blehid.begin();
  // Start the pairing mode by default on boot
  startAdvertising();
}

void loop() {

  if (digitalRead(PEDAL_BUTTON_PIN) == LOW) {
    Serial.println("button pressed");
    delay(50); // Simple debounce
    if (digitalRead(PEDAL_BUTTON_PIN) == HIGH) {
      uint8_t keycode[6] = { 0 };
      keycode[0] = HID_KEY_PAGE_DOWN;
      blehid.keyboardReport(0, keycode);
      delay(10);
      blehid.keyRelease();
    }
  }
}

void startAdvertising() {
   // Advertising packet
  Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
  Bluefruit.Advertising.addTxPower();
  Bluefruit.Advertising.addAppearance(BLE_APPEARANCE_HID_KEYBOARD);
  
  // Include BLE HID service
  Bluefruit.Advertising.addService(blehid);

  // There is enough room for the dev name in the advertising packet
  Bluefruit.Advertising.addName();
  
  /* Start Advertising
   * - Enable auto advertising if disconnected
   * - Interval:  fast mode = 20 ms, slow mode = 152.5 ms
   * - Timeout for fast mode is 30 seconds
   * - Start(timeout) with timeout = 0 will advertise forever (until connected)
   * 
   * For recommended advertising interval
   * https://developer.apple.com/library/content/qa/qa1931/_index.html   
   */
  Bluefruit.Advertising.restartOnDisconnect(true);
  Bluefruit.Advertising.setInterval(32, 244);    // in unit of 0.625 ms
  Bluefruit.Advertising.setFastTimeout(30);      // number of seconds in fast mode
  Bluefruit.Advertising.start(0);                // 0 = Don't stop advertising after n seconds
}

// Callback for when a connection is established
void connect_callback(uint16_t conn_handle) {
  digitalWrite(LED_PAIRING_PIN, HIGH); // Turn off blinker
  digitalWrite(LED_SUCCESS_PIN, LOW);
  delay(2000);
  digitalWrite(LED_SUCCESS_PIN, HIGH);
  Serial.println("Connected!");
}