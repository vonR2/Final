# Programming 3 (`243-CD3-HR`) — Smart Authentication System

---

## 1. Student Information

| Field | Details |
| :--- | :--- |
| **Student Name** | `Mikailou S.` |
| **Course & Semester** | Programming 3 (`243-CD3-HR`) — Fall 2026 |
| **Board & Framework** | ESP32-S3-DevKitC-1 (ESP-IDF in VS Code, C / FreeRTOS) |

---

## 2. Project Overview

This project is a Smart Authentification System built on a ESP32-S3. The system uses multi-file HAL to drive each part of the project divided in 3 sections, main.c - main(Continuously running code), io_hal - I2C related functions(MPU-6050, LCD display), and i2c_devices - I/O devices(4x4 Keypad, RGB LED). the 4-digit keypad takes the PIN and an RGB LED is used to show the current state of the system; Blue means its ready for input, Red means access was denied and Green means access was granted. The MPU-6050 is connected to the 3.3V side of the I2C line SDA/SCL(GPIO 37/38) which is shared by the LCD1602 on the 5V side, with two N-channel 2N7000 MOSFET level shifters between the 3.3V and 5V sides to drive the binary logic. When the correct pin is entered, the LCD and serial monitor show the live MPU6050 readings of acceleration, gyroscope and temperature.

---

## 3. Hardware Components & GPIO Pinout

Fill in the exact GPIO pins you used on your ESP32-S3-DevKitC-1:

| Component | Pin / Signal | ESP32-S3 GPIO | Power / Notes |
| :--- | :--- | :--- | :--- |
| **Shared I²C Bus** | SDA (3.3 V side) | `GPIO 38` | Shared by MPU-6050 (`0x68`) & 2N7000 Level Shifter (`SDA_3V3`) |
| **Shared I²C Bus** | SCL (3.3 V side) | `GPIO 37` | Shared by MPU-6050 (`0x68`) & 2N7000 Level Shifter (`SCL_3V3`) |
| **MPU-6050 (I²C)** | VCC / GND | — | `3.3 V` / `GND` (Address: `0x68`, AD0 → GND) |
| **LCD1602 (I²C)** | VCC / GND / SDA_5V / SCL_5V | via 2N7000 | `5 V` (5Vin pin, IN-OUT pad bridged) / `GND` (Address: `0x27`) |
| **2N7000 Level Shifter** | 2× 2N7000 + 4× 10 kΩ | `GPIO 38 / 37` | Gate → `3.3 V`, Source → `3.3 V` side, Drain → `5 V` side |
| **RGB LED** | Red | `GPIO 12` | 220–330 Ω resistor (`Common Anode`, common → 3.3 V, LOW = ON) |
| **RGB LED** | Green | `GPIO 13` | 220–330 Ω resistor |
| **RGB LED** | Blue | `GPIO 14` | 220–330 Ω resistor |
| **4×4 Keypad** | Row 1 – Row 4 | `GPIO 18, 17, 16, 15` | Outputs, driven LOW one at a time (keypad connector pins 8–5) |
| **4×4 Keypad** | Col 1 – Col 4 | `GPIO 7, 6, 5, 4` | Inputs with internal pull-ups (keypad connector pins 4–1) |

---

## 4. Firmware Architecture (Multi-File HAL)

Briefly list the `.h` and `.c` files inside your `main/` folder and what each module handles:

- `main/main.c` — `Drives the system startup, main loop, PIN verification and the Idle / Access Granted / Access Denied / Clear states with their LCD and LED timing.`
- `main/[keypad_hal.h / .c]` — `Contains the 4×4 keypad GPIO initialization, row/column scanning with debounce (one key per press), and RGB LED colour helpers (Red, Green, Blue, Clear).`
- `main/[i2c_devices.h / .c]` — `This file initializes the shared I²C master on GPIO 38/37, bus scan, MPU-6050 wake-up and 14-byte information read (Accel, Gyro, Temp), and the LCD1602 driver`
- `main/CMakeLists.txt` — Registers all `.c` source files for ESP-IDF compilation.

---

## 5. Circuit Photo

![Working Breadboard Circuit]**`(images/20261213_185348.jpg)

---

## 6. Working Project Demo Video

(https://github.com/user-attachments/assets/e455aaa6-8690-4688-a7b0-a24b120ece84)

---

## 7. How to Build & Flash

1. Open this project folder in **VS Code** with the **ESP-IDF Extension**.
2. Set target to **`esp32s3`**.
3. Run **Build**, **Flash**, and **Monitor** (`idf.py build flash monitor`).

---

## 8. Quick Test Summary & Reflection

- **Tests Passed:** `Every test was passed, see further detailed information in 'Student_Project_Worksheet_Fall2026' in LEA submissions.`
- **Biggest Challenge Solved:** `The biggest challenged I encountered while building this project was the Keypad. It would print the wrong characters on the LCD display and no matter how much I tried to change the GPIO layout the wrong character would still be detected. So, I printed each GPIO pair of the keypad('2' = rows: GPIO18, columns: GPIO6) and used that information to re-code its logic using a table I found online of the same model of keypad with the correct ascending/descending GPIO pinouts on the ESP32.`
- **Key Takeaway:** `What I can takeaway from this is that splitting firmare into a multi-file HAL structure is really good for troubleshooting since I could finish one file handling I2C logic and only test that file on its own before adding everything into main which saved some headache from working on one big file.  Another is the MOSSFET level shifting using the 2N7000 and, the fact that you can connect two different devices on a I2C wire despite operating at different voltages by using pull ups on each side with a common ground.`
