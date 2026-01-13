/**
 * @file CrsfProtocol.h
 * @brief CRSF Protocol constants, types, and data structures
 * 
 * This header defines all the constants, enumerations, and data structures
 * used by the CRSF (Crossfire) protocol, which is the underlying protocol
 * for ExpressLRS (ELRS) communication.
 * 
 * @author Austin McChord
 * @version 1.0.0
 * @license MIT
 */

#ifndef CRSF_PROTOCOL_H
#define CRSF_PROTOCOL_H

#include <Arduino.h>

// ============================================================================
// Protocol Constants
// ============================================================================

/**
 * @brief CRSF sync byte that marks the start of every frame
 */
#define CRSF_SYNC_BYTE              0xC8

/**
 * @brief Maximum total packet size including sync, length, type, payload, and CRC
 */
#define CRSF_MAX_PACKET_SIZE        64

/**
 * @brief Maximum payload size (packet size minus sync, length, and CRC bytes)
 */
#define CRSF_MAX_PAYLOAD_SIZE       62

/**
 * @brief Number of RC channels in CRSF protocol
 */
#define CRSF_NUM_CHANNELS           16

/**
 * @brief Minimum CRSF channel value (corresponds to ~988us PWM)
 */
#define CRSF_CHANNEL_VALUE_MIN      172

/**
 * @brief Center/mid CRSF channel value (corresponds to ~1500us PWM)
 */
#define CRSF_CHANNEL_VALUE_MID      992

/**
 * @brief Maximum CRSF channel value (corresponds to ~2012us PWM)
 */
#define CRSF_CHANNEL_VALUE_MAX      1811

/**
 * @brief Default connection timeout in milliseconds
 * 
 * If no valid frames are received within this time, connection is considered lost.
 */
#define CRSF_CONNECTION_TIMEOUT_MS  1000

/**
 * @brief Frame timeout in milliseconds
 * 
 * Maximum time allowed between bytes within a single frame.
 */
#define CRSF_FRAME_TIMEOUT_MS       10

// ============================================================================
// Frame Types
// ============================================================================

/**
 * @brief GPS position data frame type
 */
#define CRSF_FRAMETYPE_GPS                  0x02

/**
 * @brief Variometer (vertical speed) frame type
 */
#define CRSF_FRAMETYPE_VARIO                0x07

/**
 * @brief Battery sensor telemetry frame type
 */
#define CRSF_FRAMETYPE_BATTERY_SENSOR       0x08

/**
 * @brief Barometric altitude frame type
 */
#define CRSF_FRAMETYPE_BARO_ALTITUDE        0x09

/**
 * @brief Heartbeat frame type
 */
#define CRSF_FRAMETYPE_HEARTBEAT            0x0B

/**
 * @brief Link statistics frame type (RSSI, LQ, SNR, etc.)
 */
#define CRSF_FRAMETYPE_LINK_STATISTICS      0x14

/**
 * @brief RC channels packed frame type (16 channels, 11 bits each)
 */
#define CRSF_FRAMETYPE_RC_CHANNELS_PACKED   0x16

/**
 * @brief Subset of RC channels frame type
 */
#define CRSF_FRAMETYPE_SUBSET_RC_CHANNELS   0x17

/**
 * @brief Link statistics for RX frame type
 */
#define CRSF_FRAMETYPE_LINK_RX_ID           0x1C

/**
 * @brief Link statistics for TX frame type
 */
#define CRSF_FRAMETYPE_LINK_TX_ID           0x1D

/**
 * @brief Attitude (pitch, roll, yaw) frame type
 */
#define CRSF_FRAMETYPE_ATTITUDE             0x1E

/**
 * @brief Flight mode string frame type
 */
#define CRSF_FRAMETYPE_FLIGHT_MODE          0x21

/**
 * @brief Device ping request frame type
 */
#define CRSF_FRAMETYPE_DEVICE_PING          0x28

/**
 * @brief Device info response frame type
 */
#define CRSF_FRAMETYPE_DEVICE_INFO          0x29

/**
 * @brief Parameter settings entry frame type
 */
#define CRSF_FRAMETYPE_PARAMETER_SETTINGS   0x2B

/**
 * @brief Parameter read request frame type
 */
#define CRSF_FRAMETYPE_PARAMETER_READ       0x2C

/**
 * @brief Parameter write request frame type
 */
#define CRSF_FRAMETYPE_PARAMETER_WRITE      0x2D

/**
 * @brief ELRS status frame type
 */
#define CRSF_FRAMETYPE_ELRS_STATUS          0x2E

/**
 * @brief Command frame type (used for bind, model select, etc.)
 */
#define CRSF_FRAMETYPE_COMMAND              0x32

/**
 * @brief Radio ID frame type
 */
#define CRSF_FRAMETYPE_RADIO_ID             0x3A

// ============================================================================
// Device Addresses
// ============================================================================

/**
 * @brief Broadcast address (all devices)
 */
#define CRSF_ADDRESS_BROADCAST              0x00

/**
 * @brief USB device address
 */
#define CRSF_ADDRESS_USB                    0x10

/**
 * @brief Bluetooth module address
 */
#define CRSF_ADDRESS_BLUETOOTH              0x12

/**
 * @brief TBS Core PNP Pro address
 */
#define CRSF_ADDRESS_TBS_CORE_PNP_PRO       0x80

/**
 * @brief Current sensor address
 */
#define CRSF_ADDRESS_CURRENT_SENSOR         0xC0

/**
 * @brief GPS module address
 */
#define CRSF_ADDRESS_GPS                    0xC2

/**
 * @brief TBS Blackbox address
 */
#define CRSF_ADDRESS_TBS_BLACKBOX           0xC4

/**
 * @brief Flight controller address (also used as sync byte)
 */
#define CRSF_ADDRESS_FLIGHT_CONTROLLER      0xC8

/**
 * @brief Race tag address
 */
#define CRSF_ADDRESS_RACE_TAG               0xCC

/**
 * @brief Radio transmitter (handset) address
 */
#define CRSF_ADDRESS_RADIO_TRANSMITTER      0xEA

/**
 * @brief CRSF receiver module address
 */
#define CRSF_ADDRESS_CRSF_RECEIVER          0xEC

/**
 * @brief CRSF transmitter module address
 */
#define CRSF_ADDRESS_CRSF_TRANSMITTER       0xEE

// ============================================================================
// Command IDs
// ============================================================================

/**
 * @brief General command ID
 */
#define CRSF_COMMAND_SUBCMD_GENERAL         0x0A

/**
 * @brief Receiver-specific command ID
 */
#define CRSF_COMMAND_SUBCMD_RX              0x10

/**
 * @brief Bind command sub-ID
 */
#define CRSF_COMMAND_SUBCMD_RX_BIND         0x01

/**
 * @brief Model select command ID
 */
#define CRSF_COMMAND_MODEL_SELECT           0x05

// ============================================================================
// Enumerations
// ============================================================================

/**
 * @brief Connection state enumeration
 * 
 * Represents the current state of the CRSF connection.
 */
enum CrsfState {
    /**
     * @brief No serial data being received at all
     */
    CRSF_STATE_NO_SERIAL = 0,
    
    /**
     * @brief Receiving CRSF frames but no RF link (LQ = 0)
     * 
     * This typically means the receiver is powered but not connected
     * to a transmitter.
     */
    CRSF_STATE_NO_LINK = 1,
    
    /**
     * @brief Bind mode has been requested
     */
    CRSF_STATE_BINDING = 2,
    
    /**
     * @brief Fully connected with valid RF link (LQ > 0)
     */
    CRSF_STATE_CONNECTED = 3
};

/**
 * @brief RF Mode enumeration (packet rate)
 * 
 * These values correspond to the rfMode field in link statistics.
 */
enum CrsfRfMode {
    CRSF_RF_MODE_4HZ = 0,
    CRSF_RF_MODE_25HZ = 1,
    CRSF_RF_MODE_50HZ = 2,
    CRSF_RF_MODE_100HZ = 3,
    CRSF_RF_MODE_100HZ_FULL = 4,
    CRSF_RF_MODE_150HZ = 5,
    CRSF_RF_MODE_200HZ = 6,
    CRSF_RF_MODE_250HZ = 7,
    CRSF_RF_MODE_333HZ_FULL = 8,
    CRSF_RF_MODE_500HZ = 9,
    CRSF_RF_MODE_D250HZ = 10,
    CRSF_RF_MODE_D500HZ = 11,
    CRSF_RF_MODE_F500HZ = 12,
    CRSF_RF_MODE_F1000HZ = 13
};

/**
 * @brief TX Power levels in milliwatts
 */
enum CrsfTxPower {
    CRSF_TX_POWER_0MW = 0,
    CRSF_TX_POWER_10MW = 1,
    CRSF_TX_POWER_25MW = 2,
    CRSF_TX_POWER_100MW = 3,
    CRSF_TX_POWER_500MW = 4,
    CRSF_TX_POWER_1000MW = 5,
    CRSF_TX_POWER_2000MW = 6,
    CRSF_TX_POWER_250MW = 7,
    CRSF_TX_POWER_50MW = 8
};

// ============================================================================
// Data Structures
// ============================================================================

/**
 * @brief Link statistics data structure
 * 
 * Contains all the radio link quality metrics received from the
 * CRSF_FRAMETYPE_LINK_STATISTICS frame.
 */
struct CrsfLinkStats {
    /**
     * @brief Uplink RSSI for antenna 1 (dBm * -1, so 120 = -120dBm)
     */
    uint8_t uplinkRssi1;
    
    /**
     * @brief Uplink RSSI for antenna 2 (dBm * -1)
     */
    uint8_t uplinkRssi2;
    
    /**
     * @brief Uplink Link Quality percentage (0-100)
     * 
     * Percentage of packets successfully received over the last second.
     */
    uint8_t uplinkLinkQuality;
    
    /**
     * @brief Uplink Signal-to-Noise Ratio in dB (signed)
     */
    int8_t uplinkSnr;
    
    /**
     * @brief Currently active antenna (0 or 1 for diversity receivers)
     */
    uint8_t activeAntenna;
    
    /**
     * @brief RF Mode / packet rate (see CrsfRfMode enum)
     */
    uint8_t rfMode;
    
    /**
     * @brief Uplink TX power index (see CrsfTxPower enum)
     */
    uint8_t uplinkTxPower;
    
    /**
     * @brief Downlink RSSI (dBm * -1)
     */
    uint8_t downlinkRssi;
    
    /**
     * @brief Downlink Link Quality percentage (0-100)
     */
    uint8_t downlinkLinkQuality;
    
    /**
     * @brief Downlink Signal-to-Noise Ratio in dB (signed)
     */
    int8_t downlinkSnr;
};

/**
 * @brief Frame statistics for debugging and monitoring
 * 
 * Tracks counts of different frame types and errors.
 */
struct CrsfFrameStats {
    /**
     * @brief Total number of valid frames received
     */
    uint32_t totalFrames;
    
    /**
     * @brief Number of RC channel frames received
     */
    uint32_t channelFrames;
    
    /**
     * @brief Number of link statistics frames received
     */
    uint32_t linkStatsFrames;
    
    /**
     * @brief Number of other frame types received
     */
    uint32_t otherFrames;
    
    /**
     * @brief Number of frames that failed CRC validation
     */
    uint32_t crcErrors;
    
    /**
     * @brief Type of the most recently received frame
     */
    uint8_t lastFrameType;
};

/**
 * @brief RC channel data container
 * 
 * Holds all 16 RC channels in both raw CRSF format and microseconds.
 */
struct CrsfChannels {
    /**
     * @brief Raw channel values in CRSF format (172-1811)
     */
    uint16_t raw[CRSF_NUM_CHANNELS];
    
    /**
     * @brief Channel values converted to microseconds (1000-2000)
     */
    uint16_t us[CRSF_NUM_CHANNELS];
};

/**
 * @brief GPS position data structure
 */
struct CrsfGpsData {
    /**
     * @brief Latitude in degrees * 10^7 (signed)
     */
    int32_t latitude;
    
    /**
     * @brief Longitude in degrees * 10^7 (signed)
     */
    int32_t longitude;
    
    /**
     * @brief Ground speed in km/h * 10
     */
    uint16_t groundSpeed;
    
    /**
     * @brief Heading in degrees * 100 (0-36000)
     */
    uint16_t heading;
    
    /**
     * @brief Altitude in meters + 1000m offset
     */
    uint16_t altitude;
    
    /**
     * @brief Number of satellites in view
     */
    uint8_t satellites;
};

/**
 * @brief Battery sensor data structure
 */
struct CrsfBatteryData {
    /**
     * @brief Voltage in 0.1V units (e.g., 126 = 12.6V)
     */
    uint16_t voltage;
    
    /**
     * @brief Current in 0.1A units (e.g., 145 = 14.5A)
     */
    uint16_t current;
    
    /**
     * @brief Capacity used in mAh (24-bit value)
     */
    uint32_t capacityUsed;
    
    /**
     * @brief Remaining battery percentage (0-100)
     */
    uint8_t remaining;
};

/**
 * @brief Attitude (orientation) data structure
 */
struct CrsfAttitudeData {
    /**
     * @brief Pitch angle in radians * 10000 (signed)
     */
    int16_t pitch;
    
    /**
     * @brief Roll angle in radians * 10000 (signed)
     */
    int16_t roll;
    
    /**
     * @brief Yaw angle in radians * 10000 (signed)
     */
    int16_t yaw;
};

// ============================================================================
// Callback Type Definitions
// ============================================================================

/**
 * @brief Callback type for RC channel updates
 * 
 * @param channels Pointer to the channel data structure
 */
typedef void (*CrsfChannelsCallback)(const CrsfChannels* channels);

/**
 * @brief Callback type for link statistics updates
 * 
 * @param stats Pointer to the link statistics structure
 */
typedef void (*CrsfLinkStatsCallback)(const CrsfLinkStats* stats);

/**
 * @brief Callback type for raw frame data
 * 
 * Called for every valid frame received, allowing custom processing.
 * 
 * @param frameType The frame type byte
 * @param payload Pointer to the frame payload (after type byte)
 * @param payloadLength Length of the payload in bytes
 */
typedef void (*CrsfRawFrameCallback)(uint8_t frameType, const uint8_t* payload, uint8_t payloadLength);

/**
 * @brief Callback type for connection state changes
 * 
 * @param newState The new connection state
 * @param oldState The previous connection state
 */
typedef void (*CrsfStateCallback)(CrsfState newState, CrsfState oldState);

#endif // CRSF_PROTOCOL_H
