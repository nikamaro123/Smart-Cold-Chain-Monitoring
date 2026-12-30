# Smart Cold-Chain Monitoring

ESP32 prototype for cold-chain monitoring with 16x2 I2C LCD (`0x27`), MPU6050 (`0x68`), AM2302/DHT22 (`GPIO 4`), red alert LED (`GPIO 2`), and tactile ACK/page button (`GPIO 27`).

## Pinout
- **I2C Bus (100 kHz):** `SDA -> GPIO 21`, `SCL -> GPIO 22` (`0x27` LCD, `0x68` MPU6050)
- **DHT22 (AM2302):** `DAT -> GPIO 4`, shared `GND`, `VCC -> 3.3V` (or `VIN` if needed)
- **Red LED:** `GPIO 2` -> `220Ω–330Ω` resistor -> `GND`
- **Button:** `GPIO 27` (`INPUT_PULLUP`) -> `GND`

## Button Controls
- **Short press:** Toggle alert `ACK` (silences LED for the current alert state)
- **Long press (>= 800 ms):** Switch LCD page (`T/H & Z` <-> `ACK & faults`)
