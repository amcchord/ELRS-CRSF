/**
 * @file ELRS_CRSF.h
 * @brief Main include file for the ELRS-CRSF library
 * 
 * This is the primary header file for the ELRS-CRSF library. Including this
 * file will give you access to all library functionality:
 * 
 * - CrsfParser: Parse incoming CRSF frames from receivers
 * - CrsfTelemetry: Build telemetry frames to send to receivers
 * - CrsfCrc: CRC8 utilities for custom frame handling
 * - Protocol constants, types, and data structures
 * 
 * @author Austin McChord
 * @version 1.0.0
 * @license MIT
 * 
 * @code
 * #include <ELRS_CRSF.h>
 * 
 * CrsfParser parser;
 * 
 * void setup() {
 *     Serial.begin(115200);
 *     Serial2.begin(420000, SERIAL_8N1, RX_PIN, TX_PIN);
 * }
 * 
 * void loop() {
 *     // Process incoming data
 *     while (Serial2.available()) {
 *         parser.processByte(Serial2.read());
 *     }
 *     parser.update();
 *     
 *     // Read channels
 *     if (parser.getState() == CRSF_STATE_CONNECTED) {
 *         uint16_t throttle = parser.getChannelUs(2);
 *         Serial.printf("Throttle: %d\n", throttle);
 *     }
 *     
 *     // Send telemetry
 *     static uint32_t lastTelemetry = 0;
 *     if (millis() - lastTelemetry > 100) {
 *         lastTelemetry = millis();
 *         uint8_t buffer[32];
 *         uint8_t len = CrsfTelemetry::buildBatteryFrame(buffer, 12.6, 15.0, 500, 80);
 *         Serial2.write(buffer, len);
 *     }
 * }
 * @endcode
 */

#ifndef ELRS_CRSF_H
#define ELRS_CRSF_H

/**
 * @brief Library version string
 */
#define ELRS_CRSF_VERSION "1.0.0"

/**
 * @brief Library version as integer (major * 10000 + minor * 100 + patch)
 */
#define ELRS_CRSF_VERSION_INT 10000

// Include all library components
#include "CrsfProtocol.h"
#include "CrsfCrc.h"
#include "CrsfParser.h"
#include "CrsfTelemetry.h"

#endif // ELRS_CRSF_H
