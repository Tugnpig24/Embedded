# Datasheet Download Report

## SUMMARY
- Downloaded 18 valid PDFs into `report_latex/datasheets/` covering SHT31-DIS, SGP40, BME680, BH1750FVI, Senseair S8 (PSP103, PSP126, TDE2067), ILI9341, STM32F103 (DS5319, RM0008, PM0056), ARM Cortex-M3 (DUI0552A), ESP32 (datasheet + DevKitC V4 schematic), TP4056, MT3608/XT3608, AMS1117-3.3, and MAX485.
- 1 item failed: `zh03b_winsen.pdf` (`https://www.winsen-sensor.com/d/files/ZH03B.pdf` returned HTTP 403, and Winsen ZH03B is not stocked on Mouser/DigiKey/LCSC).
- All 18 saved `.pdf` files were verified as valid PDF documents via `file *.pdf` and recorded with byte sizes and SHA-256 hashes in `MANIFEST.csv`.

## EVIDENCE
- Reference inputs read:
  - `../../docs/timing/sensor_timing_sources.csv` (lines 1-48, accessed 2026-12-22)
  - `../../docs/KICAD_SCHEMATIC_SPEC.md` (lines 1-183, accessed 2026-12-22)
- Notes on URL updates / resolutions (accessed 2026-12-22):
  - `SHT31`: CSV URL (`.../63A5A569/Datasheet_SHT3x_DIS.pdf`) returned HTTP 404; resolved current official URL from Sensirion catalog (`https://sensirion.com/media/documents/213E6A3B/6B29480F/Sensirion_Datasheet_SHT3x-DIS_EN.pdf`).
  - `BH1750FVI`: CSV URL (`https://fscdn.rohm.com/en/products/databook/datasheet/ic/sensor/light/bh1750fvi-e.pdf`) returned HTTP 404; downloaded ROHM datasheet via LCSC (`https://datasheet.lcsc.com/datasheet/pdf/db8941b530fa436ba7aa948426c637fa.pdf`).
  - `ZH03B`: `https://www.winsen-sensor.com/d/files/ZH03B.pdf` returned HTTP 403 (even with browser User-Agent and Referer); placeholder HTML was deleted and logged as `failed` in `MANIFEST.csv`.
  - `MAX485`: `https://www.analog.com/media/en/technical-documentation/data-sheets/MAX1487-MAX491.pdf` timed out (`curl` exit 000); downloaded MAX485 datasheet via LCSC (`https://datasheet.lcsc.com/datasheet/pdf/46dff8b257233908bb1cb1b26cc9ddfb.pdf`).
- Verification command (`file *.pdf`):
  - All 18 `.pdf` files in `datasheets/` reported `PDF document, version 1.2` through `1.7`. See `MANIFEST.csv` for exact `bytes` and `sha256`.

## OPEN QUESTIONS / ASSUMPTIONS
- `KICAD_SCHEMATIC_SPEC.md:64,158` reserves `PB1` (`GW_RS485_DERE`) for optional RS485 without naming a specific RS485 transceiver IC; `max485_lcsc.pdf` was downloaded per prompt fallback.
- `KICAD_SCHEMATIC_SPEC.md:39` lists `XT3608 (MT3608)` for the boost module; `mt3608_aerosemi.pdf` covers the MT3608 IC.
- `zh03b_winsen.pdf` requires manual browser download from Winsen (`winsen-sensor.com`) if needed locally, as automated `curl` receives HTTP 403.

## FILES CHANGED
- Created 18 PDF files in `report_latex/datasheets/` (see `MANIFEST.csv`)
- Created `report_latex/datasheets/MANIFEST.csv`
- Created `report_latex/datasheets/report.md`
