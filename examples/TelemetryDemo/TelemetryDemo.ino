/**
 * @file TelemetryDemo.ino
 * @brief ELRS telemetry example - Send telemetry data to your radio
 * 
 * This example demonstrates how to:
 * - Send battery telemetry to the transmitter
 * - Send GPS data to the transmitter
 * - Send attitude (pitch/roll/yaw) data
 * - Send flight mode strings
 * - Manage telemetry update rates
 * 
 * The telemetry data will appear on your radio's telemetry screen
 * (e.g., EdgeTX/OpenTX telemetry page).
 * 
 * Hardware Setup:
 * - Same as BasicReceiver example
 * - Connect ELRS receiver TX to ESP32 RX pin
 * - Connect ELRS receiver RX to ESP32 TX pin
 * 
 * @note Telemetry bandwidth is limited. Send updates at 2-10Hz max per sensor.
 */

#include <ELRS_CRSF.h>

// =============================================================================
// Configuration
// =============================================================================

#define CRSF_RX_PIN 32
#define CRSF_TX_PIN 33
#define CRSF_BAUD_RATE 420000

// Telemetry update intervals (milliseconds)
#define BATTERY_UPDATE_INTERVAL  200   // 5Hz
#define GPS_UPDATE_INTERVAL      500   // 2Hz  
#define ATTITUDE_UPDATE_INTERVAL 100   // 10Hz
#define FLIGHT_MODE_INTERVAL     1000  // 1Hz

// =============================================================================
// Global Objects
// =============================================================================

CrsfParser crsfParser;

// Timing for telemetry updates
unsigned long lastBatteryUpdate = 0;
unsigned long lastGpsUpdate = 0;
unsigned long lastAttitudeUpdate = 0;
unsigned long lastFlightModeUpdate = 0;
unsigned long lastStatusPrint = 0;

// Simulated sensor data (replace with real sensor readings in your application)
float batteryVoltage = 12.6;
float batteryCurrent = 15.0;
uint32_t capacityUsed = 0;
uint8_t batteryPercent = 100;

float latitude = 37.7749;
float longitude = -122.4194;
float altitude = 100.0;
float groundSpeed = 0.0;
float heading = 0.0;
uint8_t satellites = 10;

float pitch = 0.0;
float roll = 0.0;
float yaw = 0.0;

const char* flightModes[] = {"ACRO", "ANGLE", "HORIZON", "GPS HOLD"};
uint8_t currentFlightMode = 0;

// =============================================================================
// Setup
// =============================================================================

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 3000) {}
    
    Serial.println();
    Serial.println("===========================================");
    Serial.println("  ELRS-CRSF Telemetry Demo");
    Serial.println("===========================================");
    Serial.println();
    
    // Initialize CRSF serial
    Serial2.begin(CRSF_BAUD_RATE, SERIAL_8N1, CRSF_RX_PIN, CRSF_TX_PIN);
    Serial.println("CRSF serial initialized");
    
    // Set up state callback
    crsfParser.setStateCallback(onStateChanged);
    
    Serial.println();
    Serial.println("Telemetry will be sent when connected to transmitter");
    Serial.println("Check your radio's telemetry screen to see the data");
    Serial.println();
}

// =============================================================================
// Main Loop
// =============================================================================

void loop() {
    unsigned long currentMillis = millis();
    
    // Process incoming CRSF data
    while (Serial2.available()) {
        crsfParser.processByte(Serial2.read());
    }
    crsfParser.update();
    
    // Update simulated sensor data
    updateSimulatedSensors(currentMillis);
    
    // Only send telemetry when connected or receiving frames
    CrsfState state = crsfParser.getState();
    if (state == CRSF_STATE_CONNECTED || state == CRSF_STATE_NO_LINK) {
        // Send battery telemetry
        if (currentMillis - lastBatteryUpdate >= BATTERY_UPDATE_INTERVAL) {
            lastBatteryUpdate = currentMillis;
            sendBatteryTelemetry();
        }
        
        // Send GPS telemetry
        if (currentMillis - lastGpsUpdate >= GPS_UPDATE_INTERVAL) {
            lastGpsUpdate = currentMillis;
            sendGpsTelemetry();
        }
        
        // Send attitude telemetry
        if (currentMillis - lastAttitudeUpdate >= ATTITUDE_UPDATE_INTERVAL) {
            lastAttitudeUpdate = currentMillis;
            sendAttitudeTelemetry();
        }
        
        // Send flight mode
        if (currentMillis - lastFlightModeUpdate >= FLIGHT_MODE_INTERVAL) {
            lastFlightModeUpdate = currentMillis;
            sendFlightMode();
        }
    }
    
    // Print status periodically
    if (currentMillis - lastStatusPrint >= 2000) {
        lastStatusPrint = currentMillis;
        printStatus();
    }
}

// =============================================================================
// Telemetry Functions
// =============================================================================

void sendBatteryTelemetry() {
    uint8_t buffer[16];
    uint8_t len = CrsfTelemetry::buildBatteryFrame(
        buffer,
        batteryVoltage,
        batteryCurrent,
        capacityUsed,
        batteryPercent
    );
    Serial2.write(buffer, len);
}

void sendGpsTelemetry() {
    uint8_t buffer[20];
    uint8_t len = CrsfTelemetry::buildGpsFrame(
        buffer,
        latitude,
        longitude,
        groundSpeed,
        heading,
        altitude,
        satellites
    );
    Serial2.write(buffer, len);
}

void sendAttitudeTelemetry() {
    uint8_t buffer[12];
    uint8_t len = CrsfTelemetry::buildAttitudeFrame(
        buffer,
        pitch,
        roll,
        yaw
    );
    Serial2.write(buffer, len);
}

void sendFlightMode() {
    uint8_t buffer[20];
    uint8_t len = CrsfTelemetry::buildFlightModeFrame(
        buffer,
        flightModes[currentFlightMode]
    );
    Serial2.write(buffer, len);
}

// =============================================================================
// Simulation Functions (replace with real sensors)
// =============================================================================

void updateSimulatedSensors(unsigned long currentMillis) {
    // Simulate battery discharge
    static unsigned long lastBatterySimUpdate = 0;
    if (currentMillis - lastBatterySimUpdate >= 1000) {
        lastBatterySimUpdate = currentMillis;
        
        // Slowly drain battery
        capacityUsed += (uint32_t)(batteryCurrent / 3.6);  // mAh per second
        batteryPercent = constrain(100 - (capacityUsed / 50), 0, 100);
        batteryVoltage = 10.0 + (batteryPercent / 100.0) * 2.6;  // 10.0V to 12.6V
    }
    
    // Simulate attitude changes (smooth sine waves)
    float t = currentMillis / 1000.0;
    pitch = sin(t * 0.5) * 15.0;      // ±15 degrees
    roll = sin(t * 0.7) * 20.0;       // ±20 degrees
    yaw = fmod(t * 10.0, 360.0);      // Slowly rotating
    
    // Simulate GPS movement (figure-8 pattern)
    latitude = 37.7749 + sin(t * 0.1) * 0.001;
    longitude = -122.4194 + sin(t * 0.2) * cos(t * 0.1) * 0.001;
    groundSpeed = 5.0 + sin(t * 0.3) * 3.0;  // 2-8 km/h
    heading = fmod(atan2(cos(t * 0.2) * sin(t * 0.1), cos(t * 0.1)) * 180.0 / PI + 360.0, 360.0);
    altitude = 100.0 + sin(t * 0.15) * 20.0;  // 80-120m
    
    // Cycle through flight modes every 10 seconds
    currentFlightMode = ((currentMillis / 10000) % 4);
}

// =============================================================================
// Callback and Helper Functions
// =============================================================================

void onStateChanged(CrsfState newState, CrsfState oldState) {
    Serial.print("[STATE] ");
    Serial.println(crsfParser.getStateString());
}

void printStatus() {
    Serial.println("-------------------------------------------");
    Serial.print("State: ");
    Serial.println(crsfParser.getStateString());
    
    if (crsfParser.getState() == CRSF_STATE_CONNECTED) {
        Serial.print("LQ: ");
        Serial.print(crsfParser.getLinkQuality());
        Serial.print("%, RSSI: ");
        Serial.print(crsfParser.getRssiDbm());
        Serial.println(" dBm");
    }
    
    Serial.println("Telemetry being sent:");
    Serial.print("  Battery: ");
    Serial.print(batteryVoltage, 1);
    Serial.print("V, ");
    Serial.print(batteryCurrent, 1);
    Serial.print("A, ");
    Serial.print(batteryPercent);
    Serial.println("%");
    
    Serial.print("  GPS: ");
    Serial.print(latitude, 4);
    Serial.print(", ");
    Serial.print(longitude, 4);
    Serial.print(" | ");
    Serial.print(groundSpeed, 1);
    Serial.print("km/h | ");
    Serial.print(altitude, 0);
    Serial.println("m");
    
    Serial.print("  Attitude: P=");
    Serial.print(pitch, 1);
    Serial.print(" R=");
    Serial.print(roll, 1);
    Serial.print(" Y=");
    Serial.println(yaw, 1);
    
    Serial.print("  Flight Mode: ");
    Serial.println(flightModes[currentFlightMode]);
}
