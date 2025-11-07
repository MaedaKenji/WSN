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

void setup() {
  Serial.begin(9600); // Serial Monitor
  xbeeSerial.begin(9600); // XBee Baud rate
  
  // Initialize LCD
  Wire.begin();
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Menunggu Data...");
  
  Serial.println("Arduino XBee Receiver started");
}

void loop() {
  // Read data from XBee
  while (xbeeSerial.available()) {
    char c = xbeeSerial.read();
    
    // Check for message start delimiter '<'
    if (c == '<') {
      messageStarted = true;
      incomingData = ""; // Clear buffer for new message
    }
    // Check for message end delimiter '>'
    else if (c == '>') {
      if (messageStarted) {
        messageStarted = false;
        
        // Print received message to Serial Monitor
        Serial.print("Received: ");
        Serial.println(incomingData);
        
        // Display message on LCD
        displayOnLCD(incomingData);
      }
    }
    // Add character to buffer if we're inside a message
    else if (messageStarted) {
      incomingData += c;
    }
  }
  
  // Brief delay to prevent CPU hogging
  delay(10);
}

// Function to display the message on LCD
void displayOnLCD(String message) {
  lcd.clear();
  
  // First row: Display temperature and humidity
  lcd.setCursor(0, 0);
  
  int tPos = message.indexOf("T:");
  int hPos = message.indexOf("H:");
  int dPos = message.indexOf("D:");
  
  // Check if we have valid data format
  if (tPos >= 0 && hPos >= 0) {
    // Extract and display temperature and humidity
    String tempPart = message.substring(tPos, hPos);
    String humPart = message.substring(hPos, dPos);
    
    lcd.print(tempPart + " " + humPart);
    
    // Second row: Display distance
    lcd.setCursor(0, 1);
    if (dPos >= 0) {
      String distPart = message.substring(dPos);
      lcd.print(distPart);
    }
  } else {
    // If data format is incorrect, just show raw data
    // First row (up to 16 chars)
    if (message.length() <= 16) {
      lcd.print(message);
    } else {
      lcd.print(message.substring(0, 16));
      
      // Second row (if message is longer than 16 chars)
      lcd.setCursor(0, 1);
      lcd.print(message.substring(16, min(32, message.length())));
    }
  }
}