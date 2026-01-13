/**
 * @file BindMode.ino
 * @brief ELRS bind mode example - Initiate receiver binding
 * 
 * This example demonstrates how to:
 * - Send a bind command to an ELRS receiver
 * - Monitor the binding process
 * - Handle binding timeout
 * 
 * Binding Process:
 * 1. Put your transmitter in bind mode first (on EdgeTX: SYS -> ExpressLRS -> Bind)
 * 2. Press the button on your ESP32 (or send 'b' via Serial)
 * 3. The receiver LED should start blinking fast (binding mode)
 * 4. Wait for binding to complete
 * 
 * Hardware Setup:
 * - Same as BasicReceiver example
 * - Optional: A button connected to BUTTON_PIN
 * 
 * @note Binding is typically only needed once when setting up a new receiver.
 *       The binding info is stored in the receiver's flash memory.
 */

#include <ELRS_CRSF.h>

// =============================================================================
// Configuration
// =============================================================================

#define CRSF_RX_PIN 32
#define CRSF_TX_PIN 33
#define CRSF_BAUD_RATE 420000

// Button pin for triggering bind (optional - can also use Serial)
// Set to -1 to disable button input
#define BUTTON_PIN 39  // Boot button on many ESP32 boards

// LED pin for status indication (optional)
// Set to -1 to disable LED
#define LED_PIN 2  // Built-in LED on many ESP32 boards

// =============================================================================
// Global Objects
// =============================================================================

CrsfParser crsfParser;

// Timing
unsigned long lastStatusPrint = 0;
unsigned long bindRequestTime = 0;

// State tracking
bool wasBindingRequested = false;

// =============================================================================
// Setup
// =============================================================================

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 3000) {}
    
    Serial.println();
    Serial.println("===========================================");
    Serial.println("  ELRS-CRSF Bind Mode Example");
    Serial.println("===========================================");
    Serial.println();
    
    // Initialize button if configured
    if (BUTTON_PIN >= 0) {
        pinMode(BUTTON_PIN, INPUT_PULLUP);
        Serial.print("Button configured on GPIO ");
        Serial.println(BUTTON_PIN);
    }
    
    // Initialize LED if configured
    if (LED_PIN >= 0) {
        pinMode(LED_PIN, OUTPUT);
        digitalWrite(LED_PIN, LOW);
        Serial.print("LED configured on GPIO ");
        Serial.println(LED_PIN);
    }
    
    // Initialize CRSF serial
    Serial2.begin(CRSF_BAUD_RATE, SERIAL_8N1, CRSF_RX_PIN, CRSF_TX_PIN);
    Serial.println("CRSF serial initialized");
    
    // Set up callbacks
    crsfParser.setStateCallback(onStateChanged);
    
    Serial.println();
    Serial.println("===========================================");
    Serial.println("BIND INSTRUCTIONS:");
    Serial.println("1. First, put your TX in bind mode:");
    Serial.println("   EdgeTX: SYS -> ExpressLRS -> Bind");
    Serial.println("   (Your TX should show 'Binding...')");
    Serial.println();
    Serial.println("2. Then, initiate bind on the receiver:");
    if (BUTTON_PIN >= 0) {
        Serial.println("   - Press the button, OR");
    }
    Serial.println("   - Send 'b' via Serial Monitor");
    Serial.println();
    Serial.println("3. Watch the receiver LED:");
    Serial.println("   - Fast blink = Binding mode");
    Serial.println("   - Solid = Connected (binding successful)");
    Serial.println("===========================================");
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
    
    // Check for bind triggers
    checkBindTriggers();
    
    // Process bind command sending
    if (crsfParser.needsSendBind()) {
        sendBindCommand();
    }
    
    // Update LED based on state
    updateLed();
    
    // Check for binding success/failure
    checkBindingStatus();
    
    // Periodic status output
    if (currentMillis - lastStatusPrint >= 2000) {
        lastStatusPrint = currentMillis;
        printStatus();
    }
}

// =============================================================================
// Bind Functions
// =============================================================================

void checkBindTriggers() {
    // Check button
    if (BUTTON_PIN >= 0) {
        static bool lastButtonState = HIGH;
        bool buttonState = digitalRead(BUTTON_PIN);
        
        // Detect button press (falling edge)
        if (lastButtonState == HIGH && buttonState == LOW) {
            initiateBinding();
        }
        lastButtonState = buttonState;
    }
    
    // Check serial input
    if (Serial.available()) {
        char c = Serial.read();
        if (c == 'b' || c == 'B') {
            initiateBinding();
        } else if (c == 'c' || c == 'C') {
            cancelBinding();
        }
    }
}

void initiateBinding() {
    if (crsfParser.getState() == CRSF_STATE_BINDING) {
        Serial.println("[BIND] Already in binding mode!");
        return;
    }
    
    Serial.println();
    Serial.println("===========================================");
    Serial.println("[BIND] Initiating bind mode...");
    Serial.println("[BIND] Make sure your TX is in bind mode!");
    Serial.println("===========================================");
    
    crsfParser.requestBind();
    wasBindingRequested = true;
    bindRequestTime = millis();
}

void cancelBinding() {
    if (crsfParser.getState() != CRSF_STATE_BINDING) {
        Serial.println("[BIND] Not in binding mode");
        return;
    }
    
    Serial.println("[BIND] Cancelling bind mode...");
    crsfParser.cancelBind();
    wasBindingRequested = false;
}

void sendBindCommand() {
    uint8_t buffer[16];
    uint8_t len = crsfParser.buildBindCommand(buffer);
    
    Serial.println("[BIND] Sending bind command to receiver...");
    
    // Print the command bytes for debugging
    Serial.print("[BIND] Command bytes: ");
    for (int i = 0; i < len; i++) {
        if (buffer[i] < 0x10) {
            Serial.print("0");
        }
        Serial.print(buffer[i], HEX);
        Serial.print(" ");
    }
    Serial.println();
    
    // Send the bind command multiple times for reliability
    for (int attempt = 0; attempt < 5; attempt++) {
        Serial2.write(buffer, len);
        Serial.print("[BIND] Sent attempt ");
        Serial.println(attempt + 1);
        delay(100);
    }
    
    crsfParser.markBindSent();
    
    Serial.println("[BIND] Bind command sent");
    Serial.println("[BIND] Watch the receiver LED for fast blinking");
    Serial.println("[BIND] Timeout in 30 seconds if no connection");
}

void checkBindingStatus() {
    if (!wasBindingRequested) {
        return;
    }
    
    CrsfState state = crsfParser.getState();
    
    // Check if binding succeeded (we got connected)
    if (state == CRSF_STATE_CONNECTED) {
        Serial.println();
        Serial.println("===========================================");
        Serial.println("[BIND] SUCCESS! Receiver is now bound!");
        Serial.println("===========================================");
        Serial.println();
        wasBindingRequested = false;
    }
    // Check if binding timed out
    else if (state != CRSF_STATE_BINDING && wasBindingRequested) {
        unsigned long elapsed = millis() - bindRequestTime;
        if (elapsed > 35000) {  // 35 seconds (30s bind + 5s grace)
            Serial.println();
            Serial.println("[BIND] Binding timed out or failed");
            Serial.println("[BIND] Try again:");
            Serial.println("  1. Make sure TX is in bind mode first");
            Serial.println("  2. TX and RX should be close together");
            Serial.println("  3. Check that RX LED blinks fast");
            Serial.println();
            wasBindingRequested = false;
        }
    }
}

// =============================================================================
// LED Functions
// =============================================================================

void updateLed() {
    if (LED_PIN < 0) {
        return;
    }
    
    CrsfState state = crsfParser.getState();
    unsigned long currentMillis = millis();
    
    if (state == CRSF_STATE_CONNECTED) {
        // Solid on when connected
        digitalWrite(LED_PIN, HIGH);
    } else if (state == CRSF_STATE_BINDING) {
        // Fast blink when binding
        digitalWrite(LED_PIN, (currentMillis / 100) % 2);
    } else if (state == CRSF_STATE_NO_LINK) {
        // Slow blink when no RF link
        digitalWrite(LED_PIN, (currentMillis / 500) % 2);
    } else {
        // Off when no serial
        digitalWrite(LED_PIN, LOW);
    }
}

// =============================================================================
// Callback and Helper Functions
// =============================================================================

void onStateChanged(CrsfState newState, CrsfState oldState) {
    Serial.print("[STATE] Changed from ");
    
    switch (oldState) {
        case CRSF_STATE_NO_SERIAL: Serial.print("NO_SERIAL"); break;
        case CRSF_STATE_NO_LINK:   Serial.print("NO_LINK"); break;
        case CRSF_STATE_BINDING:   Serial.print("BINDING"); break;
        case CRSF_STATE_CONNECTED: Serial.print("CONNECTED"); break;
    }
    
    Serial.print(" to ");
    
    switch (newState) {
        case CRSF_STATE_NO_SERIAL: Serial.println("NO_SERIAL"); break;
        case CRSF_STATE_NO_LINK:   Serial.println("NO_LINK"); break;
        case CRSF_STATE_BINDING:   Serial.println("BINDING"); break;
        case CRSF_STATE_CONNECTED: Serial.println("CONNECTED"); break;
    }
}

void printStatus() {
    Serial.print("State: ");
    Serial.print(crsfParser.getStateString());
    
    if (crsfParser.getState() == CRSF_STATE_CONNECTED) {
        Serial.print(" | LQ: ");
        Serial.print(crsfParser.getLinkQuality());
        Serial.print("% | RSSI: ");
        Serial.print(crsfParser.getRssiDbm());
        Serial.print("dBm");
    } else if (crsfParser.getState() == CRSF_STATE_BINDING) {
        unsigned long elapsed = (millis() - bindRequestTime) / 1000;
        Serial.print(" | Time: ");
        Serial.print(elapsed);
        Serial.print("s / 30s");
    }
    
    const CrsfFrameStats& stats = crsfParser.getFrameStats();
    Serial.print(" | Frames: ");
    Serial.println(stats.totalFrames);
}
