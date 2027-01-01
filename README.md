# TV-B-Gone
TV-B-Gone using esp32&amp;ir transmitter

<div align="center">

![Platform](https://img.shields.io/badge/platform-ESP32-E7352C?style=for-the-badge&logo=espressif&logoColor=white)
![Framework](https://img.shields.io/badge/Arduino-C%2B%2B-00979D?style=for-the-badge&logo=arduino&logoColor=white)
![License](https://img.shields.io/badge/license-CC%20BY--SA%204.0-lightgrey?style=for-the-badge)

</div>

## Wiring

|Component|Pin|
|:---:|---|
|IR Transmitter|`GPIO3`-`GND`|
|Button|`GPIO4`-`GND`|

## quick Start

```bash
git clone https://github.com/cusqm/TV-B-Gone.git
```
# Code
[![Open TV-B-Gone code](https://img.shields.io/badge/%E2%96%B6%20OPEN%20CODE-TV--B--Gone-7C3AED?style=for-the-badge&logo=arduino&logoColor=white&labelColor=111827)](TV-B-Gone.ino)

---

1. Open `TV-B-Gone.ino` in the Arduino IDE.
2. Select your ESP32 board and port.
3. Click **Upload**.

> [!TIP]
> Set `REGION_US` to `0` for EU TV codes.

> [!WARNING]
> Use only on devices you own or have permission to control.
