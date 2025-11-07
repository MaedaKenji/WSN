#include <SoftwareSerial.h>

const int ldrPin = 33;     // Pin analog ESP32
const int vccPin = 27;     // GPIO sebagai "3.3V" untuk LDR
const int xbeeTx = 17;     // TX dari ESP32 ke RX XBee
const int xbeeRx = 16;     // RX dari ESP32 ke TX XBee

SoftwareSerial xbeeSerial(xbeeRx, xbeeTx); // RX, TX

void setup() {
  Serial.begin(115200);
  xbeeSerial.begin(9600);  // Sesuai dengan receiver
  
  pinMode(vccPin, OUTPUT);
  digitalWrite(vccPin, HIGH); // Nyalakan "3.3V"
}

void loop() {
  int ldrValue = analogRead(ldrPin); // Baca nilai LDR (0-4095)
  
  // Contoh konversi: kita pakai nilai LDR sebagai "T", dan dummy untuk "H" dan "D"
  String message = "<LDR:" + String(ldrValue)+ ">"; // Contoh lengkap
  
  // Kirim ke serial dan ke XBee
  Serial.println("Mengirim: " + message);
  xbeeSerial.println(message);
  
  delay(1000); // Kirim setiap 1 detik
}
