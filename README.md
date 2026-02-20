# ESP32 Alarm Clock System

A fully functional alarm clock system built with ESP32 WROOM, featuring WiFi time synchronization, I2S audio output, OLED display, and physical button controls.

## 🎯 Features

- ✅ **WiFi Connectivity** - Connects to WiFi for internet time
- ✅ **NTP Time Sync** - Accurate time from internet servers
- ✅ **OLED Display** - 128x64 SSD1306 showing time and alarm status
- ✅ **I2S Audio** - High-quality alarm sound output
- ✅ **Button Controls** - 4 physical buttons for full control
- ✅ **Smart Alarm States** - OFF, ARMED, RINGING, SNOOZED, SILENCED
- ✅ **Dual Display Screens** - Auto-toggle or manual switch between views

## 📋 Quick Start

1. **Hardware Setup**
   - Connect display to GPIO25 (SDA) and GPIO26 (SCL)
   - Connect I2S audio to GPIO23, 22, 19, 18
   - Connect 4 buttons to GPIO32, 33, 27, 14
   - See [`BUTTON_WIRING_GUIDE.md`](BUTTON_WIRING_GUIDE.md) for details

2. **Software Setup**
   - Install Arduino IDE with ESP32 support
   - Install Adafruit_GFX and Adafruit_SSD1306 libraries
   - Update WiFi credentials in code (lines 28-29)
   - Upload [`alarmclock_system_feb19a.ino`](alarmclock_system_feb19a.ino)

3. **Configuration**
   - Set alarm time in code (lines 50-51)
   - Adjust timezone if needed (line 33)
   - Customize alarm frequency (line 63)

## 📚 Documentation

| Document | Description |
|----------|-------------|
| [`PROJECT_GUIDE.md`](PROJECT_GUIDE.md) | Complete project requirements and specifications |
| [`SETUP_INSTRUCTIONS.md`](SETUP_INSTRUCTIONS.md) | Detailed setup and installation guide |
| [`Roo_Solutioning_Notes.md`](Roo_Solutioning_Notes.md) | Technical implementation notes |

## 🔌 Hardware Connections

### I2S Audio
```
GPIO23 → BCLK (Bit Clock)
GPIO22 → DOUT (Data Out)
GPIO19 → SD (Shutdown/Enable)
GPIO18 → LRC (Word Select)
```

### I2C Display (SSD1306)
```
GPIO25 → SDA (Serial Data)
GPIO26 → SCL (Serial Clock)
```

### Buttons
```
GPIO32 → Screen Toggle
GPIO33 → Snooze
GPIO27 → Silence
GPIO14 → Alarm Off
```

### LED Indicator
```
GPIO2 → LED (built-in or external)
  OFF = Alarm OFF/ARMED
  FLASHING = Alarm RINGING
  ON = Alarm SNOOZED/SILENCED
```

## 🎮 Button Functions

| Button | Function | When Active |
|--------|----------|-------------|
| **Screen Toggle** | Switch between time/alarm screens | Anytime |
| **Snooze** | Pause alarm for 1 minute | When ringing |
| **Silence** | Mute audio, keep alarm active | When ringing |
| **Alarm Off** | Turn off alarm completely | When ringing/snoozed/silenced |

## 📱 Display Screens

### Screen 1: Time Display
- Current time (HH:MM:SS)
- Current date
- Alarm setting

### Screen 2: Alarm Status
- Alarm time
- Current state (OFF/ARMED/RINGING/SNOOZED/SILENCED)
- Additional info (snooze countdown, etc.)

## 🔧 Customization

### Change Alarm Time
Edit lines 50-51 in [`alarmclock_system_feb19a.ino`](alarmclock_system_feb19a.ino:50):
```cpp
#define ALARM_HOUR     7   // 24-hour format (0-23)
#define ALARM_MINUTE   0   // Minutes (0-59)
```

### Change Timezone
Edit line 33:
```cpp
const long GMT_OFFSET_SEC = -5 * 3600;  // EST = -5, PST = -8, etc.
```

### Change Alarm Sound
Edit line 63:
```cpp
#define ALARM_FREQUENCY 800   // Hz (try 440, 800, 1000, etc.)
```

### Change Screen Toggle Speed
Edit line 59:
```cpp
#define SCREEN_TOGGLE_INTERVAL 5000  // milliseconds
```

## 🛠️ Troubleshooting

### Display Not Working
- Verify I2C address is 0x3C (or try 0x3D)
- Check SDA/SCL connections
- Ensure 3.3V power supply

### WiFi Not Connecting
- Verify SSID and password are correct
- Ensure 2.4GHz WiFi (ESP32 doesn't support 5GHz)
- Check "Maximize Compatibility" on iPhone hotspot

### No Sound
- Verify I2S connections
- Check GPIO19 (SD pin) is HIGH
- Test speaker connection
- Try different alarm frequency

### Buttons Not Responding
- Check wiring to correct GPIO pins
- Verify GND connections
- Test buttons with multimeter
- Check Serial Monitor for debug messages

## 📊 System States

```
ALARM_OFF ──────────────────────────────────┐
                                             │
ALARM_ARMED ←────────────────────────────────┤
    │                                        │
    │ (time matches)                         │
    ↓                                        │
ALARM_RINGING ──────────────────────────────┤
    │         │           │                  │
    │ snooze  │ silence   │ off              │
    ↓         ↓           ↓                  │
SNOOZED   SILENCED ───────────────────────────┘
    │
    │ (1 min)
    ↓
RINGING
```

## 🔋 Power Requirements

- **ESP32**: 5V via USB or 3.3V regulated
- **Display**: 3.3V (typically draws 20-30mA)
- **I2S Amp**: 3.3V or 5V (check your module)
- **Total**: ~500mA recommended for stable operation

## 📦 Required Libraries

- **WiFi.h** - Built-in ESP32
- **Wire.h** - Built-in ESP32
- **time.h** - Built-in ESP32
- **driver/i2s.h** - Built-in ESP32
- **Adafruit_GFX** - Install via Library Manager
- **Adafruit_SSD1306** - Install via Library Manager

## 🎓 Learning Resources

- [ESP32 Documentation](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/)
- [Adafruit SSD1306 Guide](https://learn.adafruit.com/monochrome-oled-breakouts)
- [I2S Audio Guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/i2s.html)

## 📝 License

This project is open source and available for educational and personal use.

## 🤝 Contributing

Feel free to fork, modify, and improve this project!

## 📧 Support

For issues or questions, refer to the troubleshooting section in [`SETUP_INSTRUCTIONS.md`](SETUP_INSTRUCTIONS.md).

---

**Built with ❤️ using ESP32**
