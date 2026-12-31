# Sysgration TA86 · BLE tire pressure on an Android dashboard

[繁體中文](README.md) · **English** · [Packet reference](docs/protocol.md)

An ESP32-C3 listens for BLE advertisements from four tire sensors and forwards records over USB to an Android head unit. All four sensors continued to send new readings after the TA86 socket receiver was unplugged.

![Rover dashboard with four tire pressures and temperatures](docs/dashboard.png)

*Rover v0.2.19 on the test vehicle. This repository contains bridge firmware, a Python decoder and field notes. The Android APK is separate. TA86 identifies the receiver. The sensor model remains unconfirmed.*

> Independent project based on one kit. The conversions are estimates and may differ between batches. Keep the original alarms available and check readings with a reliable gauge. Configure equipment while parked.

## Replay a synthetic reading

Run from the repository root with Python 3.9 or later. No extra packages are needed.

~~~sh
python tools/decode.py 1A001 0067F911D996690800200C9A66A001BF609C
python tools/test_decode.py
~~~

Expect **34.8 psi and 23 °C**. Pass the last field of the serial record to the decoder. See the [byte map](docs/protocol.md) for full advertisements, unknown fields and record age.

## Build for your wheels

1. Use an ESP32-C3 SuperMini, a USB data cable and [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html). Back up any existing firmware and data before repurposing a board.
2. Check wheel assignments in the original app. Copy `src/vehicle.example.h` to `src/vehicle.local.h`. Enter four unique five-digit uppercase hexadecimal IDs starting with 1 in front-left, front-right, rear-left, rear-right order. Matching uses the final four digits. Keep your header, personal builds and raw logs private.
3. Replace COM7 with your board's port. Type lowercase `h` in the serial monitor to inspect PROFILE records.

~~~sh
pio run -e c3
pio run -e c3 -t upload --upload-port COM7
pio device monitor -p COM7 -b 115200
~~~

The [demo application binary](firmware/TA86-C3-demo.bin) uses synthetic IDs. It omits the bootloader and partition table. Do not write it as a full flash image. Build with your own IDs using the commands above. See [build notes](firmware/README.md).

## What the field tests taught us

- **Separate scanning from decoding.** Android registered the scan but delivered zero results on this unit. The C3 received all four sensors during the same test. The Android cause remains unknown.
- **Count each stage.** The first filter saw 4,135 nearby broadcasts and zero tire records. Another BLE receiver captured binary packets containing ID, pressure and temperature. The old filter only recognized the ASCII form. Supporting both restored all four readings.
- **Track time per sensor.** Some sensors went quiet intermittently while parked. The cause remains unconfirmed. The dashboard expires a sample after 120 seconds. Repeated cache lines do not refresh the timestamp.
- **Verify positions separately.** The phone and socket display disagreed on wheel order. Compare timestamps and IDs before remapping. Two tires can have the same pressure.
- **Keep voltage separate.** The socket display showed 12.8 V. Vehicle voltage has not been identified in these tire frames. Field three of RX is a boot counter.

For bug reports, include the board, software versions, stage counts and synthetic examples. Remove real IDs, Bluetooth addresses, plates and location data.
