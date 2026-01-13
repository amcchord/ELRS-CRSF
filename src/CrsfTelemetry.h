/**
 * @file CrsfTelemetry.h
 * @brief CRSF telemetry frame builders
 * 
 * Provides static methods to build various CRSF telemetry frames that can
 * be sent from a flight controller (or any device) to an ExpressLRS receiver
 * for transmission back to the radio handset.
 * 
 * @author Austin McChord
 * @version 1.0.0
 * @license MIT
 */

#ifndef CRSF_TELEMETRY_H
#define CRSF_TELEMETRY_H

#include "CrsfProtocol.h"
#include "CrsfCrc.h"

/**
 * @brief CRSF Telemetry frame builder class
 * 
 * This class provides static methods to construct various CRSF telemetry
 * frames. These frames can be sent to an ExpressLRS receiver, which will
 * forward them to the radio transmitter for display.
 * 
 * Supported telemetry types:
 * - Battery sensor (voltage, current, capacity, remaining)
 * - GPS (latitude, longitude, altitude, speed, heading, satellites)
 * - Attitude (pitch, roll, yaw)
 * - Variometer (vertical speed)
 * - Barometric altitude
 * - Flight mode (text string)
 * 
 * @code
 * // Example: Send battery telemetry
 * uint8_t buffer[32];
 * uint8_t len = CrsfTelemetry::buildBatteryFrame(buffer, 12.6, 15.5, 1234, 75);
 * Serial2.write(buffer, len);
 * @endcode
 * 
 * @note Telemetry update rates should typically be 2-10Hz to avoid
 *       overloading the link. ELRS receivers have limited bandwidth
 *       for telemetry.
 */
class CrsfTelemetry {
public:
    // ========================================================================
    // Battery Telemetry
    // ========================================================================

    /**
     * @brief Build a battery sensor telemetry frame
     * 
     * Creates a CRSF battery sensor frame with voltage, current,
     * capacity used, and remaining percentage.
     * 
     * @param buffer Output buffer (must be at least 12 bytes)
     * @param voltage Battery voltage in volts (e.g., 12.6)
     * @param current Current draw in amps (e.g., 15.5)
     * @param capacityUsedMah Capacity used in mAh (0-16777215)
     * @param remainingPercent Remaining battery percentage (0-100)
     * @return uint8_t Number of bytes written to buffer
     * 
     * @code
     * uint8_t buffer[12];
     * uint8_t len = CrsfTelemetry::buildBatteryFrame(buffer, 11.8, 25.3, 850, 65);
     * Serial2.write(buffer, len);
     * @endcode
     */
    static uint8_t buildBatteryFrame(uint8_t* buffer, float voltage, float current,
                                      uint32_t capacityUsedMah, uint8_t remainingPercent) {
        // Frame structure:
        // [0] Sync byte (0xC8)
        // [1] Frame length (payload + type + CRC)
        // [2] Frame type (0x08 = Battery)
        // [3-4] Voltage in 0.1V units (big-endian)
        // [5-6] Current in 0.1A units (big-endian)
        // [7-9] Capacity used in mAh (big-endian, 24-bit)
        // [10] Remaining battery percentage
        // [11] CRC
        
        buffer[0] = CRSF_SYNC_BYTE;
        buffer[1] = 10;  // Frame length: 8 bytes payload + type + CRC
        buffer[2] = CRSF_FRAMETYPE_BATTERY_SENSOR;
        
        // Voltage in 0.1V units
        uint16_t voltageValue = (uint16_t)(voltage * 10.0f);
        buffer[3] = (voltageValue >> 8) & 0xFF;  // High byte
        buffer[4] = voltageValue & 0xFF;          // Low byte
        
        // Current in 0.1A units
        uint16_t currentValue = (uint16_t)(current * 10.0f);
        buffer[5] = (currentValue >> 8) & 0xFF;
        buffer[6] = currentValue & 0xFF;
        
        // Capacity used (24-bit, big-endian)
        buffer[7] = (capacityUsedMah >> 16) & 0xFF;
        buffer[8] = (capacityUsedMah >> 8) & 0xFF;
        buffer[9] = capacityUsedMah & 0xFF;
        
        // Remaining percentage
        buffer[10] = remainingPercent;
        
        // CRC over type through remaining
        buffer[11] = CrsfCrc::calculate(&buffer[2], 9);
        
        return 12;
    }

    /**
     * @brief Build a battery sensor frame from raw values
     * 
     * Alternative builder using integer values directly (no floating point).
     * 
     * @param buffer Output buffer (must be at least 12 bytes)
     * @param voltageTenths Voltage in 0.1V units (e.g., 126 = 12.6V)
     * @param currentTenths Current in 0.1A units (e.g., 155 = 15.5A)
     * @param capacityUsedMah Capacity used in mAh
     * @param remainingPercent Remaining battery percentage (0-100)
     * @return uint8_t Number of bytes written to buffer
     */
    static uint8_t buildBatteryFrameRaw(uint8_t* buffer, uint16_t voltageTenths,
                                         uint16_t currentTenths, uint32_t capacityUsedMah,
                                         uint8_t remainingPercent) {
        buffer[0] = CRSF_SYNC_BYTE;
        buffer[1] = 10;
        buffer[2] = CRSF_FRAMETYPE_BATTERY_SENSOR;
        
        buffer[3] = (voltageTenths >> 8) & 0xFF;
        buffer[4] = voltageTenths & 0xFF;
        buffer[5] = (currentTenths >> 8) & 0xFF;
        buffer[6] = currentTenths & 0xFF;
        buffer[7] = (capacityUsedMah >> 16) & 0xFF;
        buffer[8] = (capacityUsedMah >> 8) & 0xFF;
        buffer[9] = capacityUsedMah & 0xFF;
        buffer[10] = remainingPercent;
        
        buffer[11] = CrsfCrc::calculate(&buffer[2], 9);
        
        return 12;
    }

    // ========================================================================
    // GPS Telemetry
    // ========================================================================

    /**
     * @brief Build a GPS telemetry frame
     * 
     * Creates a CRSF GPS frame with position, speed, heading, altitude,
     * and satellite count.
     * 
     * @param buffer Output buffer (must be at least 18 bytes)
     * @param latitude Latitude in degrees (e.g., 37.7749)
     * @param longitude Longitude in degrees (e.g., -122.4194)
     * @param groundSpeedKmh Ground speed in km/h
     * @param headingDeg Heading in degrees (0-360)
     * @param altitudeM Altitude in meters (can be negative)
     * @param satellites Number of satellites (0-255)
     * @return uint8_t Number of bytes written to buffer
     * 
     * @code
     * uint8_t buffer[18];
     * uint8_t len = CrsfTelemetry::buildGpsFrame(buffer, 37.7749, -122.4194, 
     *                                             45.5, 270.0, 150.0, 12);
     * Serial2.write(buffer, len);
     * @endcode
     */
    static uint8_t buildGpsFrame(uint8_t* buffer, float latitude, float longitude,
                                  float groundSpeedKmh, float headingDeg,
                                  float altitudeM, uint8_t satellites) {
        // Frame structure:
        // [0] Sync byte (0xC8)
        // [1] Frame length
        // [2] Frame type (0x02 = GPS)
        // [3-6] Latitude (degrees * 10^7, big-endian, signed)
        // [7-10] Longitude (degrees * 10^7, big-endian, signed)
        // [11-12] Ground speed (km/h * 10, big-endian)
        // [13-14] Heading (degrees * 100, big-endian)
        // [15-16] Altitude (meters + 1000m offset, big-endian)
        // [17] Satellites
        // [18] CRC
        
        buffer[0] = CRSF_SYNC_BYTE;
        buffer[1] = 17;  // Frame length
        buffer[2] = CRSF_FRAMETYPE_GPS;
        
        // Latitude in degrees * 10^7
        int32_t lat = (int32_t)(latitude * 10000000.0f);
        buffer[3] = (lat >> 24) & 0xFF;
        buffer[4] = (lat >> 16) & 0xFF;
        buffer[5] = (lat >> 8) & 0xFF;
        buffer[6] = lat & 0xFF;
        
        // Longitude in degrees * 10^7
        int32_t lon = (int32_t)(longitude * 10000000.0f);
        buffer[7] = (lon >> 24) & 0xFF;
        buffer[8] = (lon >> 16) & 0xFF;
        buffer[9] = (lon >> 8) & 0xFF;
        buffer[10] = lon & 0xFF;
        
        // Ground speed in km/h * 10
        uint16_t speed = (uint16_t)(groundSpeedKmh * 10.0f);
        buffer[11] = (speed >> 8) & 0xFF;
        buffer[12] = speed & 0xFF;
        
        // Heading in degrees * 100
        uint16_t heading = (uint16_t)(headingDeg * 100.0f);
        buffer[13] = (heading >> 8) & 0xFF;
        buffer[14] = heading & 0xFF;
        
        // Altitude in meters + 1000m offset
        uint16_t alt = (uint16_t)(altitudeM + 1000.0f);
        buffer[15] = (alt >> 8) & 0xFF;
        buffer[16] = alt & 0xFF;
        
        // Satellites
        buffer[17] = satellites;
        
        // CRC
        buffer[18] = CrsfCrc::calculate(&buffer[2], 16);
        
        return 19;
    }

    /**
     * @brief Build a GPS frame from raw integer values
     * 
     * @param buffer Output buffer (must be at least 19 bytes)
     * @param latitudeDeg7 Latitude in degrees * 10^7 (signed)
     * @param longitudeDeg7 Longitude in degrees * 10^7 (signed)
     * @param groundSpeedTenths Ground speed in km/h * 10
     * @param headingHundredths Heading in degrees * 100
     * @param altitudeOffset Altitude in meters + 1000m offset
     * @param satellites Number of satellites
     * @return uint8_t Number of bytes written to buffer
     */
    static uint8_t buildGpsFrameRaw(uint8_t* buffer, int32_t latitudeDeg7,
                                     int32_t longitudeDeg7, uint16_t groundSpeedTenths,
                                     uint16_t headingHundredths, uint16_t altitudeOffset,
                                     uint8_t satellites) {
        buffer[0] = CRSF_SYNC_BYTE;
        buffer[1] = 17;
        buffer[2] = CRSF_FRAMETYPE_GPS;
        
        buffer[3] = (latitudeDeg7 >> 24) & 0xFF;
        buffer[4] = (latitudeDeg7 >> 16) & 0xFF;
        buffer[5] = (latitudeDeg7 >> 8) & 0xFF;
        buffer[6] = latitudeDeg7 & 0xFF;
        
        buffer[7] = (longitudeDeg7 >> 24) & 0xFF;
        buffer[8] = (longitudeDeg7 >> 16) & 0xFF;
        buffer[9] = (longitudeDeg7 >> 8) & 0xFF;
        buffer[10] = longitudeDeg7 & 0xFF;
        
        buffer[11] = (groundSpeedTenths >> 8) & 0xFF;
        buffer[12] = groundSpeedTenths & 0xFF;
        buffer[13] = (headingHundredths >> 8) & 0xFF;
        buffer[14] = headingHundredths & 0xFF;
        buffer[15] = (altitudeOffset >> 8) & 0xFF;
        buffer[16] = altitudeOffset & 0xFF;
        buffer[17] = satellites;
        
        buffer[18] = CrsfCrc::calculate(&buffer[2], 16);
        
        return 19;
    }

    // ========================================================================
    // Attitude Telemetry
    // ========================================================================

    /**
     * @brief Build an attitude telemetry frame
     * 
     * Creates a CRSF attitude frame with pitch, roll, and yaw angles.
     * 
     * @param buffer Output buffer (must be at least 10 bytes)
     * @param pitchDeg Pitch angle in degrees (-180 to +180)
     * @param rollDeg Roll angle in degrees (-180 to +180)
     * @param yawDeg Yaw angle in degrees (-180 to +180)
     * @return uint8_t Number of bytes written to buffer
     * 
     * @code
     * uint8_t buffer[10];
     * uint8_t len = CrsfTelemetry::buildAttitudeFrame(buffer, 15.5, -8.2, 90.0);
     * Serial2.write(buffer, len);
     * @endcode
     */
    static uint8_t buildAttitudeFrame(uint8_t* buffer, float pitchDeg,
                                       float rollDeg, float yawDeg) {
        // Frame structure:
        // [0] Sync byte (0xC8)
        // [1] Frame length
        // [2] Frame type (0x1E = Attitude)
        // [3-4] Pitch in radians * 10000 (big-endian, signed)
        // [5-6] Roll in radians * 10000 (big-endian, signed)
        // [7-8] Yaw in radians * 10000 (big-endian, signed)
        // [9] CRC
        
        buffer[0] = CRSF_SYNC_BYTE;
        buffer[1] = 8;  // Frame length: 6 bytes payload + type + CRC
        buffer[2] = CRSF_FRAMETYPE_ATTITUDE;
        
        // Convert degrees to radians * 10000
        const float degToRadScaled = PI / 180.0f * 10000.0f;
        
        int16_t pitch = (int16_t)(pitchDeg * degToRadScaled);
        int16_t roll = (int16_t)(rollDeg * degToRadScaled);
        int16_t yaw = (int16_t)(yawDeg * degToRadScaled);
        
        buffer[3] = (pitch >> 8) & 0xFF;
        buffer[4] = pitch & 0xFF;
        buffer[5] = (roll >> 8) & 0xFF;
        buffer[6] = roll & 0xFF;
        buffer[7] = (yaw >> 8) & 0xFF;
        buffer[8] = yaw & 0xFF;
        
        // CRC over type through yaw
        buffer[9] = CrsfCrc::calculate(&buffer[2], 7);
        
        return 10;
    }

    /**
     * @brief Build an attitude frame from raw radian values
     * 
     * @param buffer Output buffer (must be at least 10 bytes)
     * @param pitchRad10000 Pitch in radians * 10000 (signed)
     * @param rollRad10000 Roll in radians * 10000 (signed)
     * @param yawRad10000 Yaw in radians * 10000 (signed)
     * @return uint8_t Number of bytes written to buffer
     */
    static uint8_t buildAttitudeFrameRaw(uint8_t* buffer, int16_t pitchRad10000,
                                          int16_t rollRad10000, int16_t yawRad10000) {
        buffer[0] = CRSF_SYNC_BYTE;
        buffer[1] = 8;
        buffer[2] = CRSF_FRAMETYPE_ATTITUDE;
        
        buffer[3] = (pitchRad10000 >> 8) & 0xFF;
        buffer[4] = pitchRad10000 & 0xFF;
        buffer[5] = (rollRad10000 >> 8) & 0xFF;
        buffer[6] = rollRad10000 & 0xFF;
        buffer[7] = (yawRad10000 >> 8) & 0xFF;
        buffer[8] = yawRad10000 & 0xFF;
        
        buffer[9] = CrsfCrc::calculate(&buffer[2], 7);
        
        return 10;
    }

    // ========================================================================
    // Variometer Telemetry
    // ========================================================================

    /**
     * @brief Build a variometer (vertical speed) telemetry frame
     * 
     * Creates a CRSF variometer frame with vertical speed.
     * 
     * @param buffer Output buffer (must be at least 6 bytes)
     * @param verticalSpeedMs Vertical speed in m/s (positive = up, negative = down)
     * @return uint8_t Number of bytes written to buffer
     * 
     * @code
     * uint8_t buffer[6];
     * uint8_t len = CrsfTelemetry::buildVariometerFrame(buffer, 2.5);  // Climbing at 2.5 m/s
     * Serial2.write(buffer, len);
     * @endcode
     */
    static uint8_t buildVariometerFrame(uint8_t* buffer, float verticalSpeedMs) {
        // Frame structure:
        // [0] Sync byte (0xC8)
        // [1] Frame length
        // [2] Frame type (0x07 = Vario)
        // [3-4] Vertical speed in cm/s (big-endian, signed)
        // [5] CRC
        
        buffer[0] = CRSF_SYNC_BYTE;
        buffer[1] = 4;  // Frame length
        buffer[2] = CRSF_FRAMETYPE_VARIO;
        
        // Vertical speed in cm/s
        int16_t vspeed = (int16_t)(verticalSpeedMs * 100.0f);
        buffer[3] = (vspeed >> 8) & 0xFF;
        buffer[4] = vspeed & 0xFF;
        
        buffer[5] = CrsfCrc::calculate(&buffer[2], 3);
        
        return 6;
    }

    /**
     * @brief Build a variometer frame from raw value
     * 
     * @param buffer Output buffer (must be at least 6 bytes)
     * @param verticalSpeedCms Vertical speed in cm/s (signed)
     * @return uint8_t Number of bytes written to buffer
     */
    static uint8_t buildVariometerFrameRaw(uint8_t* buffer, int16_t verticalSpeedCms) {
        buffer[0] = CRSF_SYNC_BYTE;
        buffer[1] = 4;
        buffer[2] = CRSF_FRAMETYPE_VARIO;
        
        buffer[3] = (verticalSpeedCms >> 8) & 0xFF;
        buffer[4] = verticalSpeedCms & 0xFF;
        
        buffer[5] = CrsfCrc::calculate(&buffer[2], 3);
        
        return 6;
    }

    // ========================================================================
    // Barometric Altitude Telemetry
    // ========================================================================

    /**
     * @brief Build a barometric altitude telemetry frame
     * 
     * Creates a CRSF barometric altitude frame. This is separate from
     * GPS altitude and represents pressure-derived altitude.
     * 
     * @param buffer Output buffer (must be at least 8 bytes)
     * @param altitudeM Altitude in meters
     * @param verticalSpeedMs Vertical speed in m/s (optional, can be 0)
     * @return uint8_t Number of bytes written to buffer
     * 
     * @code
     * uint8_t buffer[8];
     * uint8_t len = CrsfTelemetry::buildBaroAltitudeFrame(buffer, 1250.5, 1.2);
     * Serial2.write(buffer, len);
     * @endcode
     */
    static uint8_t buildBaroAltitudeFrame(uint8_t* buffer, float altitudeM,
                                           float verticalSpeedMs = 0.0f) {
        // Frame structure:
        // [0] Sync byte (0xC8)
        // [1] Frame length
        // [2] Frame type (0x09 = Baro Altitude)
        // [3-4] Altitude in decimeters (0.1m) + 10000dm offset (big-endian)
        // [5-6] Vertical speed in cm/s (big-endian, signed)
        // [7] CRC
        
        buffer[0] = CRSF_SYNC_BYTE;
        buffer[1] = 6;  // Frame length
        buffer[2] = CRSF_FRAMETYPE_BARO_ALTITUDE;
        
        // Altitude in decimeters + 10000dm (1000m) offset
        uint16_t alt = (uint16_t)((altitudeM * 10.0f) + 10000.0f);
        buffer[3] = (alt >> 8) & 0xFF;
        buffer[4] = alt & 0xFF;
        
        // Vertical speed in cm/s
        int16_t vspeed = (int16_t)(verticalSpeedMs * 100.0f);
        buffer[5] = (vspeed >> 8) & 0xFF;
        buffer[6] = vspeed & 0xFF;
        
        buffer[7] = CrsfCrc::calculate(&buffer[2], 5);
        
        return 8;
    }

    // ========================================================================
    // Flight Mode Telemetry
    // ========================================================================

    /**
     * @brief Build a flight mode telemetry frame
     * 
     * Creates a CRSF flight mode frame containing a text string
     * that describes the current flight mode.
     * 
     * @param buffer Output buffer (must be at least strlen(mode) + 5 bytes)
     * @param mode Flight mode string (e.g., "ACRO", "ANGLE", "HORIZON", "GPS")
     * @return uint8_t Number of bytes written to buffer
     * 
     * @code
     * uint8_t buffer[32];
     * uint8_t len = CrsfTelemetry::buildFlightModeFrame(buffer, "ACRO");
     * Serial2.write(buffer, len);
     * @endcode
     * 
     * @note The mode string should be kept short (typically 4-16 characters)
     *       for proper display on radio handsets.
     */
    static uint8_t buildFlightModeFrame(uint8_t* buffer, const char* mode) {
        // Frame structure:
        // [0] Sync byte (0xC8)
        // [1] Frame length
        // [2] Frame type (0x21 = Flight Mode)
        // [3..n] Mode string (null-terminated)
        // [n+1] CRC
        
        buffer[0] = CRSF_SYNC_BYTE;
        buffer[2] = CRSF_FRAMETYPE_FLIGHT_MODE;
        
        // Copy mode string including null terminator
        uint8_t modeLen = 0;
        while (mode[modeLen] != '\0' && modeLen < 14) {  // Max 14 chars
            buffer[3 + modeLen] = mode[modeLen];
            modeLen++;
        }
        buffer[3 + modeLen] = '\0';  // Null terminator
        modeLen++;
        
        // Frame length = mode string length (with null) + type + CRC
        buffer[1] = modeLen + 2;
        
        // CRC over type and mode string
        buffer[3 + modeLen] = CrsfCrc::calculate(&buffer[2], modeLen + 1);
        
        return 4 + modeLen;  // sync + length + type + mode + CRC
    }

    // ========================================================================
    // Device Info Frame
    // ========================================================================

    /**
     * @brief Build a device info response frame
     * 
     * Creates a CRSF device info frame typically sent in response to
     * a device ping request. This identifies your device to the network.
     * 
     * @param buffer Output buffer (must be at least 32 bytes)
     * @param deviceName Device name string (e.g., "My Flight Controller")
     * @param serialNumber Serial number (4 bytes)
     * @param hardwareVersion Hardware version
     * @param softwareVersion Software version
     * @return uint8_t Number of bytes written to buffer
     */
    static uint8_t buildDeviceInfoFrame(uint8_t* buffer, const char* deviceName,
                                         uint32_t serialNumber, uint8_t hardwareVersion,
                                         uint8_t softwareVersion) {
        // Frame structure:
        // [0] Sync byte
        // [1] Frame length
        // [2] Frame type (0x29 = Device Info)
        // [3] Destination address
        // [4] Origin address
        // [5..n] Device name (null-terminated)
        // [n+1..n+4] Serial number (4 bytes)
        // [n+5] Hardware version
        // [n+6] Software version
        // [n+7] Number of parameters
        // [n+8] Protocol version
        // [n+9] CRC
        
        buffer[0] = CRSF_SYNC_BYTE;
        buffer[2] = CRSF_FRAMETYPE_DEVICE_INFO;
        buffer[3] = CRSF_ADDRESS_RADIO_TRANSMITTER;
        buffer[4] = CRSF_ADDRESS_FLIGHT_CONTROLLER;
        
        // Device name
        uint8_t nameLen = 0;
        while (deviceName[nameLen] != '\0' && nameLen < 16) {
            buffer[5 + nameLen] = deviceName[nameLen];
            nameLen++;
        }
        buffer[5 + nameLen] = '\0';
        nameLen++;
        
        uint8_t pos = 5 + nameLen;
        
        // Serial number (4 bytes, big-endian)
        buffer[pos++] = (serialNumber >> 24) & 0xFF;
        buffer[pos++] = (serialNumber >> 16) & 0xFF;
        buffer[pos++] = (serialNumber >> 8) & 0xFF;
        buffer[pos++] = serialNumber & 0xFF;
        
        // Hardware version
        buffer[pos++] = hardwareVersion;
        
        // Software version
        buffer[pos++] = softwareVersion;
        
        // Number of parameters (0 = none)
        buffer[pos++] = 0;
        
        // Protocol version
        buffer[pos++] = 0;
        
        // Frame length
        buffer[1] = pos - 1;  // Everything after length byte minus CRC
        
        // CRC
        buffer[pos] = CrsfCrc::calculate(&buffer[2], pos - 2);
        
        return pos + 1;
    }

    // ========================================================================
    // Heartbeat Frame
    // ========================================================================

    /**
     * @brief Build a heartbeat frame
     * 
     * Creates a simple heartbeat frame to indicate the device is alive.
     * Can be sent periodically to maintain connection awareness.
     * 
     * @param buffer Output buffer (must be at least 6 bytes)
     * @param originAddress Address of the sending device
     * @return uint8_t Number of bytes written to buffer
     */
    static uint8_t buildHeartbeatFrame(uint8_t* buffer,
                                        uint8_t originAddress = CRSF_ADDRESS_FLIGHT_CONTROLLER) {
        buffer[0] = CRSF_SYNC_BYTE;
        buffer[1] = 4;
        buffer[2] = CRSF_FRAMETYPE_HEARTBEAT;
        buffer[3] = CRSF_ADDRESS_BROADCAST;
        buffer[4] = originAddress;
        buffer[5] = CrsfCrc::calculate(&buffer[2], 3);
        
        return 6;
    }
};

#endif // CRSF_TELEMETRY_H
