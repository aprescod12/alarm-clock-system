/*
 * ESP32 Alarm Clock System - Complete Implementation
 *
 * Features Implemented:
 * - WiFi connectivity with NTP time synchronization
 * - I2C display showing time and alarm state
 * - I2S audio output for alarm sound
 * - Alarm state machine (OFF, ARMED, RINGING, SNOOZED, SILENCED)
 * - Button controls for screen toggle, snooze, silence, and alarm off
 * - Auto-toggle between time and alarm state screens
 *
 * Hardware Connections:
 * I2S Audio: GPIO23(BCLK), GPIO22(DOUT), GPIO19(SD), GPIO18(LRC)
 * I2C Display: GPIO25(SDA), GPIO26(SCL)
 * Buttons: GPIO32(Screen Toggle), GPIO33(Snooze), GPIO27(Silence), GPIO14(Alarm Off)
 * LED Indicator: GPIO2 (OFF=alarm off, FLASHING=ringing, ON=snoozed/silenced)
 */

#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>
#include "driver/i2s.h"

// ==================== CONFIGURATION ====================

// WiFi Credentials - UPDATE THESE WITH YOUR NETWORK
const char* WIFI_SSID = "Amiri iPhone";
const char* WIFI_PASSWORD = "prescod12";

// NTP Configuration
const char* NTP_SERVER = "pool.ntp.org";
const long GMT_OFFSET_SEC = -5 * 3600;  // EST (UTC-5)
const int DAYLIGHT_OFFSET_SEC = 3600;   // DST offset

// Display Configuration (128x64 OLED)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// I2S Configuration
#define I2S_NUM         I2S_NUM_0
#define I2S_BCK_PIN     23  // Bit Clock
#define I2S_WS_PIN      18  // Word Select (LRC)
#define I2S_DOUT_PIN    22  // Data Out
#define I2S_SD_PIN      19  // Shutdown/Enable pin (optional)

// Alarm Configuration
#define ALARM_HOUR     20   // Default alarm hour (24-hour format)
#define ALARM_MINUTE    37   // Default alarm minute
#define SNOOZE_DURATION 60  // Snooze duration in seconds (1 minute)

// Button Pin Configuration
#define BTN_SCREEN_TOGGLE 32  // Toggle between display screens
#define BTN_SNOOZE        33  // Snooze button
#define BTN_SILENCE       27  // Silence button (changed from 34 - input-only)
#define BTN_ALARM_OFF     14  // Turn off alarm (changed from 35 - input-only)

// LED Indicator Pin
#define LED_INDICATOR     2   // LED shows alarm state (built-in LED on most ESP32 boards)

// Display auto-toggle interval (milliseconds)
#define SCREEN_TOGGLE_INTERVAL 5000  // Switch screens every 5 seconds (when no manual toggle)

// Alarm tone configuration
#define SAMPLE_RATE     44100
#define ALARM_FREQUENCY 800   // Hz

// ==================== GLOBAL OBJECTS ====================

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ==================== ALARM STATE MACHINE ====================

enum AlarmState {
  ALARM_OFF,      // No alarm set
  ALARM_ARMED,    // Alarm set, waiting for trigger
  ALARM_RINGING,  // Alarm triggered, audio playing
  ALARM_SNOOZED,  // Temporarily silenced, will ring again
  ALARM_SILENCED  // Audio muted but internally still ringing
};

AlarmState currentAlarmState = ALARM_ARMED;
int alarmHour = ALARM_HOUR;
int alarmMinute = ALARM_MINUTE;
unsigned long snoozeStartTime = 0;
bool displayScreen = 0; // 0 = time screen, 1 = alarm state screen
unsigned long lastScreenToggle = 0;

// ==================== FUNCTION DECLARATIONS ====================

void setupWiFi();
void setupNTP();
void setupDisplay();
void setupI2S();
void setupButtons();
void setupLED();
void checkAlarm();
void handleAlarmState();
void handleButtons();
void updateLED();
void playAlarmTone();
void stopAlarmTone();
void displayTimeScreen();
void displayAlarmStateScreen();
String getAlarmStateString();
void generateTone(int frequency, int duration);

// ==================== SETUP ====================

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=== ESP32 Alarm Clock System ===");
  
  // Initialize I2C for display (SDA=25, SCL=26)
  Wire.begin(25, 26);
  
  // Setup components in order
  setupDisplay();
  setupWiFi();
  setupNTP();
  setupI2S();
  setupButtons();
  setupLED();
  
  Serial.println("System initialized successfully!");
  Serial.printf("Alarm set for: %02d:%02d\n", alarmHour, alarmMinute);
  
  // Show startup message
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Alarm Clock");
  display.println("System Ready!");
  display.println();
  display.printf("Alarm: %02d:%02d", alarmHour, alarmMinute);
  display.display();
  delay(2000);
}

// ==================== MAIN LOOP ====================

void loop() {
  static unsigned long lastUpdate = 0;
  unsigned long currentMillis = millis();
  
  // Handle button presses (checked every loop for responsiveness)
  handleButtons();
  
  // Update LED indicator
  updateLED();
  
  // Update display every 500ms
  if (currentMillis - lastUpdate >= 500) {
    lastUpdate = currentMillis;
    
    checkAlarm();
    handleAlarmState();
    
    // Auto-toggle between screens (only if not manually toggled recently)
    if (currentMillis - lastScreenToggle >= SCREEN_TOGGLE_INTERVAL) {
      displayScreen = !displayScreen;
      lastScreenToggle = currentMillis;
    }
    
    // Display appropriate screen
    if (displayScreen == 0) {
      displayTimeScreen();
    } else {
      displayAlarmStateScreen();
    }
  }
  
  delay(10);
}

// ==================== WiFi SETUP ====================

void setupWiFi() {
  Serial.println("\n========== WiFi Diagnostics ==========");
  Serial.print("Attempting to connect to SSID: ");
  Serial.println(WIFI_SSID);
  Serial.print("Password length: ");
  Serial.println(strlen(WIFI_PASSWORD));
  Serial.print("ESP32 MAC Address: ");
  Serial.println(WiFi.macAddress());
  
  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(1);
  display.println("Connecting WiFi...");
  display.println();
  display.print("SSID: ");
  display.println(WIFI_SSID);
  display.display();
  
  // Disconnect from any previous connection
  WiFi.disconnect(true);
  delay(1000);
  
  // Set WiFi mode to Station
  WiFi.mode(WIFI_STA);
  delay(100);
  
  Serial.println("Starting WiFi connection...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    
    // Print status every 5 attempts
    if (attempts % 5 == 0 && attempts > 0) {
      Serial.println();
      Serial.print("Status code: ");
      Serial.print(WiFi.status());
      Serial.print(" | Attempt: ");
      Serial.print(attempts);
      Serial.print("/40 | RSSI: ");
      Serial.println(WiFi.RSSI());
    }
    
    attempts++;
  }
  
  Serial.println(); // New line after dots
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("========== WiFi Connected! ==========");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    Serial.print("Signal strength (RSSI): ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    Serial.print("Gateway: ");
    Serial.println(WiFi.gatewayIP());
    Serial.println("=====================================");
    
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("WiFi Connected!");
    display.println();
    display.print("IP: ");
    display.println(WiFi.localIP());
    display.print("RSSI: ");
    display.print(WiFi.RSSI());
    display.println(" dBm");
    display.display();
    delay(3000);
  } else {
    Serial.println("========== WiFi Connection Failed! ==========");
    Serial.print("Final status code: ");
    Serial.println(WiFi.status());
    Serial.println("Status codes:");
    Serial.println("  0 = WL_IDLE_STATUS");
    Serial.println("  1 = WL_NO_SSID_AVAIL (Network not found)");
    Serial.println("  2 = WL_SCAN_COMPLETED");
    Serial.println("  3 = WL_CONNECTED");
    Serial.println("  4 = WL_CONNECT_FAILED (Wrong password)");
    Serial.println("  5 = WL_CONNECTION_LOST");
    Serial.println("  6 = WL_DISCONNECTED");
    Serial.println();
    Serial.println("Troubleshooting steps:");
    Serial.println("1. Verify SSID is exactly: 'Amiri iPhone'");
    Serial.println("2. Verify password is correct");
    Serial.println("3. Ensure iPhone hotspot is ON");
    Serial.println("4. Check 'Maximize Compatibility' is enabled");
    Serial.println("5. Try moving ESP32 closer to iPhone");
    Serial.println("=============================================");
    
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("WiFi Failed!");
    display.println();
    display.print("Status: ");
    display.println(WiFi.status());
    display.println();
    display.println("Check Serial");
    display.println("Monitor for");
    display.println("details");
    display.display();
    delay(5000);
  }
}

// ==================== NTP SETUP ====================

void setupNTP() {
  Serial.println("Configuring NTP...");
  
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Syncing time...");
  display.display();
  
  configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);
  
  // Wait for time to be set
  struct tm timeinfo;
  int attempts = 0;
  while (!getLocalTime(&timeinfo) && attempts < 10) {
    Serial.print(".");
    delay(1000);
    attempts++;
  }
  
  if (attempts < 10) {
    Serial.println("\nTime synchronized!");
    Serial.println(&timeinfo, "%A, %B %d %Y %H:%M:%S");
    
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Time Synced!");
    display.println();
    display.printf("%02d:%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    display.display();
    delay(2000);
  } else {
    Serial.println("\nFailed to obtain time");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Time Sync Failed!");
    display.display();
    delay(2000);
  }
}

// ==================== DISPLAY SETUP ====================

void setupDisplay() {
  Serial.println("Initializing display...");
  
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("SSD1306 allocation failed!");
    Serial.println("Check I2C connections:");
    Serial.println("  SDA -> GPIO25");
    Serial.println("  SCL -> GPIO26");
    for (;;); // Halt
  }
  
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Display OK");
  display.display();
  delay(1000);
  
  Serial.println("Display initialized!");
}

// ==================== I2S SETUP ====================

void setupI2S() {
  Serial.println("Initializing I2S...");
  
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Init I2S Audio...");
  display.display();
  
  // Configure I2S
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 64,
    .use_apll = false,
    .tx_desc_auto_clear = true,
    .fixed_mclk = 0
  };
  
  // Configure I2S pins
  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_BCK_PIN,
    .ws_io_num = I2S_WS_PIN,
    .data_out_num = I2S_DOUT_PIN,
    .data_in_num = I2S_PIN_NO_CHANGE
  };
  
  // Install and set I2S driver
  esp_err_t err = i2s_driver_install(I2S_NUM, &i2s_config, 0, NULL);
  if (err != ESP_OK) {
    Serial.printf("Failed to install I2S driver: %d\n", err);
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("I2S Install Failed!");
    display.display();
    delay(2000);
    return;
  }
  
  err = i2s_set_pin(I2S_NUM, &pin_config);
  if (err != ESP_OK) {
    Serial.printf("Failed to set I2S pins: %d\n", err);
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("I2S Pin Failed!");
    display.display();
    delay(2000);
    return;
  }
  
  // Configure SD pin (shutdown/enable) if used
  pinMode(I2S_SD_PIN, OUTPUT);
  digitalWrite(I2S_SD_PIN, HIGH); // Enable amplifier
  
  Serial.println("I2S initialized!");
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("I2S Audio OK");
  display.display();
  delay(1000);
}

// ==================== ALARM LOGIC ====================

void checkAlarm() {
  if (currentAlarmState == ALARM_ARMED) {
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
      if (timeinfo.tm_hour == alarmHour && timeinfo.tm_min == alarmMinute && timeinfo.tm_sec == 0) {
        // Trigger alarm
        currentAlarmState = ALARM_RINGING;
        Serial.println("*** ALARM TRIGGERED! ***");
      }
    }
  }
  
  // Check snooze timer
  if (currentAlarmState == ALARM_SNOOZED) {
    if (millis() - snoozeStartTime >= SNOOZE_DURATION * 1000) {
      currentAlarmState = ALARM_RINGING;
      Serial.println("Snooze ended - ALARM RINGING!");
    }
  }
}

void handleAlarmState() {
  static unsigned long lastBeep = 0;
  static bool beeping = false;
  
  if (currentAlarmState == ALARM_RINGING) {
    unsigned long currentMillis = millis();
    
    // Beep pattern: 500ms on, 500ms off
    if (!beeping && currentMillis - lastBeep >= 500) {
      generateTone(ALARM_FREQUENCY, 500);
      beeping = true;
      lastBeep = currentMillis;
    } else if (beeping && currentMillis - lastBeep >= 500) {
      beeping = false;
      lastBeep = currentMillis;
    }
  } else if (currentAlarmState == ALARM_SILENCED) {
    // Audio is off but alarm is still "ringing" internally
    stopAlarmTone();
  } else {
    stopAlarmTone();
  }
}

// ==================== AUDIO GENERATION ====================

void generateTone(int frequency, int duration) {
  int samples = SAMPLE_RATE * duration / 1000;
  int16_t *buffer = (int16_t *)malloc(samples * 2 * sizeof(int16_t));
  
  if (buffer == NULL) {
    Serial.println("Failed to allocate audio buffer");
    return;
  }
  
  // Generate sine wave
  for (int i = 0; i < samples; i++) {
    float angle = 2.0 * PI * frequency * i / SAMPLE_RATE;
    int16_t sample = (int16_t)(sin(angle) * 8000); // Amplitude
    buffer[i * 2] = sample;     // Left channel
    buffer[i * 2 + 1] = sample; // Right channel
  }
  
  // Write to I2S
  size_t bytes_written;
  i2s_write(I2S_NUM, buffer, samples * 2 * sizeof(int16_t), &bytes_written, portMAX_DELAY);
  
  free(buffer);
}

void stopAlarmTone() {
  i2s_zero_dma_buffer(I2S_NUM);
}

// ==================== DISPLAY FUNCTIONS ====================

void displayTimeScreen() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.setTextSize(1);
    display.println("Time Error");
    display.println();
    display.println("Check WiFi/NTP");
    display.display();
    return;
  }
  
  display.clearDisplay();
  
  // Title
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Current Time");
  display.drawLine(0, 10, SCREEN_WIDTH, 10, SSD1306_WHITE);
  
  // Time display (large)
  display.setTextSize(2);
  display.setCursor(10, 20);
  display.printf("%02d:%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
  
  // Date
  display.setTextSize(1);
  display.setCursor(0, 45);
  const char* days[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  display.printf("%s %02d/%02d/%04d", 
                 days[timeinfo.tm_wday],
                 timeinfo.tm_mon + 1, 
                 timeinfo.tm_mday, 
                 timeinfo.tm_year + 1900);
  
  // Alarm indicator
  display.setCursor(0, 55);
  if (currentAlarmState != ALARM_OFF) {
    display.printf("Alarm: %02d:%02d", alarmHour, alarmMinute);
  } else {
    display.print("No alarm set");
  }
  
  display.display();
}

void displayAlarmStateScreen() {
  display.clearDisplay();
  
  // Title
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Alarm Status");
  display.drawLine(0, 10, SCREEN_WIDTH, 10, SSD1306_WHITE);
  
  // Alarm time
  display.setTextSize(2);
  display.setCursor(20, 15);
  display.printf("%02d:%02d", alarmHour, alarmMinute);
  
  // State
  display.setTextSize(1);
  display.setCursor(0, 35);
  display.print("State: ");
  display.println(getAlarmStateString());
  
  // Additional info based on state
  display.setCursor(0, 50);
  if (currentAlarmState == ALARM_SNOOZED) {
    int remaining = SNOOZE_DURATION - (millis() - snoozeStartTime) / 1000;
    display.printf("Snooze: %ds left", remaining);
  } else if (currentAlarmState == ALARM_RINGING) {
    display.setTextSize(1);
    display.println("*** RINGING ***");
  } else if (currentAlarmState == ALARM_SILENCED) {
    display.println("(Audio muted)");
  } else if (currentAlarmState == ALARM_ARMED) {
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
      display.printf("Now: %02d:%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    }
  }
  
  display.display();
}

String getAlarmStateString() {
  switch (currentAlarmState) {
    case ALARM_OFF:      return "OFF";
    case ALARM_ARMED:    return "ARMED";
    case ALARM_RINGING:  return "RINGING";
    case ALARM_SNOOZED:  return "SNOOZED";
    case ALARM_SILENCED: return "SILENCED";
    default:             return "UNKNOWN";
  }
}

// ==================== BUTTON SETUP ====================

void setupButtons() {
  Serial.println("Initializing buttons...");
  
  pinMode(BTN_SCREEN_TOGGLE, INPUT_PULLUP);
  pinMode(BTN_SNOOZE, INPUT_PULLUP);
  pinMode(BTN_SILENCE, INPUT_PULLUP);
  pinMode(BTN_ALARM_OFF, INPUT_PULLUP);
  
  Serial.println("Buttons initialized!");
  Serial.println("Button assignments:");
  Serial.println("  GPIO32 - Screen Toggle");
  Serial.println("  GPIO33 - Snooze");
  Serial.println("  GPIO27 - Silence");
  Serial.println("  GPIO14 - Alarm Off");
}

// ==================== BUTTON HANDLERS ====================

void handleButtons() {
  static unsigned long lastDebounce[4] = {0, 0, 0, 0};
  static bool lastState[4] = {HIGH, HIGH, HIGH, HIGH};
  const unsigned long debounceDelay = 50;
  
  // Screen toggle button (GPIO32)
  bool reading = digitalRead(BTN_SCREEN_TOGGLE);
  if (reading != lastState[0] && (millis() - lastDebounce[0]) > debounceDelay) {
    if (reading == LOW) {
      displayScreen = !displayScreen;
      lastScreenToggle = millis(); // Reset auto-toggle timer
      Serial.printf("Screen toggled to: %s\n", displayScreen ? "Alarm State" : "Time");
    }
    lastDebounce[0] = millis();
  }
  lastState[0] = reading;
  
  // Snooze button (GPIO33)
  reading = digitalRead(BTN_SNOOZE);
  if (reading != lastState[1] && (millis() - lastDebounce[1]) > debounceDelay) {
    if (reading == LOW && currentAlarmState == ALARM_RINGING) {
      currentAlarmState = ALARM_SNOOZED;
      snoozeStartTime = millis();
      Serial.println("Alarm snoozed for 1 minute!");
    }
    lastDebounce[1] = millis();
  }
  lastState[1] = reading;
  
  // Silence button (GPIO34)
  reading = digitalRead(BTN_SILENCE);
  if (reading != lastState[2] && (millis() - lastDebounce[2]) > debounceDelay) {
    if (reading == LOW && currentAlarmState == ALARM_RINGING) {
      currentAlarmState = ALARM_SILENCED;
      Serial.println("Alarm silenced (audio muted, alarm still active)!");
    }
    lastDebounce[2] = millis();
  }
  lastState[2] = reading;
  
  // Alarm off button (GPIO35)
  reading = digitalRead(BTN_ALARM_OFF);
  if (reading != lastState[3] && (millis() - lastDebounce[3]) > debounceDelay) {
    if (reading == LOW && (currentAlarmState == ALARM_RINGING ||
                           currentAlarmState == ALARM_SNOOZED ||
                           currentAlarmState == ALARM_SILENCED)) {
      currentAlarmState = ALARM_ARMED;
      Serial.println("Alarm turned off! Will trigger again tomorrow at set time.");
    }
    lastDebounce[3] = millis();
  }
  lastState[3] = reading;
}

// ==================== LED SETUP ====================

void setupLED() {
  Serial.println("Initializing LED indicator...");
  
  pinMode(LED_INDICATOR, OUTPUT);
  digitalWrite(LED_INDICATOR, LOW); // Start with LED off
  
  Serial.println("LED indicator initialized on GPIO2");
  Serial.println("LED states:");
  Serial.println("  OFF - Alarm is OFF or ARMED");
  Serial.println("  FLASHING - Alarm is RINGING");
  Serial.println("  ON - Alarm is SNOOZED or SILENCED");
}

// ==================== LED UPDATE ====================

void updateLED() {
  static unsigned long lastLEDToggle = 0;
  static bool ledState = false;
  unsigned long currentMillis = millis();
  
  switch (currentAlarmState) {
    case ALARM_OFF:
    case ALARM_ARMED:
      // LED OFF
      digitalWrite(LED_INDICATOR, LOW);
      break;
      
    case ALARM_RINGING:
      // LED FLASHING (500ms on, 500ms off)
      if (currentMillis - lastLEDToggle >= 500) {
        ledState = !ledState;
        digitalWrite(LED_INDICATOR, ledState ? HIGH : LOW);
        lastLEDToggle = currentMillis;
      }
      break;
      
    case ALARM_SNOOZED:
    case ALARM_SILENCED:
      // LED constantly ON
      digitalWrite(LED_INDICATOR, HIGH);
      break;
  }
}
