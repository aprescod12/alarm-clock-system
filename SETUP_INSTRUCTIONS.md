# ESP32 Alarm Clock System - Setup Instructions

## Required Hardware
- ESP32 WROOM Dev Module
- I2S Audio DAC/Amplifier (e.g., MAX98357A, PCM5102, or UDA1334A)
- Speaker (4-8 ohms)
- I2C OLED Display (128x64, SSD1306 chip)
- USB cable for programming
- Breadboard and jumper wires

## Hardware Connections

### I2S Audio Module
```
ESP32 Pin    →    I2S Module Pin
GPIO23       →    BCLK (Bit Clock)
GPIO18       →    LRC/WS (Word Select)
GPIO22       →    DIN (Data In to module)
GPIO19       →    SD (Shutdown/Enable - optional)
3.3V         →    VIN/VCC
GND          →    GND
```

### I2C OLED Display (SSD1306)
```
ESP32 Pin    →    Display Pin
GPIO25       →    SDA (Serial Data)
GPIO26       →    SCL (Serial Clock)
3.3V         →    VCC
GND          →    GND
```

### Speaker Connection
Connect speaker to I2S module's speaker output terminals (+ and -)

## Software Setup

### 1. Install Arduino IDE
Download and install Arduino IDE from: https://www.arduino.cc/en/software

### 2. Install ESP32 Board Support
1. Open Arduino IDE
2. Go to **File → Preferences**
3. Add this URL to "Additional Board Manager URLs":
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. Go to **Tools → Board → Boards Manager**
5. Search for "esp32"
6. Install "esp32 by Espressif Systems"

### 3. Install Required Libraries
Go to **Sketch → Include Library → Manage Libraries** and install:

1. **Adafruit GFX Library** by Adafruit
   - Search: "Adafruit GFX"
   - Install latest version

2. **Adafruit SSD1306** by Adafruit
   - Search: "Adafruit SSD1306"
   - Install latest version
   - When prompted, install all dependencies

### 4. Configure the Code
Open [`alarmclock_system_feb19a.ino`](alarmclock_system_feb19a.ino) and update:

```cpp
// Line 27-28: Update with your WiFi credentials
const char* WIFI_SSID = "YOUR_WIFI_SSID";        // Replace with your WiFi name
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD"; // Replace with your WiFi password

// Line 31-32: Adjust timezone if needed
const long GMT_OFFSET_SEC = -5 * 3600;  // EST (UTC-5), change as needed
const int DAYLIGHT_OFFSET_SEC = 3600;   // DST offset

// Line 48-49: Set your alarm time
#define ALARM_HOUR      7   // Hour in 24-hour format (0-23)
#define ALARM_MINUTE    0   // Minute (0-59)
```

### 5. Select Board and Port
1. Go to **Tools → Board → ESP32 Arduino**
2. Select **ESP32 Dev Module**
3. Go to **Tools → Port**
4. Select the port your ESP32 is connected to (e.g., COM3 on Windows, /dev/cu.usbserial on Mac)

### 6. Upload the Code
1. Click the **Upload** button (right arrow icon)
2. Wait for compilation and upload to complete
3. Open **Serial Monitor** (Tools → Serial Monitor)
4. Set baud rate to **115200**
5. Press the **RESET** button on your ESP32

## Verification Steps

### 1. Check Serial Monitor Output
You should see:
```
=== ESP32 Alarm Clock System ===
Initializing display...
Display initialized!
Connecting to WiFi...
WiFi connected!
IP address: 192.168.x.x
Configuring NTP...
Time synchronized!
Initializing I2S...
I2S initialized!
System initialized successfully!
Alarm set for: 07:00
```

### 2. Check Display
The OLED should show:
- **Screen 1 (Time Screen)**: Current time, date, and alarm setting
- **Screen 2 (Alarm State Screen)**: Alarm time and current state
- Screens auto-toggle every 5 seconds

### 3. Test Alarm
To test the alarm quickly:
1. Check current time on display
2. Modify alarm time in code to 1-2 minutes ahead
3. Re-upload code
4. Wait for alarm to trigger
5. You should hear beeping sound and see "RINGING" on display

## Troubleshooting

### Display Not Working
- **Check I2C address**: Some displays use 0x3D instead of 0x3C
  - Change line 38: `#define SCREEN_ADDRESS 0x3D`
- **Check connections**: Verify SDA→GPIO25, SCL→GPIO26
- **Check power**: Ensure display has 3.3V and GND connected
- **Test I2C scanner**: Use I2C scanner sketch to detect display address

### WiFi Not Connecting
- Verify SSID and password are correct
- Ensure WiFi is 2.4GHz (ESP32 doesn't support 5GHz)
- Check WiFi signal strength
- Try moving ESP32 closer to router

### No Sound from Speaker
- **Check I2S module**: Verify all pins are connected correctly
- **Check GPIO19 (SD pin)**: Should be HIGH to enable amplifier
- **Check speaker**: Verify speaker is connected to I2S module output
- **Check volume**: Some I2S modules have gain settings
- **Test with different frequency**: Try changing `ALARM_FREQUENCY` (line 55)

### Time Not Syncing
- Verify WiFi is connected
- Check internet connectivity
- Try different NTP server: `time.nist.gov` or `time.google.com`
- Verify timezone offset is correct for your location

### Compilation Errors
- **"WiFi.h not found"**: Install ESP32 board support
- **"Adafruit_SSD1306.h not found"**: Install Adafruit SSD1306 library
- **"driver/i2s.h not found"**: Ensure ESP32 board is selected in Tools → Board

## Current Features

### Implemented ✅
- WiFi connectivity with automatic connection
- NTP time synchronization
- Real-time clock display with date
- I2S audio output with tone generation
- Alarm state machine (OFF, ARMED, RINGING, SNOOZED, SILENCED)
- Two display screens with auto-toggle
- Alarm triggering at set time
- Beeping alarm sound pattern

### Future Enhancements 🔮
- Physical buttons for:
  - Screen toggle
  - Snooze (1-minute delay)
  - Silence (mute but keep alarm active)
  - Alarm off (completely disable)
- Web interface for setting alarm time
- Multiple alarms
- Custom alarm sounds (MP3/WAV files)
- Alarm persistence (save to EEPROM)
- Brightness control for display
- Volume control for audio

## Pin Summary Reference

| Function | ESP32 GPIO | Connected To |
|----------|-----------|--------------|
| I2S BCLK | GPIO23 | I2S Bit Clock |
| I2S LRC | GPIO18 | I2S Word Select |
| I2S DOUT | GPIO22 | I2S Data In |
| I2S SD | GPIO19 | I2S Shutdown/Enable |
| I2C SDA | GPIO25 | Display SDA |
| I2C SCL | GPIO26 | Display SCL |

## Serial Commands (Future Feature)
Currently, alarm time is set in code. Future versions will support serial commands like:
- `SET_ALARM 07:30` - Set alarm time
- `ALARM_ON` - Enable alarm
- `ALARM_OFF` - Disable alarm
- `STATUS` - Show current status

## Support
If you encounter issues:
1. Check all hardware connections
2. Verify library installations
3. Review Serial Monitor output for error messages
4. Test each component individually (display, WiFi, I2S)
