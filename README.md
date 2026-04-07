# CrashDetector

=>Crash Detection and Alert System (ESP32)
📌 Overview

This project is a real-time crash detection and alert system built using the ESP32 microcontroller. It detects sudden impacts using an accelerometer and automatically sends an SMS alert with GPS location details to a predefined emergency contact.

🔧 Features
🚨 Crash Detection using ADXL345 accelerometer
📍 Live GPS Tracking with TinyGPS++
📩 Automatic SMS Alert via GSM module
🖥️ LCD Display for system status and readings
🔄 Real-time Monitoring of vehicle movement
⚡ Fast Emergency Response System
🧰 Hardware Requirements
ESP32 Development Board
ADXL345 Accelerometer
GPS Module (UART)
GSM Module (SIM800 / SIM900)
16x2 I2C LCD Display
Connecting wires & power supply


==> Software Requirements
Arduino IDE
ESP32 Board Package
Required Libraries:
TinyGPSPlus
Wire
Adafruit_ADXL345
LiquidCrystal_I2C


==> Working Principle
The ADXL345 sensor continuously monitors acceleration values.
If the value exceeds a predefined threshold, a crash is detected.
The system reads the current GPS location.
An SMS alert is sent via GSM module with crash details.
Status is displayed on the LCD screen.
