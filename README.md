# ELRS-CRSF

A platform-agnostic Arduino library for parsing and building CRSF (Crossfire) protocol frames, designed for use with ExpressLRS (ELRS) receivers and transmitters.

## Features

- **Platform Agnostic**: Works with ESP32, ESP8266, STM32, Teensy, AVR, RP2040, and more
- **Complete CRSF Protocol Support**: Parse RC channels, link statistics, and build telemetry frames
- **Callback-Based Architecture**: Non-blocking design with optional event callbacks
- **Comprehensive Telemetry**: Battery, GPS, Attitude, Variometer, Baro Altitude, Flight Mode
- **Bind Command Support**: Initiate receiver binding programmatically
- **Well Documented**: Extensive documentation and example sketches
- **No Dependencies**: Only requires Arduino.h

## Installation

### PlatformIO

Add to your `platformio.ini`:

```ini
lib_deps =
    https://github.com/amcchord/ELRS-CRSF.git
```

Or install via the PlatformIO Library Manager.

### Arduino IDE

1. Download this repository as a ZIP file
2. In Arduino IDE: Sketch → Include Library → Add .ZIP Library
3. Select the downloaded ZIP file

## Quick Start

### Hardware Connection

Connect your ELRS receiver to your microcontroller:

```
ELRS Receiver        ESP32 (or other MCU)
─────────────────────────────────────────
TX  ──────────────►  RX (GPIO 32)
RX  ◄──────────────  TX (GPIO 33)
GND ──────────────── GND
5V  ──────────────── 5V (or 3.3V if supported)
```

> **Note**: CRSF uses inverted UART at 420000 baud. Most ESP32 boards handle this natively. Some receivers may need level shifting.

### Basic Usage

```cpp
#include <ELRS_CRSF.h>

#define CRSF_RX_PIN 32
#define CRSF_TX_PIN 33

CrsfParser parser;

void setup() {
    Serial.begin(115200);
    Serial2.begin(420000, SERIAL_8N1, CRSF_RX_PIN, CRSF_TX_PIN);
}

void loop() {
    // Process incoming bytes
    while (Serial2.available()) {
        parser.processByte(Serial2.read());
    }
    
    // Update state (check for timeouts)
    parser.update();
    
    // Read channel values when connected
    if (parser.getState() == CRSF_STATE_CONNECTED) {
        uint16_t throttle = parser.getChannelUs(2);  // Channel 3 (0-indexed)
        Serial.printf("Throttle: %d us\n", throttle);
    }
}
```

### Sending Telemetry

```cpp
#include <ELRS_CRSF.h>

void sendTelemetry() {
    uint8_t buffer[32];
    
    // Send battery data
    uint8_t len = CrsfTelemetry::buildBatteryFrame(
        buffer,
        12.6,    // Voltage (V)
        15.5,    // Current (A)
        1250,    // Capacity used (mAh)
        75       // Remaining (%)
    );
    Serial2.write(buffer, len);
}
```

### Using Callbacks

```cpp
CrsfParser parser;

void onChannels(const CrsfChannels* ch) {
    // Called every time new channel data arrives (~50-500Hz)
    Serial.printf("CH1: %d\n", ch->us[0]);
}

void onLinkStats(const CrsfLinkStats* stats) {
    Serial.printf("RSSI: -%d dBm, LQ: %d%%\n", 
                  stats->uplinkRssi1, 
                  stats->uplinkLinkQuality);
}

void onStateChange(CrsfState newState, CrsfState oldState) {
    Serial.printf("State: %s\n", parser.getStateString());
}

void setup() {
    // ... serial init ...
    
    parser.setChannelsCallback(onChannels);
    parser.setLinkStatsCallback(onLinkStats);
    parser.setStateCallback(onStateChange);
}
```

## API Reference

### CrsfParser Class

The main class for parsing CRSF frames from a receiver.

#### Core Methods

| Method | Description |
|--------|-------------|
| `processByte(byte)` | Feed a single byte to the parser. Returns `true` if a complete frame was parsed. |
| `processBytes(data, len)` | Process multiple bytes at once. Returns number of frames parsed. |
| `update()` | Update connection state. Call regularly to detect timeouts. |
| `reset()` | Reset parser to initial state. |

#### Channel Access

| Method | Description |
|--------|-------------|
| `getChannel(n)` | Get raw channel value (172-1811) for channel n (0-15) |
| `getChannelUs(n)` | Get channel value in microseconds (1000-2000) |
| `getChannels()` | Get reference to CrsfChannels struct with all channels |

#### Link Statistics

| Method | Description |
|--------|-------------|
| `getLinkStats()` | Get reference to CrsfLinkStats struct |
| `getRssiDbm()` | Get best RSSI in dBm (negative value) |
| `getLinkQuality()` | Get link quality percentage (0-100) |
| `hasRfLink()` | Returns true if LQ > 0 |

#### State Management

| Method | Description |
|--------|-------------|
| `getState()` | Get current CrsfState enum value |
| `getStateString()` | Get state as human-readable string |
| `getFrameStats()` | Get reference to CrsfFrameStats struct |
| `getTimeSinceLastFrame()` | Milliseconds since last valid frame |

#### Binding

| Method | Description |
|--------|-------------|
| `requestBind()` | Initiate binding mode |
| `needsSendBind()` | Check if bind command needs to be sent |
| `buildBindCommand(buffer)` | Build bind command frame, returns length |
| `markBindSent()` | Mark bind command as sent |
| `cancelBind()` | Cancel binding mode |

#### Callbacks

| Method | Description |
|--------|-------------|
| `setChannelsCallback(fn)` | Set callback for channel updates |
| `setLinkStatsCallback(fn)` | Set callback for link statistics |
| `setRawFrameCallback(fn)` | Set callback for all raw frames |
| `setStateCallback(fn)` | Set callback for state changes |

### CrsfTelemetry Class

Static methods for building telemetry frames.

| Method | Description |
|--------|-------------|
| `buildBatteryFrame(buf, V, A, mAh, %)` | Build battery sensor frame |
| `buildGpsFrame(buf, lat, lon, speed, hdg, alt, sats)` | Build GPS frame |
| `buildAttitudeFrame(buf, pitch, roll, yaw)` | Build attitude frame (degrees) |
| `buildVariometerFrame(buf, vspeed)` | Build variometer frame (m/s) |
| `buildBaroAltitudeFrame(buf, alt, vspeed)` | Build baro altitude frame |
| `buildFlightModeFrame(buf, "MODE")` | Build flight mode string frame |
| `buildDeviceInfoFrame(buf, name, sn, hw, sw)` | Build device info response |
| `buildHeartbeatFrame(buf)` | Build heartbeat frame |

### CrsfCrc Class

CRC8 utilities using DVB-S2 polynomial (0xD5).

| Method | Description |
|--------|-------------|
| `calculate(data, len)` | Calculate CRC for data buffer |
| `calculate(data, len, seed)` | Calculate CRC with initial seed |
| `update(crc, byte)` | Update CRC with single byte |
| `verify(data, len, expected)` | Verify CRC matches expected value |
| `calculateSlow(data, len)` | Bit-by-bit calculation (no lookup table) |

### Data Structures

#### CrsfState Enum

```cpp
enum CrsfState {
    CRSF_STATE_NO_SERIAL,  // No data from receiver
    CRSF_STATE_NO_LINK,    // Receiver OK, but no RF link (LQ=0)
    CRSF_STATE_BINDING,    // Bind mode active
    CRSF_STATE_CONNECTED   // Connected with valid RF link
};
```

#### CrsfChannels Struct

```cpp
struct CrsfChannels {
    uint16_t raw[16];  // Raw CRSF values (172-1811)
    uint16_t us[16];   // Converted to microseconds (1000-2000)
};
```

#### CrsfLinkStats Struct

```cpp
struct CrsfLinkStats {
    uint8_t uplinkRssi1;        // RSSI antenna 1 (dBm * -1)
    uint8_t uplinkRssi2;        // RSSI antenna 2 (dBm * -1)
    uint8_t uplinkLinkQuality;  // LQ percentage (0-100)
    int8_t  uplinkSnr;          // SNR in dB
    uint8_t activeAntenna;      // Active antenna (0 or 1)
    uint8_t rfMode;             // Packet rate mode
    uint8_t uplinkTxPower;      // TX power level
    uint8_t downlinkRssi;       // Downlink RSSI
    uint8_t downlinkLinkQuality;// Downlink LQ
    int8_t  downlinkSnr;        // Downlink SNR
};
```

## Channel Mapping

Standard RC channel assignments:

| Channel | Typical Use | Index |
|---------|-------------|-------|
| CH1 | Aileron (Roll) | 0 |
| CH2 | Elevator (Pitch) | 1 |
| CH3 | Throttle | 2 |
| CH4 | Rudder (Yaw) | 3 |
| CH5-CH16 | Aux (switches, pots) | 4-15 |

## Telemetry Sensors

When telemetry is sent, these sensors appear on your radio:

| Telemetry | Radio Display | Notes |
|-----------|---------------|-------|
| Battery | VFAS, Curr, Capa, Bat% | Voltage, Current, Capacity, Percentage |
| GPS | GPS | Lat, Lon, Speed, Heading, Alt, Sats |
| Attitude | Ptch, Roll, Yaw | In degrees |
| Vario | VSpd | Vertical speed in m/s |
| Baro Alt | Alt | Barometric altitude |
| Flight Mode | FM | Text string (e.g., "ACRO") |

## Protocol Details

### Frame Format

```
┌──────┬────────┬──────┬─────────────┬─────┐
│ Sync │ Length │ Type │   Payload   │ CRC │
│ 0xC8 │ 1 byte │1 byte│ 0-60 bytes  │1 byte│
└──────┴────────┴──────┴─────────────┴─────┘
```

- **Sync**: Always 0xC8
- **Length**: Number of bytes following (type + payload + CRC)
- **Type**: Frame type identifier
- **Payload**: Frame-specific data
- **CRC**: CRC8 with DVB-S2 polynomial (0xD5)

### Common Frame Types

| Type | Hex | Description |
|------|-----|-------------|
| GPS | 0x02 | GPS position data |
| Vario | 0x07 | Vertical speed |
| Battery | 0x08 | Battery sensor |
| Baro Alt | 0x09 | Barometric altitude |
| Link Stats | 0x14 | RSSI, LQ, SNR |
| RC Channels | 0x16 | 16 channels packed |
| Attitude | 0x1E | Pitch, Roll, Yaw |
| Flight Mode | 0x21 | Mode string |
| Command | 0x32 | Commands (bind, etc.) |

## Examples

The library includes three example sketches:

1. **BasicReceiver**: Read RC channels and link statistics
2. **TelemetryDemo**: Send telemetry data to your radio
3. **BindMode**: Initiate receiver binding

## Troubleshooting

### No Data from Receiver

1. Check wiring: RX TX → MCU RX, RX RX → MCU TX
2. Verify 420000 baud rate
3. Check power supply (5V, adequate current)
4. Try swapping RX/TX pins

### CRC Errors

1. Check for loose connections
2. Verify baud rate is exactly 420000
3. Reduce wire length or add shielding
4. Check for electrical noise

### No Telemetry on Radio

1. Verify telemetry is enabled on receiver
2. Check that you're sending at appropriate rate (2-10Hz)
3. Discover new sensors on radio (SYS → Telemetry → Discover)
4. Ensure frames are being sent when connected

### Binding Issues

1. Put TX in bind mode first
2. TX and RX should be close together
3. Check receiver LED for fast blink (bind mode)
4. Try power cycling the receiver

## Performance Considerations

- **Telemetry Rate**: Limit to 2-10Hz per sensor type to avoid bandwidth issues
- **Processing**: The parser is designed for real-time use; callbacks should be fast
- **Memory**: Uses ~200 bytes RAM for parser state and buffers
- **Flash**: ~8KB depending on features used

## Contributing

Contributions are welcome! Please:

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Submit a pull request

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Acknowledgments

- [ExpressLRS](https://github.com/ExpressLRS/ExpressLRS) - The amazing open-source RC link
- [CRSF Protocol](https://github.com/crsf-wg/crsf/wiki) - Protocol documentation
- The FPV community for inspiration and feedback

## Related Projects

- [ExpressLRS](https://github.com/ExpressLRS/ExpressLRS) - Open source RC link
- [EdgeTX](https://github.com/EdgeTX/edgetx) - Open source radio firmware
- [Betaflight](https://github.com/betaflight/betaflight) - Flight controller firmware
