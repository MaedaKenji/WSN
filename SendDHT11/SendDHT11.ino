#include <SoftwareSerial.h>
#include <DHT.h>

// === Konfigurasi Pin ===
#define DHTPIN 6
#define DHTTYPE DHT11
#define TRIG_PIN 9
#define ECHO_PIN 8

// === Inisialisasi ===
SoftwareSerial XBee(10, 11); // RX=10, TX=11
DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);
  XBee.begin(9600);
  dht.begin();

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  randomSeed(analogRead(0));

  Serial.println("Mulai membaca sensor DHT11, Ultrasonik, dan kirim via XBee...");
}

void loop() {
  delay(2000); // Delay wajib untuk DHT11

  // ==== Baca Sensor DHT11 ====
  float suhu = dht.readTemperature();
  float kelembaban = dht.readHumidity();

  if (isnan(suhu) || isnan(kelembaban)) {
    Serial.println("Gagal membaca dari sensor DHT11!");
    suhu = 0;
    kelembaban = 0;
    // return;
  }

  // ==== Baca Sensor Ultrasonik ====
  long durasi;
  float jarak;

  digitalWrite(TRIG_PIN, LOW);

  
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  durasi = pulseIn(ECHO_PIN, HIGH);
  jarak = durasi * 0.034 / 2; // Konversi ke cm

// ==== Format Data ====
String data = "<T:" + String(suhu) + ", H:" + String(kelembaban) + "%, D:" + String(jarak) + " cm>";

// ==== Debug ke Serial Monitor ====
Serial.println(data);

// ==== Kirim ke XBee ====
XBee.println(data);



  // ==== Kirim nilai random tambahan ====
  // int randomNumber = random(256);
  // XBee.print('<');
  // XBee.print("Random: ");
  // XBee.print(randomNumber);
  // XBee.println('>');

  // Serial.print("Sent number: ");
  // Serial.println(randomNumber);
}
