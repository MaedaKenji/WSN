package main

import (
	"bufio"
	"database/sql"
	"fmt"
	"log"
	"runtime"
	"strings"
	"time"

	_ "github.com/lib/pq"
	"github.com/tarm/serial"
)

const (
	dbUser     = "postgres"
	dbPassword = "agus"
	dbName     = "wsn"
	dbHost     = "localhost"
	dbPort     = 5432
)

func getSerialPorts() []string {
	if runtime.GOOS == "windows" {
		return []string{"COM2", "COM3"}
	}
	// For WSL/Linux - try common serial ports
	// Based on your lsusb: CH340 usually = ttyUSB0, Arduino = ttyACM0
	return []string{"/dev/ttyUSB0", "/dev/ttyACM0", "/dev/ttyUSB1", "/dev/ttyACM1"}
}

func main() {
	// Try to find and open an available serial port
	ports := getSerialPorts()
	var s *serial.Port
	var connectedPort string
	
	fmt.Println("Available ports to try:", ports)
	
	for _, portName := range ports {
		fmt.Printf("Trying to open serial port: %s\n", portName)
		
		c := &serial.Config{
			Name:        portName,
			Baud:        9600,
			ReadTimeout: time.Second * 5,
		}
		
		var err error
		s, err = serial.OpenPort(c)
		if err != nil {
			fmt.Printf("Failed to open %s: %v\n", portName, err)
			continue
		}
		
		connectedPort = portName
		fmt.Printf("✓ Successfully opened serial port: %s\n", connectedPort)
		break
	}
	
	if s == nil {
		log.Fatal("❌ Could not open any serial port. Make sure your device is connected and you have proper permissions.")
	}
	defer s.Close()

	// Connect to PostgreSQL
	psqlInfo := fmt.Sprintf(
		"host=%s port=%d user=%s password=%s dbname=%s sslmode=disable",
		dbHost, dbPort, dbUser, dbPassword, dbName,
	)
	
	db, err := sql.Open("postgres", psqlInfo)
	if err != nil {
		log.Fatal("Failed to connect to database:", err)
	}
	defer db.Close()

	if err = db.Ping(); err != nil {
		log.Fatal("Database connection failed:", err)
	}
	fmt.Println("✓ Connected to PostgreSQL database successfully!")

	// Create tables if they don't exist
	createTables(db)

	fmt.Printf("📡 Starting to read serial data from %s...\n", connectedPort)
	
	// Read serial data line by line
	scanner := bufio.NewScanner(s)
	for scanner.Scan() {
		line := strings.TrimSpace(scanner.Text())
		if line == "" {
			continue
		}
		
		fmt.Println("📨 Received:", line)

		// Process data wrapped in < >
		if strings.HasPrefix(line, "<") && strings.HasSuffix(line, ">") {
			data := strings.TrimSuffix(strings.TrimPrefix(line, "<"), ">")
			
			if strings.Contains(data, "T:") && strings.Contains(data, "H:") && strings.Contains(data, "D:") {
				// Arduino DHT11 + Ultrasonic data
				processArduinoData(data, db)
			} else if strings.Contains(data, "LDR:") {
				// ESP32 LDR data
				processESPData(data, db)
			} else {
				fmt.Println("❓ Unknown data format:", data)
			}
		}
	}

	if err := scanner.Err(); err != nil {
		log.Println("Scanner error:", err)
	}
}

func createTables(db *sql.DB) {
	// Create arduino_data table
	arduinoTable := `
	CREATE TABLE IF NOT EXISTS arduino_data (
		id SERIAL PRIMARY KEY,
		temperature FLOAT NOT NULL,
		humidity FLOAT NOT NULL,
		distance FLOAT NOT NULL,
		created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
	)`
	
	_, err := db.Exec(arduinoTable)
	if err != nil {
		log.Println("Error creating arduino_data table:", err)
	}

	// Create esp32_data table
	esp32Table := `
	CREATE TABLE IF NOT EXISTS esp32_data (
		id SERIAL PRIMARY KEY,
		ldr_value INTEGER NOT NULL,
		created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
	)`
	
	_, err = db.Exec(esp32Table)
	if err != nil {
		log.Println("Error creating esp32_data table:", err)
	}
	
	fmt.Println("Database tables ready")
}

func processArduinoData(data string, db *sql.DB) {
	var temperature, humidity, distance float64

	// Parse format: "T:25.60, H:60.00%, D:12.34 cm"
	tPos := strings.Index(data, "T:")
	hPos := strings.Index(data, "H:")
	dPos := strings.Index(data, "D:")
	
	if tPos >= 0 && hPos >= 0 && dPos >= 0 {
		// Extract temperature
		tempStr := strings.TrimSpace(data[tPos+2:hPos])
		tempStr = strings.TrimSuffix(tempStr, ",")
		
		// Extract humidity  
		humStr := strings.TrimSpace(data[hPos+2:dPos])
		humStr = strings.TrimSuffix(humStr, ",")
		humStr = strings.TrimSuffix(humStr, "%")
		
		// Extract distance
		distStr := strings.TrimSpace(data[dPos+2:])
		distStr = strings.TrimSuffix(distStr, " cm")
		distStr = strings.TrimSuffix(distStr, "cm")
		
		// Parse values
		if _, err := fmt.Sscanf(tempStr, "%f", &temperature); err != nil {
			log.Println("Error parsing temperature:", err)
			return
		}
		if _, err := fmt.Sscanf(humStr, "%f", &humidity); err != nil {
			log.Println("Error parsing humidity:", err)
			return
		}
		if _, err := fmt.Sscanf(distStr, "%f", &distance); err != nil {
			log.Println("Error parsing distance:", err)
			return
		}

		fmt.Printf("✓ Parsed Arduino Data - Temp: %.2f°C, Humidity: %.2f%%, Distance: %.2f cm\n", 
			temperature, humidity, distance)

		// Insert into database
		_, err := db.Exec(`INSERT INTO arduino_data (temperature, humidity, distance, created_at) VALUES ($1, $2, $3, $4)`,
			temperature, humidity, distance, time.Now())
		if err != nil {
			log.Println("❌ DB insert error (Arduino):", err)
		} else {
			fmt.Println("✓ Arduino data saved to database")
		}
	} else {
		fmt.Println("❌ Failed to parse Arduino data format:", data)
	}
}

func processESPData(data string, db *sql.DB) {
	var ldr int
	
	// Parse format: "LDR:1234"
	ldrPos := strings.Index(data, "LDR:")
	if ldrPos >= 0 {
		ldrStr := strings.TrimSpace(data[ldrPos+4:])
		
		if _, err := fmt.Sscanf(ldrStr, "%d", &ldr); err != nil {
			log.Println("Error parsing LDR value:", err)
			return
		}

		fmt.Printf("✓ Parsed ESP32 Data - LDR: %d\n", ldr)

		// Insert into database
		_, err := db.Exec(`INSERT INTO esp32_data (ldr_value, created_at) VALUES ($1, $2)`,
			ldr, time.Now())
		if err != nil {
			log.Println("❌ DB insert error (ESP32):", err)
		} else {
			fmt.Println("✓ ESP32 data saved to database")
		}
	} else {
		fmt.Println("❌ Failed to parse ESP32 data format:", data)
	}
}