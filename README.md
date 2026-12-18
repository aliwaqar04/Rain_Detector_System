# Rain Detector – Automatic Window Closing System

An automatic window that **closes when it rains** and **reopens when it has been dry for 10 seconds**.
Built as a physical hardware model **and** as a full software simulation in **Proteus 8**, running the same Arduino firmware.

**Author:** Ali Waqar Zafar · AP Lab, 5th Semester

![Hardware model](Rain_Detector_Labelled.png)

---

## What it does

| Situation | What happens |
|---|---|
| Rain detected | Servo **closes the window**, buzzer **beeps for exactly 3 seconds**, LCD shows `RAIN DETECTED - WINDOW CLOSED` |
| Rain continues | Window stays closed, buzzer stays off (no repeated beeping) |
| Rain stops | LCD shows `DRY - WAITING` with a live countdown `OPEN IN 10 s … 1 s` |
| Dry for 10 s in a row | Servo **reopens the window**, LCD shows `NO RAIN / WINDOW OPEN` |
| Rain returns during the countdown | Reopening is **cancelled**, window stays closed |

---

## What's in this project

### 1. Hardware model
- Cardboard house model with a road base
- Rain sensor plate (copper comb tracks) on the roof
- Arduino board on a breadboard
- Servo motor that opens/closes the window
- 18650 Li-ion cell (3.7 V) as portable power

### 2. Proteus simulation

![Labelled Proteus circuit](docs/Rain_Detector_Labelled.png)

| Component | Proteus part name | Role |
|---|---|---|
| ATmega328P (the chip on the Arduino Uno) | `ATMEGA328P` | Runs the firmware at 16 MHz |
| Potentiometer 10 kΩ | `POT-HG` | Stands in for the rain sensor |
| 16×2 LCD | `LM016L` | Shows the status |
| PWM servo motor | `MOTOR-PWMSERVO` | Acts as the window |
| Buzzer | `BUZZER` (set to 5 V) | 3-second rain alarm |
| Power / Ground terminals | `POWER`, `GROUND` | +5 V and 0 V rails |

> **Why the ATmega328P and not an Arduino board symbol?** The ATmega328P *is* the microcontroller of the Arduino Uno. It's built into every Proteus 8 installation, while Arduino board models need an extra third-party library. The code is normal Arduino code compiled for the Uno, so the behaviour is identical.

### 3. Firmware
- Language: **Arduino C/C++**
- Libraries: `LiquidCrystal`, `Servo` (both come with the Arduino IDE)
- Non-blocking timing with `millis()`, never `delay()`, so the sensor and LCD keep working while timers run
- **Hysteresis** to stop the window flapping near the threshold
- Three-state machine: `WINDOW_OPEN → RAIN_CLOSED → DRY_WAITING → WINDOW_OPEN`

---

## Wiring (pin map)

| From | To (Arduino pin) | ATmega328P pin |
|---|---|---|
| Potentiometer middle pin (wiper) | A0 | PC0 |
| Potentiometer ends | +5V and GND | — |
| AVCC | +5V | AVCC |
| LCD RS | D12 | PB4 |
| LCD E | D11 | PB3 |
| LCD D4 | D5 | PD5 |
| LCD D5 | D4 | PD4 |
| LCD D6 | D3 | PD3 |
| LCD D7 | D2 | PD2 |
| LCD VSS, VEE, RW | GND | — |
| LCD VDD | +5V | — |
| Servo control pin | D9 | PB1 |
| Servo + / − | +5V / GND | — |
| Buzzer + | D8 | PB0 |
| Buzzer − | GND | — |

---

## How it works (the physics)

1. **Conductivity of rainwater:** water bridges the sensor's copper tracks, lowering the resistance between them.
2. **Voltage divider:** that resistance change becomes a voltage change: `Vout = Vcc × R2 / (R1 + R2)`.
3. **ADC:** the microcontroller's 10-bit ADC turns 0–5 V into 0–1023.
   - Reading **≥ 600** (≈ 2.93 V) → **RAIN**
   - Reading **≤ 450** (≈ 2.20 V) → **DRY**
   - In between → keep the last decision (hysteresis)
4. **PWM servo control:** pulse width sets the angle. **1.5 ms = 0° (open)**, **2.0 ms = +90° (closed)**.

All of these values can be changed at the top of `Rain_Detector.ino`.

---

## How to run the Proteus simulation

**Requirements:** Proteus 8 Professional (tested layout made in 8.9).

1. Clone or download this repository.
2. Open `Rain_Detector.pdsprj` in Proteus 8.
3. Double-click the **ATMEGA328P** chip and set:
   - **Program File** → browse to `Rain_Detector.hex` in this folder
   - **Clock Frequency** → `16MHz`
   - **CKDIV8** → `Unprogrammed`
4. Double-click the **BUZZER** and set **Operating Voltage** to `5V`.
5. Click **Play** (bottom-left).
6. Use the potentiometer's arrow buttons:
   - Turn **up** → rain → window closes, buzzer beeps for 3 s
   - Turn **down** → dry → 10 s countdown → window reopens

> The Program File path is saved as a full path on the original PC, so on a new computer you must re-select `Rain_Detector.hex` (step 3).

---

## How to compile the firmware yourself (optional)

The ready-to-use `Rain_Detector.hex` is already included. To rebuild it:

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Open `firmware/Rain_Detector/Rain_Detector.ino`.
3. **Tools → Board → Arduino AVR Boards → Arduino Uno**.
4. **Sketch → Export Compiled Binary** (Ctrl + Alt + S).
5. **Sketch → Show Sketch Folder** and use `Rain_Detector.ino.hex` (not the `with_bootloader` one).

To run it on real hardware, just click **Upload** with the Arduino connected.

---

## Test results

| # | Test | Expected | Result |
|---|---|---|---|
| 1 | Start dry | Window open | Pass |
| 2 | Rain detected | Window closes, buzzer 3 s | Pass (3.000 s) |
| 3 | Rain continues | Stays closed, no repeat beep | Pass |
| 4 | Dry for less than 10 s | Stays closed | Pass |
| 5 | Dry for 10 s | Window reopens | Pass (10.0 s) |
| 6 | Rain during the countdown | Reopening cancelled | Pass |
| 7 | Reading hovering near the threshold | No rapid switching | Pass |

---

## Troubleshooting

| Problem | Fix |
|---|---|
| `AVR: Program property is not defined` | Set the chip's **Program File** to `Rain_Detector.hex` |
| LCD blank or shows black boxes | Check Program File, 16 MHz clock and LCD wiring |
| Everything is very slow | Set **CKDIV8** to `Unprogrammed` |
| Potentiometer does nothing | Wiper must go to **PC0** and **AVCC** must go to +5V |
| No buzzer sound | Set Operating Voltage to `5V`, or swap the buzzer's two wires |
| Servo doesn't move | Control pin goes to **PB1**, + to +5V, − to GND |

---

## Project structure

```
Rain_Detector/
├── Rain_Detector.pdsprj          # Proteus 8 project (schematic)
├── Rain_Detector.hex             # Compiled firmware, load into Proteus
├── firmware/
│   └── Rain_Detector/
│       └── Rain_Detector.ino     # Arduino source code
├── docs/
│   ├── hardware.jpg              # Photo of the physical model
│   └── Rain_Detector_Labelled.png
└── README.md
```

---

## Future improvements
- Rain-intensity display (light / heavy rain)
- Manual override button
- Phone alert over Wi-Fi or GSM

---

Made by **Ali Waqar Zafar**
