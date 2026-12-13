# Card-Based Student Attendance System

CF216 - Data Structures using C++ (Team Project)

## Description
A desktop application (C++ / Qt) that records student attendance using cards. An ESP32 reads the card and sends its UID to the application over USB serial. The application finds the student, records the attendance once per day and shows the result on screen.

## Features
- Register and manage students and link each one to a card
- Automatic attendance with date and time
- Detects unregistered cards and repeated scans
- Today's attendance list with CSV export
- Data stored locally in SQLite

## Team Members

| # | Student Name | University ID |
|---|--------------|---------------|
| 1 | Moustafa Abu Bakr | 25030256 |
| 2 | Mohamed Khaled    | 25030437 |
| 3 | Malak Hosseiny    | 25030355 |

## Requirements
- Qt 5 or 6 with the Widgets, Serial Port and SQL modules
- Qt Creator
- ESP32 board, MFRC522 RFID reader, student cards and USB cable
- Green LED, red LED and buzzer
- Arduino IDE with the **MFRC522** library and ESP32 board support

## Wiring

| Part      | ESP32 Pin |
|-----------|-----------|
| RC522 SDA | GPIO 5    |
| RC522 SCK | GPIO 18   |
| RC522 MOSI| GPIO 23   |
| RC522 MISO| GPIO 19   |
| RC522 RST | GPIO 22   |
| RC522 VCC | 3.3V      |
| RC522 GND | GND       |
| Green LED | GPIO 26   |
| Red LED   | GPIO 27   |
| Buzzer    | GPIO 25   |

## How to Run
1. Download the repository (**Code > Download ZIP**) and extract it.
2. Open the ESP32 code in Arduino IDE, select the board and port, and click **Upload**.
3. **Close the Serial Monitor**, otherwise the application cannot open the port.
4. Open the project file (`.pro` or `CMakeLists.txt`) in Qt Creator.
5. Click **Build**, then **Run**.
6. Choose the COM port and click **اتصال** (Connect). The baud rate is 115200.
7. In the **الطلاب** (Students) tab, click **اقرأ من الكارت** (Read card), scan a card, fill in the student data and click **حفظ** (Save).
8. In the **الحضور** (Attendance) tab, scan the card to record attendance.
