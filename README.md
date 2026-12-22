# 💧 IoT-Based Smart Water Quality Monitoring System

An ESP32 system that measures **temperature, TDS and turbidity** of water, shows the result on an LCD, raises an alert for impure water and sends readings to **ThingSpeak**.

![Working prototype](images/prototype.jpg)

## ✨ Features
- Live readings on a 16x2 I2C LCD
- Green LED for pure, red LED and buzzer for impure
- Temperature-compensated TDS
- Cloud graphs on ThingSpeak (every 20 s)
- Local alerts keep working without Wi-Fi

## 🧰 Components
| Component | Qty |
|---|---|
| ESP32 DevKit V1 | 1 |
| TDS sensor (Keyestudio TDS Meter V1.0) | 1 |
| Turbidity sensor module | 1 |
| Temperature probe (10 kΩ NTC, 2-wire) | 1 |
| 16x2 LCD with I2C backpack | 1 |
| Green LED, red LED, buzzer | 1 each |
| Resistors: 10 kΩ (2), 20 kΩ (1), 220 Ω (2) | 5 |
| Breadboard, jumper wires, USB cable | - |

## 🔌 Pin Connections
| Part | Part pin | Connects to |
|---|---|---|
| TDS sensor | A / + / − | GPIO 34 / 3V3 / GND |
| Turbidity sensor | AO | 10 kΩ → GPIO 35, then 20 kΩ from GPIO 35 → GND |
| Turbidity sensor | VCC / GND | VIN (5 V) / GND |
| Temperature probe | Wire 1 | GPIO 32, plus 10 kΩ from GPIO 32 → 3V3 |
| Temperature probe | Wire 2 | GND |
| Green LED | Anode | GPIO 27 through 220 Ω (cathode → GND) |
| Red LED | Anode | GPIO 26 through 220 Ω (cathode → GND) |
| Buzzer | + / − | GPIO 25 / GND |
| LCD | SDA / SCL | GPIO 21 / GPIO 22 |
| LCD | VCC / GND | VIN (5 V) / GND |

![Circuit schematic](images/schematic.png)

## 🧱 Block Diagram
```mermaid
flowchart LR
    TDS[TDS sensor] --> ESP[ESP32]
    TUR[Turbidity sensor] --> ESP
    TMP[Temperature probe] --> ESP
    ESP --> LCD[16x2 LCD]
    ESP --> IND[LEDs and buzzer]
    ESP --> WIFI[Wi-Fi] --> TS[(ThingSpeak)]
```

## 🔁 System Flowchart
```mermaid
flowchart TD
    A([Start]) --> B[Initialise pins, LCD and Wi-Fi]
    B --> C[Read temperature, TDS and turbidity]
    C --> D{"TDS > 500 ppm OR turbidity < 2.0 V?"}
    D -- Yes --> E["IMPURE: red LED and buzzer ON"]
    D -- No --> F["PURE: green LED ON"]
    E --> G[Update LCD and Serial Monitor]
    F --> G
    G --> H[Upload to ThingSpeak if due]
    H --> I[Wait 1 s]
    I --> C
```

## ☁️ ThingSpeak Upload
```mermaid
flowchart TD
    A([Upload step]) --> B{20 s passed?}
    B -- No --> R([Return])
    B -- Yes --> C{Wi-Fi connected?}
    C -- No --> R
    C -- Yes --> D[Send fields 1 to 4] --> R
```
Fields: 1 Temperature, 2 TDS, 3 Turbidity voltage, 4 Status (1 = impure).

## 🚀 How to Run
1. Install the ESP32 board package in Arduino IDE, and the **LiquidCrystal I2C** library.
2. Create a ThingSpeak channel with 4 fields and copy its Write API Key.
3. Create `secrets.h` next to the `.ino` file:
   ```cpp
   const char* WIFI_SSID     = "YOUR_WIFI_NAME";
   const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
   const char* API_KEY       = "YOUR_WRITE_API_KEY";
   ```
4. Select **ESP32 Dev Module** (or DOIT ESP32 DEVKIT V1), upload, and open the Serial Monitor at 115200.

## ⚠️ Limitations
This is an academic prototype. It does not detect bacteria or chemicals and does not replace laboratory testing. The turbidity limit is a voltage threshold, not calibrated in NTU.

## 🔮 Future Scope
pH and dissolved oxygen sensors, mobile or SMS alerts, NTU calibration, PCB and waterproof enclosure, solar power.

## 👩‍💻 Team
Aastha Pandya, Chinki Sharma, Megha Manote, Urvashi Kushwah
ECE, Acropolis Institute of Technology & Research, Indore

**Guide:** Prof. Shivani Arya · **Industry Expert:** Mr. Rajesh Murthy
