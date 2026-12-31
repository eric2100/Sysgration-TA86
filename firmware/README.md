# ESP32-C3 · Demo

示範韌體僅比對 1A001 至 1A004，沒有配對功能。使用自己的板子時，請依[繁體中文說明](../README.md)填入輪號後重新編譯。此檔已編譯及檢查，不曾刷入實車。<br>
The demo application accepts only 1A001 through 1A004. It does not pair sensors. [Build with your own IDs](../README.en.md). This exact demo was compiled and checked, not flashed to the test vehicle.

- PlatformIO espressif32 6.10.0 / esp32-c3-devkitm-1 / Arduino / NimBLE-Arduino 1.4.3
- Native USB CDC, passive scan, no Wi-Fi credentials
- Application only, no partition table or bootloader / 僅應用程式區
- SHA-256 `f1de757ac913a1b9556fcf428bfa34f679f178dc7d3fefcff0a238def83c3f7e`

Build paths were remapped with GCC -ffile-prefix-map. Local hashes can differ.<br>
編譯時已替換本機路徑，自行編譯的雜湊值可能不同。
