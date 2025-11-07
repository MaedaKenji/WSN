package main

import (
	"bufio"
	"database/sql"
	"fmt"
	"log"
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

func main() {
	// Open serial port (check your port, e.g. COM3 on Windows or /dev/ttyUSB0 on Linux)
	c := &serial.Config{Name: "/dev/ttyACM0", Baud: 9600}
	s, err := serial.OpenPort(c)
	if err != nil {
		log.Fatal(err)
	}
	defer s.Close()

	// Connect to PostgreSQL
	psqlInfo := fmt.Sprintf(
		"host=%s port=%d user=%s password=%s dbname=%s sslmode=disable",
		dbHost, dbPort, dbUser, dbPassword, dbName,
	)
	db, err := sql.Open("postgres", psqlInfo)
	if err != nil {
		log.Fatal(err)
	}
	defer db.Close()

	if err = db.Ping(); err != nil {
		log.Fatal("Database connection failed:", err)
	}
	fmt.Println("Connected to PostgreSQL!")

	// Read serial data line by line
	scanner := bufio.NewScanner(s)
	for scanner.Scan() {
		line := scanner.Text()
		fmt.Println("Received:", line)

		if strings.HasPrefix(line, "<") && strings.HasSuffix(line, ">") {
			data := strings.TrimSuffix(strings.TrimPrefix(line, "<"), ">")
			if strings.Contains(data, "T:") {
				processArduinoData(data, db)
			} else if strings.Contains(data, "LDR:") {
				processESPData(data, db)
			}
		}
	}
}

func processArduinoData(data string, db *sql.DB) {
	var temperature, humidity, distance float64

	tPos := strings.Index(data, "T:")
	hPos := strings.Index(data, "H:")
	dPos := strings.Index(data, "D:")
	cmPos := strings.Index(data, " cm")

	if tPos >= 0 && hPos >= 0 && dPos >= 0 && cmPos > dPos {
		fmt.Sscanf(data[tPos+2:hPos], "%f", &temperature)
		fmt.Sscanf(data[hPos+2:dPos], "%f", &humidity)
		fmt.Sscanf(data[dPos+2:cmPos], "%f", &distance)

		fmt.Printf("Parsed Arduino: Temp=%.2f, Hum=%.2f, Dist=%.2f\n", temperature, humidity, distance)

		_, err := db.Exec(`INSERT INTO arduino_data (temperature, humidity, distance, created_at) VALUES ($1, $2, $3, $4)`,
			temperature, humidity, distance, time.Now())
		if err != nil {
			log.Println("DB insert error:", err)
		}
	}
}

func processESPData(data string, db *sql.DB) {
	var ldr int
	ldrPos := strings.Index(data, "LDR:")
	if ldrPos >= 0 {
		fmt.Sscanf(data[ldrPos+4:], "%d", &ldr)
		fmt.Printf("Parsed ESP32: LDR=%d\n", ldr)

		_, err := db.Exec(`INSERT INTO esp32_data (ldr_value, created_at) VALUES ($1, $2)`,
			ldr, time.Now())
		if err != nil {
			log.Println("DB insert error:", err)
		}
	}
}
