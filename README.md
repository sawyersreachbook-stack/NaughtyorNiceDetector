# Naughty or Nice? Holiday Scanner

An interactive Arduino Mega 2560 holiday display that scans visitors when they wave a hand within 6 inches of an ultrasonic sensor, randomly assigns them to the **Nice List** or **Naughty List**, and plays a matching musical hook and 8×8 LED matrix animation.

![Holiday Scanner Printable Sign](printable-sign/holiday_scanner_sign.jpg)

## Features
- **Close-Range Trigger (`HC-SR04`):** Ignores busy hallway foot traffic and triggers on a single hand wave within 15 cm (~6 inches).
- **Nice List Reaction:** Displays `NICE LIST! / Merry Christmas!`, pulses a pixel-art heart on the 8×8 LED matrix, and plays *"I Want a Hippopotamus for Christmas"*.
- **Naughty List Reaction:** Displays `NAUGHTY LIST! / You're A Mean 1!`, flashes a pixel-art `X` on the 8×8 LED matrix, and plays *"You're a Mean One, Mr. Grinch"*.
- **Printable Sign:** Includes a black-and-white vintage holiday sign in `printable-sign/` ready for standard letter printing.

## Hardware Required
- Elegoo Mega 2560 (or Arduino Mega 2560)
- `HC-SR04` Ultrasonic Distance Sensor
- `LCD1602` 16×2 Character Display (parallel interface) + 10kΩ potentiometer (for contrast) + 220Ω resistor (for backlight)
- `MAX7219` 8×8 LED Matrix Module
- Passive Piezo Buzzer
- Breadboard and jumper wires

## Wiring & Pinout

| Component | Module Pin | Mega 2560 Pin | Notes |
| :--- | :--- | :--- | :--- |
| **Passive Buzzer** | `+` (Signal) | `D8` | `-` to `GND` |
| **HC-SR04 Ultrasonic** | `Trig` | `D2` | `VCC` to `5V`, `GND` to `GND` |
| **HC-SR04 Ultrasonic** | `Echo` | `D3` | |
| **MAX7219 Matrix** | `DIN` | `D11` | `VCC` to `5V`, `GND` to `GND` |
| **MAX7219 Matrix** | `CLK` | `D12` | |
| **MAX7219 Matrix** | `CS` | `D10` | |
| **LCD1602** | `RS` | `D22` | `VSS`/`RW`/`K` to `GND`, `VDD` to `5V` |
| **LCD1602** | `E` | `D23` | `V0` to 10kΩ pot wiper, `A` to `5V` via 220Ω |
| **LCD1602** | `D4` | `D24` | |
| **LCD1602** | `D5` | `D25` | |
| **LCD1602** | `D6` | `D26` | |
| **LCD1602** | `D7` | `D27` | |

## Required Libraries
Install via the Arduino IDE **Library Manager** (`Sketch → Include Library → Manage Libraries...`):
- **LiquidCrystal** (built-in)
- **LedControl** by Eberhard Fahle

## Setup & Customization
1. Open `firmware/naughty_or_nice_scanner/naughty_or_nice_scanner.ino` in the Arduino IDE.
2. Select **Tools → Board → Arduino Mega or Mega 2560** and your COM port, then click **Upload**.
3. Optional tuning constants at the top of the sketch:
   - `TRIGGER_DISTANCE_CM` (default `15`): Detection range in centimeters.
   - `HIPPO_TEMPO_SCALE` (default `1.35`) & `GRINCH_TEMPO_SCALE` (default `0.4`): Independent playback speeds for each melody.
