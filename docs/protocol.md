# TA86 · 封包欄位 / Packet reference

[繁體中文](../README.md) · [English](../README.en.md)

以下是實測推論，偏移從 0 開始，數值以十六進位表示。只驗證過一組感測器。<br>
These are observations from one kit. Offsets start at zero. Byte values below are hexadecimal.

## A · 二進位廣播 / Binary advertisement

~~~text
1A FF 4C 00 02 15 B5 4A DC 00 67 F9 11 D9 96 69 08 00 20 0C 9A 66 A0 01 BF 60 9C
~~~

從 AD 長度欄位開始計算。先按長度走訪 AD 結構，再比對前 22 bytes。串口保留偏移 9–26。<br>
Start at the AD length byte. Walk length-prefixed AD structures, match the first 22 bytes, then retain bytes 9–26 for USB.

| AD | USB | 範例 / Example | 意義 / Meaning |
|---|---|---|---|
| 0–5 | — | 1A FF 4C 00 02 15 | 長度、廠商資料及 iBeacon 標頭 / length, manufacturer data and iBeacon prefix |
| 6–21 | 0–12 (部分 / partial) | B54ADC00…9A66 | 觀察到的 UUID / observed UUID |
| 22–23 | 13–14 | A0 01 | 輪號末四碼，先高位 / ID suffix, big-endian |
| 24 | 15 | BF | 低七位為溫度碼，高位未知 / low seven bits encode temperature, high bit unknown |
| 25 | 16 | 60 | 壓力碼 / pressure code |
| 26 | 17 | 9C | 不用於換算 / unused by decoder |

## B · ASCII 特徵 / ASCII signature

搜尋 / Search for `58 8A 0A 14` followed by 18 bytes beginning with `8A0F` in ASCII. The 18 retained bytes are shown below.<br>
找到標記後保留下列 18 bytes，前 14 bytes 是 ASCII 十六進位字元。

~~~text
38 41 30 46 41 30 30 31 36 30 33 46 41 34 30 98 00 80
 8  A  0  F  A  0  0  1  6  0  3  F  A  4
~~~

| USB | 解讀 / Interpretation |
|---|---|
| 0–3 | 固定字串 / literal 8A0F |
| 4–7 | 輪號末四碼 / ID suffix A001 |
| 8–9 | 壓力 / pressure 60 |
| 10–11 | 溫度 / temperature 3F |
| 12–17 | 未確認 / unresolved |

## 計算 / Conversion

- `kPa = pressure_code × 2.5`. `psi = floor(kPa / 6.894757293 × 10) / 10`。依車機截斷至一位小數。Match the dashboard by truncating to tenths. Reject FF.
- `°C = temperature_code − 40`. A 的 BF 先取低七位得到 3F。For A, BF masked with 7F gives 3F. Values ≥ 127 after extraction are unavailable.
- 兩例皆為 / Both examples yield **240 kPa → 34.8 psi, 23 °C**. No battery voltage or alarm flag is inferred. 未推定電壓或警報旗標。

## USB CDC · 115200

~~~text
ROVER1,7,123,400
DIAG,7,24,18,10
RX,1A001,7,122,3,-78,0067F911D996690800200C9A66A001BF609C
~~~

- ROVER1 = 開機序號、運行秒數、掃描總數 / boot, uptime seconds, total scan callbacks.
- DIAG = 開機序號、特徵、輪號、符合格式次數 / boot, family hits, ID hits, frame hits. Independent counters, not unique devices. 各別統計，可能重複。
- RX = ID, boot, sample uptime, per-wheel count, RSSI (dBm), 18-byte hex. 每秒只輸出該輪最新一筆，次數可能跳號。Only the latest sample per wheel is emitted each second.
- CACHE 重播、SAVED 寫入確認、HISTORY 舊紀錄皆不代表新收訊。CACHE, SAVED and HISTORY do not indicate a new reception. Compare boot and count before updating. Use heartbeat uptime minus sample uptime only within one boot.
- 小寫 h 要求 PROFILE 與已存紀錄。Send lowercase h for PROFILE and available history. The bridge stores one snapshot per sensor in NVS, throttled to one write per 30 seconds per wheel. 每輪只保留最後一次存檔。
