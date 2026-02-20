# ESP32 Alarm Clock System - Project Guide

## Hardware Components
- ESP32 WROOM Dev Module (main microcontroller)
- I2S Audio Chip (for audio output)
- Speaker (connected via I2S)
- Display Screen with I2C interface (SSD1306 OLED, 128x64)
- 4x Push Buttons (Screen Toggle, Snooze, Silence, Alarm Off)
- LED Indicator (built-in on GPIO2 or external LED)
- Breadboard and jumper wires

## Core Features

### WiFi & Time Management
Connect to WiFi network to access internet
Retrieve current time from internet time server (NTP)
Maintain accurate time for alarm functionality
Synchronize time periodically to prevent drift

### Alarm Functionality
Set alarm time for triggering audio alert
Trigger alarm at specified time
Support snooze function (restart alarm 1 minute after snooze button pressed)
Support silence function (mute audio but alarm remains active internally)
Support alarm off function (completely disable alarm)
Track alarm state (ringing, snoozed, silenced, off)

### Display Functionality
Implement two display screens/modes
Screen 1: Show current alarm state (off, set, ringing, snoozed, silenced)
Screen 2: Show current time (hours, minutes, seconds)
Toggle between screens using button (future implementation)

### Button Controls ✅ IMPLEMENTED
**Screen Toggle Button (GPIO32)**: Switch between display screens manually
**Snooze Button (GPIO33)**: Stop alarm temporarily, restart after 1 minute
**Silence Button (GPIO34)**: Mute alarm audio while keeping alarm state as "ringing"
**Alarm Off Button (GPIO35)**: Completely turn off the alarm and reset to ARMED state

## GPIO Pin Connections

### I2S Audio Interface
GPIO23 → I2S_BCLK (Bit Clock)
GPIO22 → I2S_DIN (Data In)
GPIO19 → I2S_SD (Serial Data)
GPIO18 → I2S_LRC (Left/Right Clock / Word Select)

### I2C Display Interface
GPIO25 → SDA (Serial Data Line)
GPIO26 → SCL (Serial Clock Line)

### Button Inputs
Screen Toggle Button → GPIO32
Snooze Button → GPIO33
Silence Button → GPIO27
Alarm Off Button → GPIO14

### LED Indicator
LED Indicator → GPIO2 (built-in LED on most ESP32 boards)
- OFF: Alarm is OFF or ARMED
- FLASHING: Alarm is RINGING
- ON: Alarm is SNOOZED or SILENCED

## Technical Requirements
Use ESP32 Arduino framework for development
Implement WiFi connection management with reconnection logic
Use NTP (Network Time Protocol) for time synchronization
Implement I2S audio driver for speaker output
Implement I2C communication for display control
Create state machine for alarm states (off, armed, ringing, snoozed, silenced)
Implement non-blocking timer for snooze functionality (1 minute delay)
Handle button debouncing for reliable input detection
Implement display refresh logic for both screen modes
Store alarm settings in non-volatile memory (optional for persistence)

## Software Architecture Components
WiFi connection module
NTP time client module
I2S audio playback module
I2C display driver module
Alarm state machine
Button input handler with debouncing
Display screen manager (multi-screen support)
Main loop coordinator

## Development Phases
Phase 1: WiFi connection and NTP time retrieval
Phase 2: Display screen implementation (time display)
Phase 3: I2S audio setup and test tone playback
Phase 4: Alarm logic and state machine
Phase 5: Display alarm state screen
Phase 6: Button integration (screen toggle, snooze, silence, off)
Phase 7: Testing and refinement
