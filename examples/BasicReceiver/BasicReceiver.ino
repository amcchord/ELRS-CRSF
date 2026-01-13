/**
 * @file BasicReceiver.ino
 * @brief Basic ELRS receiver example - Read RC channels
 * 
 * This example demonstrates how to:
 * - Connect to an ExpressLRS receiver
 * - Parse incoming CRSF frames
 * - Read RC channel values
 * - Monitor link quality and RSSI
 * 
 * Hardware Setup:
 * - Connect ELRS receiver TX to ESP32 RX pin (GPIO 32 in this example)
 * - Connect ELRS receiver RX to ESP32 TX pin (GPIO 33 in this example)
 * - Connect GND to GND
 * - Connect 5V to 5V (or use appropriate voltage for your receiver)
 * 
 * @note CRSF uses 420000 baud, 8N1 serial configuration
 */

#include <ELRS_CRSF.h>

// =============================================================================
// Configuration
// =============================================================================

// Pin definitions - adjust for your board
#define CRSF_RX_PIN 32  // ESP32 receives data on this pin (connect to receiver TX)
#define CRSF_TX_PIN 33  // ESP32 transmits data on this pin (connect to receiver RX)

// CRSF always uses 420000 baud
#define CRSF_BAUD_RATE 420000

// =============================================================================
// Global Objects
// =============================================================================

CrsfParser crsfParser;

// Timing for periodic output
unsigned long lastStatusPrint = 0;
const unsigned long STATUS_PRINT_INTERVAL = 1000;  // Print status every second

// =============================================================================
// Setup
// =============================================================================

void setup() {
    // Initialize debug serial
    Serial.begin(115200);
    while (!Serial && millis() < 3000) {
        // Wait for serial port to connect (with timeout)
    }
    
    Serial.println();
    Serial.println("===========================================");
    Serial.println("  ELRS-CRSF Basic Receiver Example");
    Serial.println("===========================================");
    Serial.println();
    
    // Print pin configuration
    Serial.println("Configuration:");
    Serial.print("  RX Pin (receive from ELRS): GPIO ");
    Serial.println(CRSF_RX_PIN);
    Serial.print("  TX Pin (send to ELRS):      GPIO ");
    Serial.println(CRSF_TX_PIN);
    Serial.print("  Baud Rate: ");
    Serial.println(CRSF_BAUD_RATE);
    Serial.println();
    
    // Initialize Serial2 for CRSF communication
    Serial2.begin(CRSF_BAUD_RATE, SERIAL_8N1, CRSF_RX_PIN, CRSF_TX_PIN);
    Serial.println("CRSF serial initialized on Serial2");
    
    // Optional: Set up callbacks for real-time notifications
    crsfParser.setChannelsCallback(onChannelsReceived);
    crsfParser.setLinkStatsCallback(onLinkStatsReceived);
    crsfParser.setStateCallback(onStateChanged);
    
    Serial.println();
    Serial.println("Waiting for ELRS receiver data...");
    Serial.println("Make sure your transmitter is on and bound!");
    Serial.println();
}

// =============================================================================
// Main Loop
// =============================================================================

void loop() {
    // Process all available incoming bytes
    while (Serial2.available()) {
        uint8_t byte = Serial2.read();
        crsfParser.processByte(byte);
    }
    
    // Update parser state (check for timeouts, etc.)
    crsfParser.update();
    
    // Periodic status output
    unsigned long currentMillis = millis();
    if (currentMillis - lastStatusPrint >= STATUS_PRINT_INTERVAL) {
        lastStatusPrint = currentMillis;
        printStatus();
    }
}

// =============================================================================
// Callback Functions
// =============================================================================

/**
 * @brief Called when new RC channel data is received
 */
void onChannelsReceived(const CrsfChannels* channels) {
    // This is called every time a channel frame is received (typically 50-500Hz)
    // Keep processing minimal here to avoid blocking
    
    // Example: You could set PWM outputs here for servos/ESCs
    // analogWrite(SERVO_PIN, map(channels->us[0], 1000, 2000, 0, 255));
}

/**
 * @brief Called when new link statistics are received
 */
void onLinkStatsReceived(const CrsfLinkStats* stats) {
    // This is called every time link stats are received
    // Useful for monitoring signal quality in real-time
}

/**
 * @brief Called when connection state changes
 */
void onStateChanged(CrsfState newState, CrsfState oldState) {
    Serial.print("[STATE CHANGE] ");
    Serial.print(crsfParser.getStateString());
    
    if (newState == CRSF_STATE_CONNECTED) {
        Serial.println(" - Connected to transmitter!");
    } else if (newState == CRSF_STATE_NO_LINK) {
        Serial.println(" - Receiver OK, but no RF link");
    } else if (newState == CRSF_STATE_NO_SERIAL) {
        Serial.println(" - No data from receiver");
    } else {
        Serial.println();
    }
}

// =============================================================================
// Helper Functions
// =============================================================================

/**
 * @brief Print current status to serial
 */
void printStatus() {
    Serial.println("-------------------------------------------");
    Serial.print("State: ");
    Serial.println(crsfParser.getStateString());
    
    // Frame statistics
    const CrsfFrameStats& stats = crsfParser.getFrameStats();
    Serial.print("Frames: ");
    Serial.print(stats.totalFrames);
    Serial.print(" total, ");
    Serial.print(stats.crcErrors);
    Serial.println(" CRC errors");
    
    if (crsfParser.getState() == CRSF_STATE_CONNECTED) {
        // Link quality
        Serial.print("RSSI: ");
        Serial.print(crsfParser.getRssiDbm());
        Serial.print(" dBm, LQ: ");
        Serial.print(crsfParser.getLinkQuality());
        Serial.println("%");
        
        // Channel values (first 8 channels)
        Serial.println("Channels (us):");
        Serial.print("  ");
        for (int i = 0; i < 8; i++) {
            Serial.print("CH");
            Serial.print(i + 1);
            Serial.print(":");
            Serial.print(crsfParser.getChannelUs(i));
            if (i < 7) {
                Serial.print(" ");
            }
        }
        Serial.println();
        
        // Typical channel assignments:
        // CH1 = Aileron (Roll)
        // CH2 = Elevator (Pitch)
        // CH3 = Throttle
        // CH4 = Rudder (Yaw)
        // CH5-16 = Aux channels (switches, pots, etc.)
    } else if (crsfParser.getState() == CRSF_STATE_NO_LINK) {
        Serial.println("Receiver is working but not connected to transmitter");
        Serial.println("Make sure your TX is powered on and bound");
    } else {
        Serial.println("No data from receiver - check wiring:");
        Serial.println("  ELRS RX TX pin -> ESP32 RX pin (GPIO 32)");
        Serial.println("  ELRS RX RX pin -> ESP32 TX pin (GPIO 33)");
        Serial.println("  ELRS RX GND    -> ESP32 GND");
        Serial.println("  ELRS RX 5V     -> ESP32 5V");
    }
}
