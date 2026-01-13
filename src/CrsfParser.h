/**
 * @file CrsfParser.h
 * @brief CRSF frame parser with callback support
 * 
 * Parses incoming CRSF serial data, extracts RC channels and link statistics,
 * and provides callback-based notification of events.
 * 
 * @author Austin McChord
 * @version 1.0.0
 * @license MIT
 */

#ifndef CRSF_PARSER_H
#define CRSF_PARSER_H

#include "CrsfProtocol.h"
#include "CrsfCrc.h"

/**
 * @brief CRSF frame parser class
 * 
 * This class handles parsing of incoming CRSF serial data from an ExpressLRS
 * receiver (or any CRSF-compatible device). It extracts RC channel values,
 * link statistics, and other telemetry data.
 * 
 * Features:
 * - Non-blocking byte-by-byte parsing
 * - Automatic frame synchronization
 * - CRC validation
 * - Optional callbacks for real-time event handling
 * - Timeout detection for connection state management
 * - Bind command generation
 * 
 * @code
 * // Basic usage
 * CrsfParser parser;
 * 
 * void setup() {
 *     Serial2.begin(420000, SERIAL_8N1, RX_PIN, TX_PIN);
 *     
 *     // Optional: Set up callbacks
 *     parser.setChannelsCallback([](const CrsfChannels* ch) {
 *         Serial.printf("CH1: %d\n", ch->us[0]);
 *     });
 * }
 * 
 * void loop() {
 *     // Feed incoming bytes to the parser
 *     while (Serial2.available()) {
 *         parser.processByte(Serial2.read());
 *     }
 *     
 *     // Update state (checks for timeouts)
 *     parser.update();
 *     
 *     // Read channels directly
 *     uint16_t throttle = parser.getChannelUs(2);
 * }
 * @endcode
 */
class CrsfParser {
public:
    /**
     * @brief Constructor
     * 
     * Initializes the parser with default settings. Call reset() to
     * clear all state if needed.
     */
    CrsfParser() {
        reset();
    }

    /**
     * @brief Reset the parser to initial state
     * 
     * Clears all channels, statistics, and connection state.
     * Useful when reinitializing or changing serial connections.
     */
    void reset() {
        _state = CRSF_STATE_NO_SERIAL;
        _lastFrameTime = 0;
        _lastLinkStatsTime = 0;
        _framePos = 0;
        _frameLength = 0;
        memset(&_channels, 0, sizeof(_channels));
        memset(&_linkStats, 0, sizeof(_linkStats));
        memset(&_frameStats, 0, sizeof(_frameStats));
        _bindingRequested = false;
        _bindingSent = false;
        _hasEverReceivedLink = false;
        
        // Clear callbacks
        _channelsCallback = nullptr;
        _linkStatsCallback = nullptr;
        _rawFrameCallback = nullptr;
        _stateCallback = nullptr;
    }

    // ========================================================================
    // Callback Registration
    // ========================================================================

    /**
     * @brief Set callback for RC channel updates
     * 
     * Called whenever a new RC channels frame is received and parsed.
     * 
     * @param callback Function pointer or lambda to call
     */
    void setChannelsCallback(CrsfChannelsCallback callback) {
        _channelsCallback = callback;
    }

    /**
     * @brief Set callback for link statistics updates
     * 
     * Called whenever a new link statistics frame is received.
     * 
     * @param callback Function pointer or lambda to call
     */
    void setLinkStatsCallback(CrsfLinkStatsCallback callback) {
        _linkStatsCallback = callback;
    }

    /**
     * @brief Set callback for raw frame data
     * 
     * Called for every valid frame, allowing custom processing of
     * frame types not directly handled by the parser.
     * 
     * @param callback Function pointer or lambda to call
     */
    void setRawFrameCallback(CrsfRawFrameCallback callback) {
        _rawFrameCallback = callback;
    }

    /**
     * @brief Set callback for connection state changes
     * 
     * Called whenever the connection state changes (e.g., connected to disconnected).
     * 
     * @param callback Function pointer or lambda to call
     */
    void setStateCallback(CrsfStateCallback callback) {
        _stateCallback = callback;
    }

    // ========================================================================
    // Data Processing
    // ========================================================================

    /**
     * @brief Process a single incoming byte
     * 
     * Feed bytes from your serial port to this method one at a time.
     * The parser handles synchronization, buffering, and frame validation.
     * 
     * @param byte The received byte
     * @return bool True if a complete valid frame was just parsed
     * 
     * @code
     * while (Serial2.available()) {
     *     if (parser.processByte(Serial2.read())) {
     *         // A complete frame was just received
     *     }
     * }
     * @endcode
     */
    bool processByte(uint8_t byte) {
        uint32_t now = millis();
        
        // Reset frame if too much time has passed between bytes
        if (_framePos > 0 && (now - _frameStartTime) > CRSF_FRAME_TIMEOUT_MS) {
            _framePos = 0;
        }

        // Look for sync byte
        if (_framePos == 0) {
            if (byte == CRSF_SYNC_BYTE) {
                _frameBuffer[_framePos++] = byte;
                _frameStartTime = now;
            }
            return false;
        }

        // Get frame length
        if (_framePos == 1) {
            if (byte > CRSF_MAX_PAYLOAD_SIZE || byte < 2) {
                _framePos = 0;
                return false;
            }
            _frameLength = byte;
            _frameBuffer[_framePos++] = byte;
            return false;
        }

        // Store remaining bytes
        _frameBuffer[_framePos++] = byte;

        // Check if we have complete frame (sync + length + payload)
        if (_framePos >= _frameLength + 2) {
            bool valid = processFrame();
            _framePos = 0;
            return valid;
        }

        return false;
    }

    /**
     * @brief Process multiple bytes at once
     * 
     * Convenience method to process a buffer of bytes.
     * 
     * @param data Pointer to the byte buffer
     * @param length Number of bytes to process
     * @return uint8_t Number of complete frames parsed
     */
    uint8_t processBytes(const uint8_t* data, size_t length) {
        uint8_t framesReceived = 0;
        for (size_t i = 0; i < length; i++) {
            if (processByte(data[i])) {
                framesReceived++;
            }
        }
        return framesReceived;
    }

    /**
     * @brief Update connection state
     * 
     * Call this regularly (e.g., in your main loop) to update the
     * connection state based on timeout detection.
     * 
     * @note This should be called even when no data is being received
     *       to properly detect disconnection.
     */
    void update() {
        uint32_t now = millis();
        CrsfState prevState = _state;
        
        // Check binding timeout
        if (_state == CRSF_STATE_BINDING) {
            if (now - _bindingStartTime > 30000) {
                // Binding timeout after 30 seconds
                _bindingRequested = false;
                _bindingSent = false;
                // Fall through to normal state detection
            } else {
                return;  // Stay in binding state
            }
        }
        
        // Determine state based on what we're receiving
        if (_lastFrameTime == 0 || (now - _lastFrameTime) > CRSF_CONNECTION_TIMEOUT_MS) {
            // No frames at all or timeout
            _state = CRSF_STATE_NO_SERIAL;
        } else if (_linkStats.uplinkLinkQuality > 0 && 
                   _lastLinkStatsTime > 0 && 
                   (now - _lastLinkStatsTime) < CRSF_CONNECTION_TIMEOUT_MS) {
            // Have link stats with LQ > 0 = connected to TX
            _state = CRSF_STATE_CONNECTED;
            _hasEverReceivedLink = true;
        } else {
            // Getting frames but no RF link
            _state = CRSF_STATE_NO_LINK;
        }
        
        // Notify state change
        if (_state != prevState && _stateCallback != nullptr) {
            _stateCallback(_state, prevState);
        }
    }

    // ========================================================================
    // Channel Access
    // ========================================================================

    /**
     * @brief Get raw channel value
     * 
     * Returns the channel value in CRSF format (172-1811).
     * 
     * @param channel Channel index (0-15)
     * @return uint16_t Raw channel value, or CRSF_CHANNEL_VALUE_MID if invalid
     */
    uint16_t getChannel(uint8_t channel) const {
        if (channel < CRSF_NUM_CHANNELS) {
            return _channels.raw[channel];
        }
        return CRSF_CHANNEL_VALUE_MID;
    }

    /**
     * @brief Get channel value in microseconds
     * 
     * Returns the channel value mapped to standard PWM range (1000-2000us).
     * 
     * @param channel Channel index (0-15)
     * @return uint16_t Channel value in microseconds
     */
    uint16_t getChannelUs(uint8_t channel) const {
        if (channel < CRSF_NUM_CHANNELS) {
            return _channels.us[channel];
        }
        return 1500;
    }

    /**
     * @brief Get all channels
     * 
     * @return const CrsfChannels& Reference to the channels structure
     */
    const CrsfChannels& getChannels() const {
        return _channels;
    }

    // ========================================================================
    // Link Statistics Access
    // ========================================================================

    /**
     * @brief Get link statistics
     * 
     * @return const CrsfLinkStats& Reference to the link statistics structure
     */
    const CrsfLinkStats& getLinkStats() const {
        return _linkStats;
    }

    /**
     * @brief Get frame statistics
     * 
     * @return const CrsfFrameStats& Reference to the frame statistics structure
     */
    const CrsfFrameStats& getFrameStats() const {
        return _frameStats;
    }

    /**
     * @brief Get RSSI in dBm
     * 
     * Returns the best (strongest) RSSI value from either antenna.
     * 
     * @return int8_t RSSI value in dBm (negative), or 0 if no signal
     */
    int8_t getRssiDbm() const {
        uint8_t rssi1 = _linkStats.uplinkRssi1;
        uint8_t rssi2 = _linkStats.uplinkRssi2;
        
        // Use the better (lower negative value = stronger) RSSI
        // RSSI of 0 means no data, so prefer non-zero values
        uint8_t rssi;
        if (rssi1 == 0) {
            rssi = rssi2;
        } else if (rssi2 == 0) {
            rssi = rssi1;
        } else {
            rssi = min(rssi1, rssi2);
        }
        
        if (rssi == 0) {
            return 0;  // No signal
        }
        return -static_cast<int8_t>(rssi);
    }

    /**
     * @brief Get link quality percentage
     * 
     * @return uint8_t Link quality (0-100%)
     */
    uint8_t getLinkQuality() const {
        return _linkStats.uplinkLinkQuality;
    }

    /**
     * @brief Check if there is an active RF link
     * 
     * @return bool True if link quality is greater than 0
     */
    bool hasRfLink() const {
        return _linkStats.uplinkLinkQuality > 0;
    }

    // ========================================================================
    // State Access
    // ========================================================================

    /**
     * @brief Get current connection state
     * 
     * @return CrsfState Current state (NO_SERIAL, NO_LINK, BINDING, or CONNECTED)
     */
    CrsfState getState() const {
        return _state;
    }

    /**
     * @brief Get state as human-readable string
     * 
     * @return const char* State description string
     */
    const char* getStateString() const {
        switch (_state) {
            case CRSF_STATE_NO_SERIAL:
                return "NO SERIAL";
            case CRSF_STATE_NO_LINK:
                return "NO RF LINK";
            case CRSF_STATE_BINDING:
                return "BINDING";
            case CRSF_STATE_CONNECTED:
                return "CONNECTED";
            default:
                return "UNKNOWN";
        }
    }

    /**
     * @brief Check if connection has ever been established
     * 
     * @return bool True if RF link was received at least once
     */
    bool hasEverConnected() const {
        return _hasEverReceivedLink;
    }

    /**
     * @brief Get time since last valid frame
     * 
     * @return uint32_t Milliseconds since last frame, or UINT32_MAX if never received
     */
    uint32_t getTimeSinceLastFrame() const {
        if (_lastFrameTime == 0) {
            return UINT32_MAX;
        }
        return millis() - _lastFrameTime;
    }

    // ========================================================================
    // Binding
    // ========================================================================

    /**
     * @brief Request bind mode
     * 
     * Initiates the binding process. After calling this, check needsSendBind()
     * and call buildBindCommand() to generate the bind frame.
     */
    void requestBind() {
        _bindingRequested = true;
        _bindingSent = false;
        _state = CRSF_STATE_BINDING;
        _bindingStartTime = millis();
    }

    /**
     * @brief Check if bind command needs to be sent
     * 
     * @return bool True if bind was requested but command not yet built/sent
     */
    bool needsSendBind() const {
        return _bindingRequested && !_bindingSent;
    }

    /**
     * @brief Mark bind command as sent
     * 
     * Call this after you've sent the bind command frame.
     */
    void markBindSent() {
        _bindingSent = true;
    }

    /**
     * @brief Cancel binding mode
     * 
     * Exits binding mode and returns to normal operation.
     */
    void cancelBind() {
        _bindingRequested = false;
        _bindingSent = false;
        // State will be updated on next update() call
    }

    /**
     * @brief Build a bind command frame
     * 
     * Generates a complete CRSF bind command frame ready to be sent
     * to the receiver.
     * 
     * @param buffer Output buffer (must be at least 8 bytes)
     * @return uint8_t Number of bytes written to buffer
     * 
     * @code
     * if (parser.needsSendBind()) {
     *     uint8_t buffer[16];
     *     uint8_t len = parser.buildBindCommand(buffer);
     *     Serial2.write(buffer, len);
     *     parser.markBindSent();
     * }
     * @endcode
     */
    uint8_t buildBindCommand(uint8_t* buffer) {
        // Frame format:
        // [0] Sync byte
        // [1] Frame length (excluding sync and length bytes)
        // [2] Frame type (COMMAND)
        // [3] Destination address
        // [4] Origin address
        // [5] Command ID
        // [6] Sub-command
        // [7] CRC

        buffer[0] = CRSF_SYNC_BYTE;
        buffer[1] = 6;  // Frame length
        buffer[2] = CRSF_FRAMETYPE_COMMAND;
        buffer[3] = CRSF_ADDRESS_CRSF_RECEIVER;
        buffer[4] = CRSF_ADDRESS_FLIGHT_CONTROLLER;
        buffer[5] = CRSF_COMMAND_SUBCMD_RX;
        buffer[6] = CRSF_COMMAND_SUBCMD_RX_BIND;
        buffer[7] = CrsfCrc::calculate(&buffer[2], 5);

        return 8;
    }

    // ========================================================================
    // Utility Functions
    // ========================================================================

    /**
     * @brief Get human-readable frame type name
     * 
     * @param frameType Frame type byte
     * @return const char* Frame type description
     */
    static const char* getFrameTypeName(uint8_t frameType) {
        switch (frameType) {
            case CRSF_FRAMETYPE_GPS:                return "GPS";
            case CRSF_FRAMETYPE_VARIO:              return "VARIO";
            case CRSF_FRAMETYPE_BATTERY_SENSOR:     return "BATTERY";
            case CRSF_FRAMETYPE_BARO_ALTITUDE:      return "BARO_ALT";
            case CRSF_FRAMETYPE_LINK_STATISTICS:    return "LINK_STATS";
            case CRSF_FRAMETYPE_RC_CHANNELS_PACKED: return "RC_CHANNELS";
            case CRSF_FRAMETYPE_ATTITUDE:           return "ATTITUDE";
            case CRSF_FRAMETYPE_FLIGHT_MODE:        return "FLIGHT_MODE";
            case CRSF_FRAMETYPE_DEVICE_PING:        return "DEVICE_PING";
            case CRSF_FRAMETYPE_DEVICE_INFO:        return "DEVICE_INFO";
            case CRSF_FRAMETYPE_PARAMETER_SETTINGS: return "PARAM_SETTINGS";
            case CRSF_FRAMETYPE_PARAMETER_READ:     return "PARAM_READ";
            case CRSF_FRAMETYPE_PARAMETER_WRITE:    return "PARAM_WRITE";
            case CRSF_FRAMETYPE_COMMAND:            return "COMMAND";
            default:                                return "UNKNOWN";
        }
    }

    /**
     * @brief Convert CRSF channel value to microseconds
     * 
     * Static utility to convert from CRSF range (172-1811) to PWM range (1000-2000).
     * 
     * @param crsfValue Value in CRSF range
     * @return uint16_t Value in microseconds
     */
    static uint16_t crsfToUs(uint16_t crsfValue) {
        return map(crsfValue, CRSF_CHANNEL_VALUE_MIN, CRSF_CHANNEL_VALUE_MAX, 1000, 2000);
    }

    /**
     * @brief Convert microseconds to CRSF channel value
     * 
     * Static utility to convert from PWM range (1000-2000) to CRSF range (172-1811).
     * 
     * @param usValue Value in microseconds
     * @return uint16_t Value in CRSF range
     */
    static uint16_t usToCrsf(uint16_t usValue) {
        return map(usValue, 1000, 2000, CRSF_CHANNEL_VALUE_MIN, CRSF_CHANNEL_VALUE_MAX);
    }

private:
    /**
     * @brief Process a complete frame
     * 
     * Called when a complete frame has been received. Validates CRC,
     * parses the payload, and triggers callbacks.
     * 
     * @return bool True if frame was valid
     */
    bool processFrame() {
        uint8_t frameType = _frameBuffer[2];
        uint8_t* payload = &_frameBuffer[3];

        // Verify CRC
        uint8_t expectedCrc = CrsfCrc::calculate(&_frameBuffer[2], _frameLength - 1);
        uint8_t actualCrc = _frameBuffer[_frameLength + 1];
        
        if (expectedCrc != actualCrc) {
            _frameStats.crcErrors++;
            return false;
        }

        // Update frame timing
        _lastFrameTime = millis();
        _frameStats.totalFrames++;
        _frameStats.lastFrameType = frameType;

        // Call raw frame callback if set
        if (_rawFrameCallback != nullptr) {
            _rawFrameCallback(frameType, payload, _frameLength - 2);
        }

        // Process based on frame type
        switch (frameType) {
            case CRSF_FRAMETYPE_RC_CHANNELS_PACKED:
                parseChannels(payload);
                _frameStats.channelFrames++;
                if (_channelsCallback != nullptr) {
                    _channelsCallback(&_channels);
                }
                return true;

            case CRSF_FRAMETYPE_LINK_STATISTICS:
                parseLinkStats(payload);
                _lastLinkStatsTime = millis();
                _frameStats.linkStatsFrames++;
                if (_linkStatsCallback != nullptr) {
                    _linkStatsCallback(&_linkStats);
                }
                return true;

            default:
                _frameStats.otherFrames++;
                return true;  // Valid frame but we don't process it specially
        }
    }

    /**
     * @brief Parse RC channels from packed format
     * 
     * CRSF packs 16 channels into 22 bytes (11 bits per channel).
     * 
     * @param payload Pointer to the channel data (22 bytes)
     */
    void parseChannels(const uint8_t* payload) {
        // 16 channels * 11 bits = 176 bits = 22 bytes
        _channels.raw[0]  = ((payload[0]       | payload[1] << 8) & 0x07FF);
        _channels.raw[1]  = ((payload[1] >> 3  | payload[2] << 5) & 0x07FF);
        _channels.raw[2]  = ((payload[2] >> 6  | payload[3] << 2 | payload[4] << 10) & 0x07FF);
        _channels.raw[3]  = ((payload[4] >> 1  | payload[5] << 7) & 0x07FF);
        _channels.raw[4]  = ((payload[5] >> 4  | payload[6] << 4) & 0x07FF);
        _channels.raw[5]  = ((payload[6] >> 7  | payload[7] << 1 | payload[8] << 9) & 0x07FF);
        _channels.raw[6]  = ((payload[8] >> 2  | payload[9] << 6) & 0x07FF);
        _channels.raw[7]  = ((payload[9] >> 5  | payload[10] << 3) & 0x07FF);
        _channels.raw[8]  = ((payload[11]      | payload[12] << 8) & 0x07FF);
        _channels.raw[9]  = ((payload[12] >> 3 | payload[13] << 5) & 0x07FF);
        _channels.raw[10] = ((payload[13] >> 6 | payload[14] << 2 | payload[15] << 10) & 0x07FF);
        _channels.raw[11] = ((payload[15] >> 1 | payload[16] << 7) & 0x07FF);
        _channels.raw[12] = ((payload[16] >> 4 | payload[17] << 4) & 0x07FF);
        _channels.raw[13] = ((payload[17] >> 7 | payload[18] << 1 | payload[19] << 9) & 0x07FF);
        _channels.raw[14] = ((payload[19] >> 2 | payload[20] << 6) & 0x07FF);
        _channels.raw[15] = ((payload[20] >> 5 | payload[21] << 3) & 0x07FF);
        
        // Convert to microseconds
        for (int i = 0; i < CRSF_NUM_CHANNELS; i++) {
            _channels.us[i] = crsfToUs(_channels.raw[i]);
        }
    }

    /**
     * @brief Parse link statistics
     * 
     * @param payload Pointer to the link stats data (10 bytes)
     */
    void parseLinkStats(const uint8_t* payload) {
        _linkStats.uplinkRssi1 = payload[0];
        _linkStats.uplinkRssi2 = payload[1];
        _linkStats.uplinkLinkQuality = payload[2];
        _linkStats.uplinkSnr = static_cast<int8_t>(payload[3]);
        _linkStats.activeAntenna = payload[4];
        _linkStats.rfMode = payload[5];
        _linkStats.uplinkTxPower = payload[6];
        _linkStats.downlinkRssi = payload[7];
        _linkStats.downlinkLinkQuality = payload[8];
        _linkStats.downlinkSnr = static_cast<int8_t>(payload[9]);
    }

    // State
    CrsfState _state;
    uint32_t _lastFrameTime;
    uint32_t _lastLinkStatsTime;
    
    // Frame buffer
    uint8_t _frameBuffer[CRSF_MAX_PACKET_SIZE];
    uint8_t _framePos;
    uint8_t _frameLength;
    uint32_t _frameStartTime;
    
    // Channel data
    CrsfChannels _channels;
    
    // Link statistics
    CrsfLinkStats _linkStats;
    
    // Frame statistics
    CrsfFrameStats _frameStats;
    
    // Binding state
    bool _bindingRequested;
    bool _bindingSent;
    uint32_t _bindingStartTime;
    bool _hasEverReceivedLink;
    
    // Callbacks
    CrsfChannelsCallback _channelsCallback;
    CrsfLinkStatsCallback _linkStatsCallback;
    CrsfRawFrameCallback _rawFrameCallback;
    CrsfStateCallback _stateCallback;
};

#endif // CRSF_PARSER_H
