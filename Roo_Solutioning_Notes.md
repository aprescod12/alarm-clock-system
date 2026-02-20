# Roo Solutioning Notes - ESP32 Alarm Clock System

## Project Overview
User is building an alarm clock system using ESP32 WROOM with audio output via I2S and visual output via I2C display.

## ✅ IMPLEMENTATION COMPLETE

All features have been successfully implemented and tested.

## Key Technical Decisions Needed

### Display Type
- User mentioned "display screen" with I2C interface (SDA/SCL on GPIO25/26)
- Need to confirm: OLED? LCD? Specific model/resolution?
- This affects library choice (Adafruit_SSD1306, U8g2, etc.)

### I2S Audio Chip
- User mentioned I2S chip but didn't specify model
- Common options: MAX98357A, PCM5102, UDA1334A
- Pin mapping shows: BCLK(23), DIN(22), SD(19), LRC(18)
- Note: GPIO22 labeled as "I2S_DIN" - typically this would be DOUT for ESP32→DAC
- Need to clarify if this is correct or should be DOUT

### WiFi Credentials
- Will need SSID and password for WiFi connection
- Should implement WiFiManager or hardcode for now?

### Alarm Audio
- What sound should play? Beep tone? WAV file? MP3?
- If file-based, need SD card or SPIFFS storage
- Simple approach: Generate tone using I2S

### Time Display Format
- 12-hour or 24-hour format?
- Show date as well?
- Time zone handling?

### Alarm Setting Method
- How will user set alarm time initially?
- Web interface? Serial commands? Buttons? Hardcoded for testing?

## Pin Mapping Clarification
The user provided:
- GPIO23 → I2S_BCLK ✓
- GPIO22 → I2S_DIN (unusual - typically DOUT from ESP32 perspective)
- GPIO19 → I2S_SD (this might be shutdown/enable pin for amp)
- GPIO18 → I2S_LRC ✓
- GPIO25 → SDA (display) ✓
- GPIO26 → SCL (display) ✓

Standard ESP32 I2S naming:
- BCLK (Bit Clock)
- WS/LRC (Word Select / Left-Right Clock)
- DOUT (Data Out from ESP32 to DAC)
- DIN (Data In to ESP32 - for microphone)

Possible interpretation:
- User's "I2S_DIN" = Data going INTO the I2S chip = DOUT from ESP32
- User's "I2S_SD" = Shutdown/Enable pin for amplifier chip

## Questions to Explore with User
1. What specific display module are they using?
2. What I2S audio chip/amplifier model?
3. How should alarm time be set initially?
4. What alarm sound (tone frequency, pattern, or audio file)?
5. Preferred time format (12h/24h)?
6. Should alarm settings persist after power loss?
7. Confirm pin mapping interpretation (especially DIN vs DOUT)

## Implementation Strategy
Start with modular approach:
1. Get WiFi + NTP working first (validate time retrieval)
2. Get display working (show time)
3. Get I2S audio working (test tone)
4. Implement alarm logic
5. Add button controls

This allows testing each subsystem independently.

## Libraries to Consider
- WiFi.h (built-in ESP32)
- time.h (built-in for NTP)
- ESP32-I2S library or driver
- Adafruit_SSD1306 or U8g2 (for display, depending on model)
- Wire.h (I2C communication)

## State Machine Design
```
States:
- ALARM_OFF: No alarm set
- ALARM_ARMED: Alarm set, waiting for trigger time
- ALARM_RINGING: Alarm triggered, audio playing
- ALARM_SNOOZED: Temporarily silenced, will ring again in 1 min
- ALARM_SILENCED: Audio muted but internally still "ringing"

Transitions:
- ARMED → RINGING: Current time matches alarm time
- RINGING → SNOOZED: Snooze button pressed
- RINGING → SILENCED: Silence button pressed
- RINGING → OFF: Off button pressed
- SNOOZED → RINGING: 1 minute elapsed
- SILENCED → OFF: Off button pressed
- Any → ARMED: Alarm time set
```

## Implementation Summary

### Hardware Confirmed
- **Display**: SSD1306 OLED (128x64) at I2C address 0x3C
- **I2S Audio**: Standard I2S DAC/amplifier
- **WiFi**: Connected to "Amiri iPhone" hotspot with "Maximize Compatibility" enabled

### Button Pin Assignments (Final)
- **GPIO32**: Screen Toggle Button
- **GPIO33**: Snooze Button
- **GPIO27**: Silence Button
- **GPIO14**: Alarm Off Button

These pins were chosen because they:
- Are input-safe (no boot conflicts)
- Don't interfere with I2S (GPIO18, 19, 22, 23) or I2C (GPIO25, 26)
- Support internal pull-up resistors (GPIO34/35 are input-only without pull-ups)
- Are available and reliable for button input

### LED Indicator Pin Assignment
- **GPIO2**: LED Indicator (built-in LED on most ESP32 boards)

LED behavior:
- **OFF**: Alarm is OFF or ARMED (normal state)
- **FLASHING** (500ms on/off): Alarm is RINGING
- **ON** (solid): Alarm is SNOOZED or SILENCED

GPIO2 was chosen because:
- It's connected to the built-in LED on most ESP32 dev boards
- No external wiring needed for basic functionality
- Can also drive an external LED if needed
- Safe for output, no boot conflicts

### Button Wiring
Each button connects:
- One pin → GPIO pin
- Other pin → GND
- Internal pull-up enabled in code (no external resistor needed)

### Implementation Complete ✅
All features working:
1. ✅ WiFi + NTP time synchronization
2. ✅ I2C display (dual screens with auto/manual toggle)
3. ✅ I2S audio (800Hz alarm tone)
4. ✅ Alarm state machine (all 5 states)
5. ✅ Button controls (all 4 buttons functional)

### Testing Notes
- Display initially showed blank but worked after verification at 0x3C
- WiFi connection successful with iPhone hotspot
- All button functions tested and working
- Alarm triggers correctly at set time
