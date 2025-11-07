# Wireless Sensor Network Room Monitoring (WSN)

This project implements a **Wireless Sensor Network (WSN)** to monitor **temperature**, **humidity**, and **distance** using multiple sensor nodes that transmit data wirelessly to a receiver node. The receiver displays the data in real time on an **I2C 16x2 LCD** using **XBee** communication modules.

> Bahasa Indonesia: Sistem ini memantau **suhu**, **kelembapan**, dan **jarak** menggunakan beberapa node sensor yang mengirim data secara nirkabel ke satu node penerima berbasis Arduino dan XBee, lalu menampilkannya di LCD I2C 16x2.:contentReference[oaicite:1]{index=1}

---

## 📹 Demo Video

You can watch a short demo of the system here:

👉 **YouTube:** https://youtube.com/shorts/hROcW-kzTtg

---

## 🔧 System Overview

The system consists of:

- **Sensor Nodes (Senders)**  
  - Arduino Uno  
  - DHT11 (temperature & humidity sensor)  
  - Ultrasonic sensor HC-SR04 (distance)  
  - XBee Series 1 (wireless communication)

- **Receiver Node**
  - Arduino Uno  
  - XBee Series 1  
  - LCD I2C 16x2 display  

Each sensor node reads environmental data and sends it wirelessly via XBee to the receiver node. The receiver parses the incoming data and shows it in real time on the LCD display.:contentReference[oaicite:2]{index=2}

---

## 🧱 Features

- Wireless monitoring of:
  - 🌡️ **Temperature**  
  - 💧 **Humidity**  
  - 📏 **Distance**
- Real-time data display on **LCD I2C 16x2**
- Simple and extensible **Wireless Sensor Network** architecture
- Uses **XBee** modules for reliable short-range communication:contentReference[oaicite:3]{index=3}

---

## 🧩 Hardware Components

### Sensor Node (per node)

- 1× Arduino Uno  
- 1× DHT11 temperature & humidity sensor  
- 1× Ultrasonic sensor HC-SR04  
- 1× XBee Series 1 module  
- Jumper wires & breadboard  

### Receiver Node

- 1× Arduino Uno  
- 1× XBee Series 1 module  
- 1× LCD I2C Display 16x2  
- Jumper wires & breadboard:contentReference[oaicite:4]{index=4}

---

## 🔌 Wiring Overview

> Note: Pin assignments below are examples. Adjust according to your wiring and update the code if necessary.

### Sensor Node

- **DHT11**
  - VCC → 5V  
  - GND → GND  
  - DATA → D2 (example)

- **HC-SR04**
  - VCC → 5V  
  - GND → GND  
  - TRIG → D3  
  - ECHO → D4  

- **XBee Module**
  - VCC → 3.3V (or external 3.3V regulator depending on your module)  
  - GND → GND  
  - TX → Arduino RX (SoftwareSerial RX pin, e.g. D11)  
  - RX → Arduino TX (SoftwareSerial TX pin, e.g. D10)

### Receiver Node

- **XBee Module**
  - VCC → 3.3V  
  - GND → GND  
  - TX → Arduino RX (SoftwareSerial RX pin, e.g. D11)  
  - RX → Arduino TX (SoftwareSerial TX pin, e.g. D10)

- **LCD I2C 16x2**
  - VCC → 5V  
  - GND → GND  
  - SDA → A4  
  - SCL → A5:contentReference[oaicite:5]{index=5}

---

## 🧮 Data Format

Sensor nodes send data to the receiver in a formatted string, for example:

```text
<T:25.0C H:60% D:120cm>
