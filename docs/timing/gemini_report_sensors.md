# Sensor Datasheet Timing Audit & Period Assessment

## 1. SUMMARY
- Audited primary manufacturer datasheets and algorithm notes (all Tier A, accessed `2026-12-21`) for all 6 STM32 node sensors (`AGENTS.md:57-62`), producing 47 sourced facts in `timing.csv` (7–9 rows per sensor).
- **No conflict:** **SHT31** (`1000 ms`, `+20 ms` wait) and **BH1750** (`1000 ms`, `+180 ms` wait) satisfy conversion limits (`15–15.5 ms` and `180 ms` max) and avoid self-heating.
- **No conflict (period/wait):** **SGP40** (`1000 ms`, `+35 ms` wait) matches Sensirion's continuous-heater `1 s` (`1 Hz`) sampling spec and `30 ms` max conversion, though `<60 s` power-on warm-up applies.
- **Conflict 1 — BME680 (`2000 ms`, `+180 ms` wait):** `2000 ms` matches neither Bosch's `3000 ms` Low Power IAQ mode nor `300 s` ULP mode (`1000 ms` CONT is short-term only due to ~12 mA current and self-heating); use **`3000 ms`**.
- **Conflict 2 — ZH03B (`200 ms` poll):** ZH03B's internal detection and default UART upload interval is **`1000 ms`** (`T90 < 45 s`, `30 s` warm-up), so `200 ms` active polling oversamples 5x without new data; continuous run also limits MTTF to `>10,000 h`.
- **Conflict 3 — Senseair S8 (`2000 ms`, `+80 ms` RX wait):** `+80 ms` RX wait violates `TDE2067`'s **`180 ms` max** Modbus slave response timeout; `2000 ms` fits S8 Residential (`2 s`) but 2x-oversamples S8 LP (`4 s`).

## 2. PER-SENSOR CONCLUSIONS

### SHT31 (`Task_SHT31`: current `1000 ms` period, `+20 ms` ADC wait — `AGENTS.md:57`)
A sensible measurement period is **1000–2000 ms** (`1–0.5 Hz`): humidity $\tau_{63\%} = 8\text{ s}$ and temperature $\tau_{63\%} > 2\text{ s}$ make sub-second sampling unnecessary, while keeping the rate well below `10 mps` avoids sensor self-heating (`timing.csv:L2,L5,L6,L8`). High-repeatability conversion takes `12.5 ms` typ / `15 ms` max (`15.5 ms` below `2.4 V`) and power-up/reset takes `<=1.5 ms` (`timing.csv:L3,L4,L7,L9`). **No conflict** with the current `1000 ms` period or `+20 ms` ADC wait (`2000 ms` aligned to gateway TX is equally valid).

### SGP40 (`Task_SGP40`: current `1000 ms` period, `+35 ms` heater wait — `AGENTS.md:58`)
A sensible measurement period is **strictly 1000 ms (`1 Hz`)** with the hotplate left continuously on, because both the SGP40 datasheet and Sensirion Gas Index Algorithm specify a constant `1 s` sampling interval (raw `SRAW_VOC` permits `0.5–10 s`, $\tau_{63} < 10\text{ s}$, $\tau_{90} < 30\text{ s}$; `timing.csv:L10,L12,L15-L17`). Raw conversion (`sgp40_measure_raw_signal`) finishes in `25 ms` typ / `30 ms` max (`timing.csv:L11`), while initial event detection after switch-on requires `<60 s` (`<1 h` for full spec, `0.6 ms` ASIC power-up; `timing.csv:L13,L14`). **No conflict** with the `1000 ms` period or `+35 ms` wait (note initial `<60 s` warm-up readings after boot should not trigger VOC alarms).

### BME680 (`Task_BME680`: current `2000 ms` period, `+180 ms` heater wait — `AGENTS.md:59`)
A sensible measurement period is **3000 ms (`3 s`, Low Power mode, `<1 mA`)** for interactive air-quality tracking—or `300 s` in Ultra-Low Power mode—because Bosch restricts `1 Hz` Continuous mode (`~12 mA`) to short-term fast-event testing due to power and heater self-heating (`timing.csv:L18,L19,L25,L26`). Gas $\tau_{33-63\%}$ is `<1 s`, humidity $\tau_{0-63\%}$ is `~8 s`, ASIC start-up is `2 ms`, BSEC initial stabilization is `5 min` (LP) / `20 min` (ULP), and gas heating needs `20–30 ms` ramp (`1–4032 ms` configurable, `~150–183 ms` typical TPHG cycle; `timing.csv:L20-L24`). **Conflicts with current `2000 ms` period**: `2000 ms` is incompatible with BSEC's fixed `3 s` LP / `300 s` ULP modes and adds 50% extra heater duty/self-heating over `3000 ms` (`+180 ms` wait has **no conflict** provided configured `TPHG` duration is `<=180 ms`).

### BH1750 / BH1750FVI (`Task_BH1750`: current `1000 ms` period, `+180 ms` init wait — `AGENTS.md:60`)
A sensible measurement period for indoor ambient-light telemetry is **1000–2000 ms**; hardware limits require only `>=180 ms` per H-Resolution reading (`120 ms` typ, `180 ms` max with 50/60 Hz flicker rejection; `16/24 ms` in L-Resolution; `>=1 us` DVI reset; `timing.csv:L27-L31`). ROHM states no separate T63/T90, self-heating/lifetime limit, or temporal algorithm requirement, and One-Time mode automatically enters Power Down (`timing.csv:L30,L32,L33`). **No conflict** with the current `1000 ms` period or `+180 ms` conversion wait.

### Winsen ZH03B (`Task_ZH03B`: current `200 ms` period — `AGENTS.md:61`)
A sensible measurement/read period is **1000 ms (`1 Hz`)** during active sampling (or longer duty-cycled dormancy intervals for multi-year deployment), because ZH03B's internal detection interval and default 24-byte UART initiative-upload / PWM cycle are `1 s` (`1000 ms ± 5%`) with $T_{90} < 45\text{ s}$ and `30 s` power-on stabilization (`timing.csv:L34-L37,L40`). Continuous uninterrupted operation has `MTTF > 10,000 h` (~1.14 years), whereas Winsen recommends dormancy mode (`<20 mA`) and working intervals to extend service life beyond `3 years` (`timing.csv:L38,L39`). **Conflicts with current `200 ms` period**: active polling every `200 ms` oversamples a `1000 ms` sensor 5x (and continuous 24/7 fan/laser operation limits MTTF to `>10,000 h`).

### Senseair S8 (`Task_SenseAir`: current `2000 ms` period, `+80 ms` RX wait — `AGENTS.md:62`)
A sensible measurement period is **2000 ms** for **S8 Residential (`PSP103`, `2 s` internal NDIR interval)** or **4000 ms** for **S8 LP (`PSP126`, `4 s` internal interval)**, consistent with slow gas diffusion ($T_{90} = 2\text{ min}$, $\tau_{63\%} \le 30\text{ s}$), `<60 s` warm-up, `>15 years` life, and continuous power for the `180 h` (`7.5-day`) ABC algorithm (`timing.csv:L41,L42,L44-L48`). Under Senseair's Modbus specification `TDE2067`, the slave **Response time-out is `180 ms` max** (`timing.csv:L43`). **Conflicts with current `+80 ms` RX wait (and potentially `2000 ms` period)**: `+80 ms` is less than half of `TDE2067`'s `180 ms` maximum slave response time (`timing.csv:L43`), and if the hardware is an S8 LP (`PSP126`) rather than S8 Residential (`PSP103`), `2000 ms` polls every internal measurement twice.

## 3. OPEN QUESTIONS / ASSUMPTIONS
- **Senseair S8 exact part number (`UNVERIFIED`):** Repo docs (`AGENTS.md:12`) do not state whether the installed module is `S8 Residential` (`PSP103`, `2 s` interval) or `S8 LP 004-0-0053` (`PSP126`, `4 s` interval). Verify PCB label to choose `2000 ms` vs. `4000 ms` (in both cases RX wait should be `>=180 ms`).
- **ZH03B UART driver mode (`UNVERIFIED`):** Per prompt boundaries (`Do not read other repo files`), `drivers/sensors_rtos.c` was not read. If `Task_ZH03B` actively transmits Q&A `0x86` requests every `200 ms`, increase period to `>=1000 ms`; if it only drains a UART RX ring buffer fed by ZH03B's `1 s` initiative-upload frames, `200 ms` does not stress the sensor on UART, though fan/laser `>10,000 h` continuous MTTF still applies unless dormancy duty-cycling is desired.
- **BME680 heater/oversampling registers & IAQ software (`UNVERIFIED`):** Exact `gas_wait_x` and T/P/H oversampling in `drivers/sensors_rtos.c` were not inspected; verify total TPHG profile duration is `<=180 ms` and confirm whether BSEC (`3 s` LP required) or raw gas resistance is used.
- **BH1750 Continuous vs. One-Time mode (`UNVERIFIED`):** `AGENTS.md:60` states `(+180 ms init wait)`. Verify whether `180 ms` is waited after each One-Time command or only once after Continuous H-Resolution initialization.
- **Boot warm-up gating (`UNVERIFIED`):** Confirm whether firmware masks invalid initial readings/alarms during power-on stabilization (`<60 s` SGP40, `<60 s` Senseair S8, `30 s` ZH03B, `5 min` BME680 BSEC LP).

## 4. SOURCES & EVIDENCE (WITH SELF-CHECK & ACCESS DATE)

### Primary Sources (All Accessed `2026-12-21`, Tier A)
1. **Sensirion Datasheet SHT3x-DIS** — https://sensirion.com/media/documents/213E6A3B/63A5A569/Datasheet_SHT3x_DIS.pdf (`timing.csv:L2-L9`)
2. **Sensirion Datasheet SGP40** — https://sensirion.com/media/documents/296373BB/6203C5DF/Sensirion_Gas_Sensors_Datasheet_SGP40.pdf (`timing.csv:L10-L15,L17`)
3. **Sensirion Gas Index Algorithm Documentation** — https://github.com/Sensirion/gas-index-algorithm (`timing.csv:L16`)
4. **Bosch BME680 Datasheet (`BST-BME680-DS001`)** — https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme680-ds001.pdf (`timing.csv:L18-L23,L25,L26`)
5. **Bosch Sensortec Official BSEC Technical Note** — https://community.bosch-sensortec.com/t5/bme680/bme680-using-bsec-in-backend/td-p/13601 (`timing.csv:L24`)
6. **ROHM BH1750FVI Datasheet (Technical Note)** — https://fscdn.rohm.com/en/products/databook/datasheet/ic/sensor/light/bh1750fvi-e.pdf (`timing.csv:L27-L33`)
7. **Winsen ZH03B Laser Dust Sensor Module Manual** — https://www.winsen-sensor.com/d/files/ZH03B.pdf (`timing.csv:L34-L40`)
8. **Senseair S8 Residential Product Specification (`PSP103`)** — https://rmtplusstoragesenseair.blob.core.windows.net/docs/publicerat/PSP103.pdf (`timing.csv:L41,L44,L47`)
9. **Senseair S8 LP Product Specification (`PSP126`)** — https://rmtplusstoragesenseair.blob.core.windows.net/docs/publicerat/PSP126.pdf (`timing.csv:L42,L45,L46`)
10. **Modbus on Senseair S8 Specification (`TDE2067`)** — https://rmtplusstoragesenseair.blob.core.windows.net/docs/Dev/publicerat/TDE2067.pdf (`timing.csv:L43,L48`)

### Repo & Output Evidence
- Current RTOS periods read from `/Users/macbookpro/tugnpig/GitHub/Embedded/AGENTS.md:55-64` (no other repo files read or modified).
- CSV schema & constraints verified via Python (`csv.reader` / `csv.DictReader`): `47` data rows (`SHT31`: 8, `SGP40`: 8, `BME680`: 9, `BH1750`: 7, `ZH03B`: 7, `Senseair_S8`: 8), all 9 columns valid, all URLs `https://...`, all quotes `3–24` words (`<=25` max), all Tier `A`.
- Incremental completion log recorded in `/Users/macbookpro/claude-jobs/2026-12-21-timing-R1/progress.txt:1-6`.

### Self-Check of 3 Random Items Against Primary Sources
1. **`timing.csv:L5` (`SHT31`, `response_time_humidity_tau63 = 8 s`):** Re-queried `Datasheet_SHT3x_DIS.pdf` Table 1 & Footnote 5 on `sensirion.com`. Confirmed Table 1 lists `Response time τ63% | 8 s` and Footnote 5 reads verbatim: *"Time for achieving 63% of a humidity step function, valid at 25°C and 1m/s airflow."* — **PASS**.
2. **`timing.csv:L25` (`BME680`, `heater_continuous_1hz_and_self_heating_restriction`):** Re-queried `bst-bme680-ds001.pdf` gas sensor power modes. Confirmed verbatim bullet: *"Continuous (CONT) mode provides an update rate of 1 Hz and shall only be used short-term for use cases that incorporate very fast events"* — **PASS**.
3. **`timing.csv:L43` & `L45` (`Senseair_S8`, `modbus_slave_response_timeout_max = 180 ms` & `response_time_tau63_lp_variant = <=30 s`):** Re-queried `TDE2067.pdf` Section 5 Table 5 (`Response time-out | Max. 180 msec`) and `PSP126.pdf` on Senseair's `windows.net` host (`Response time τ63% ≤ 30 s`, alongside `2 minutes by 90%` diffusion $T_{90}$ in `PSP103`/`PSP126`) — **PASS**.

## 5. FILES CHANGED
- `/Users/macbookpro/claude-jobs/2026-12-21-timing-R1/timing.csv` (created, 48 lines including header)
- `/Users/macbookpro/claude-jobs/2026-12-21-timing-R1/progress.txt` (created, 6 lines)
- `/Users/macbookpro/claude-jobs/2026-12-21-timing-R1/report.md` (created)
