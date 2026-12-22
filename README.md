![HOMEd BLE](.github/logo.png)

# HOMEd BLE

Для компиляции необходим базовый проект:\
https://github.com/u236/homed-service-common

Документация:\
https://wiki.homed.dev/ble/

## Поддерживаемые устройства

- BTHome v2 (`0xfcd2`)
- Xiaomi Weight Scale (`0x181d`) — `XMTZC04HM` (вес)
- Xiaomi Body Composition Scale 2 (`0x181b`) — `XMTZC05HM` (вес и импеданс, только стабилизированные измерения)
- Xiaomi MiBeacon (`0xfe95`), ключи BLE задаются в `homed-ble.conf`:
  ```ini
  [mibeacon]
  e7:2e:01:71:d8:e3=d8dbfb9bcb405282463e4ca5FFFFFFFF
  ```
  Для пассивного MiBeacon используется только Mi Bind Key (16 байт); Mi Token не нужен.
  Вместо чистого ключа можно вставить строку из Mi Home с `Mi Token:`/`Mi Bind Key:` —
  парсер сам выберет 16-байтный Bind Key (двоеточия, дефисы и пробелы допускаются).
  Поддерживаются устройства:
  - LYWSD02 (`0x045b`) — температура, влажность, батарея;
  - MJ_HT_V1 (`0x01aa`) — температура, влажность, батарея;
  - MJWSD07MMC (`0x9ab9`) — температура, влажность, CO2, батарея;
  - MMC-W505 / miaomiaoce.thermo.t10 (`0x0391`) — температура тела (быстрый и точный результат);
  - другие MiBeacon-устройства с поддерживаемыми объектами (температура, влажность,
    освещённость, влажность почвы, батарея, CO2, температура тела).

Для Xiaomi-устройств в поле `type` сохраняется реальная модель (`LYWSD02`, `MJ_HT_V1`,
`MJWSD07MMC`, `MMC-W505`, `XMTZC04HM`, `XMTZC05HM`); старые записи `miscale`/`mibeacon`
обновляются автоматически.
