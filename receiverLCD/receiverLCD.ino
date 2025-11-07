#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>

// Set I2C address of the LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Initialize SoftwareSerial for XBee
SoftwareSerial xbeeSerial(10, 11); // RX, TX

// Buffer for storing incoming data
String incomingData = "";
bool messageStarted = false;

// Variables to store the latest sensor readings
float temperature = 0.0;
float humidity = 0.0;
float distance = 0.0;
int ldrValue = 0;

// LCD display mode (toggles between Arduino and ESP data)
bool showArduinoData = true;
unsigned long lastToggleTime = 0;
const unsigned long toggleInterval = 3000; // Toggle display every 3 seconds

void setup() {
  Serial.begin(9600); // Serial Monitor
  xbeeSerial.begin(9600); // XBee Baud rate
  
  // Initialize LCD
  Wire.begin();
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("XBee Receiver");
  lcd.setCursor(0, 1);
  lcd.print("Waiting for data...");
  
  Serial.println("Arduino XBee Receiver started - Multi-Source");
}

unsigned long lastMessageTime = 0;
unsigned long lastNoMessagePrint = 0;
const unsigned long noMessageInterval = 3000; // 3 seconds

void loop()
{
  bool messageReceived = false;

  // Read data from XBee
  while (xbeeSerial.available())
  {
    char c = xbeeSerial.read();

    // Check for message start delimiter '<'
    if (c == '<')
    {
      messageStarted = true;
      incomingData = ""; // Clear buffer for new message
    }
    // Check for message end delimiter '>'
    else if (c == '>')
    {
      if (messageStarted)
      {
        messageStarted = false;

        // Print received message to Serial Monitor
        Serial.print("Received: <");
        Serial.print(incomingData);
        Serial.println(">");

        // Process the received data based on its format
        processMessage(incomingData);

        messageReceived = true;
        lastMessageTime = millis();
      }
    }
    // Add character to buffer if we're inside a message
    else if (messageStarted)
    {
      incomingData += c;
    }
  }

  // Print "No message received" if interval passed and no message received
  if (!messageReceived && millis() - lastNoMessagePrint >= noMessageInterval)
  {
    Serial.println("No message received. ");
    Serial.print("<");
    Serial.print("T: ");
    Serial.print(temperature);
    Serial.print("C H: ");
    Serial.print(humidity);
    Serial.print("% D: ");
    Serial.print(distance);
    Serial.print(" cm LDR: ");
    Serial.print(ldrValue);
    Serial.println(">");
    lastNoMessagePrint = millis();
  }

  // Toggle display between Arduino and ESP data
  if (millis() - lastToggleTime >= toggleInterval)
  {
    showArduinoData = !showArduinoData;
    updateDisplay();
    lastToggleTime = millis();
  }

  // Brief delay to prevent CPU hogging
  delay(10);
}

// Function to process the received message
void processMessage(String message) {
  // Check if this is from ESP32 (LDR sensor)
  if (message.indexOf("LDR:") >= 0) {
    // Extract LDR value
    int ldrPos = message.indexOf("LDR:");
    if (ldrPos >= 0) {
      ldrValue = message.substring(ldrPos + 4).toInt();
      Serial.print("ESP32 - LDR Value: ");
      Serial.println(ldrValue);
    }
  }
  // Otherwise, assume it's from Arduino (DHT11 and ultrasonic)
  else if (message.indexOf("T:") >= 0) {
    // Extract temperature
    int tPos = message.indexOf("T:");
    int hPos = message.indexOf("H:");
    int dPos = message.indexOf("D:");
    
    if (tPos >= 0 && hPos >= 0 && dPos >= 0) {
      // Parse temperature
      temperature = message.substring(tPos + 2, hPos - 1).toFloat();
      
      // Parse humidity
      humidity = message.substring(hPos + 2, dPos - 1).toFloat();
      
      // Parse distance
      int cmPos = message.indexOf(" cm");
      if (cmPos > dPos) {
        distance = message.substring(dPos + 2, cmPos).toFloat();
      }
      
      Serial.print("Arduino - Temp: ");
      Serial.print(temperature);
      Serial.print("°C, Humidity: ");
      Serial.print(humidity);
      Serial.print("%, Distance: ");
      Serial.print(distance);
      Serial.println(" cm");
    }
  }
  
  // Update the LCD display
  updateDisplay();
}

// Function to update the LCD display based on current mode
void updateDisplay() {
  lcd.clear();
  
  if (showArduinoData) {
    // Display Arduino sensor data (DHT11 + Ultrasonic)
    lcd.setCursor(0, 0);
    lcd.print("T:");
    lcd.print(temperature);
    lcd.print("C H:");
    lcd.print(humidity);
    lcd.print("%");
    
    lcd.setCursor(0, 1);
    lcd.print("D:");
    lcd.print(distance);
    lcd.print(" cm");
  } else {
    // Display ESP32 sensor data (LDR)
    lcd.setCursor(0, 0);
    lcd.print("ESP32 Light Sensor");
    
    lcd.setCursor(0, 1);
    lcd.print("LDR: ");
    lcd.print(ldrValue);
  }
}