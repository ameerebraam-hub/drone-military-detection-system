# Drone and Military Detection System
Multi-sensor IoT perimeter monitoring and early-warning prototype (CET291, SUT, 2026/2027).
Supervisor: Dr. Alyaa Abdo Hamza. Team Leader: Abram Amir Gamil.

> Educational bench prototype. It is not a validated drone-detection system; alerts need human verification.
> Status: initial firmware, not yet tested on the hardware.

## How it works
Arduino UNO R3 reads the sensors, decides NORMAL / WARNING / ALERT and drives the TFT and buzzer.
ESP32 uploads six fields to ThingSpeak: distance, sound, IR, vibration, LDR, state.
ALERT = IR beam broken, or two or more triggers. WARNING = one trigger.

## Wiring (provisional)
| Part | UNO pin |
|---|---|
| HC-SR04 TRIG / ECHO | D2 / D3 |
| IR, vibration, servo, buzzer | D4, D5, D6, D7 |
| TFT RST, DC, CS, MOSI, SCK | D8, D9, D10, D11, D13 |
| Sound, LDR | A0, A1 |
| Serial RX, TX | A2, A3 |

A3 goes to ESP32 GPIO16 **through a 5 V to 3.3 V level shifter**. Share all grounds; power the servo separately.

## Setup
1. Install the Arduino libraries *Adafruit GFX* and *Adafruit ST7735*, and the ESP32 board package.
2. In `esp32_gateway`, copy `secrets_example.h` to `secrets.h` and fill it in.
3. Upload each sketch to its board, then calibrate the thresholds at the top of the UNO sketch.
