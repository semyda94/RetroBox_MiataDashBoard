# RetroBox_MiataDashBoard

Digital dashboard for a 1990 Mazda MX-5 (Miata) NA.

First step of the dashboard project: one small gauge on a 1.28" GC9A01 round
screen, with a potentiometer standing in for the oil pressure sender.

**Desk use only.** Never connect the ESP32 to the car's 12 V or to the sender
wiring directly. That needs a power supply and input protection first.

## Wiring

Unplug USB while wiring. Numbers are GPIO numbers.

| Screen pin          | ESP32-C3 | ESP32-S3 |
|---------------------|----------|----------|
| VCC / VIN           | 3V3      | 3V3      |
| GND                 | GND      | GND      |
| SCL / SCK           | 4        | 12       |
| SDA / MOSI / DIN    | 6        | 11       |
| DC                  | 5        | 9        |
| CS                  | 7        | 10       |
| RES / RST           | 10       | 8        |
| BLK / BL (if fitted)| 3        | 7        |

| Potentiometer leg   | ESP32-C3 | ESP32-S3 |
|---------------------|----------|----------|
| One outer leg       | 3V3      | 3V3      |
| Middle leg          | 1        | 4        |
| Other outer leg     | GND      | GND      |

Any linear potentiometer from about 1k to 50k works; 10k is ideal.

## Upload

In VS Code, open this folder, choose `esp32c3` or `esp32s3` in the PlatformIO
bar at the bottom, then press the arrow. Or in a terminal:

    ~/.platformio/penv/bin/pio run -e esp32c3 -t upload -t monitor

If your S3 board has two USB sockets, use the one wired to the chip itself
(usually marked USB). Through the other one (usually marked COM or UART),
uploads from this Mac fail with "Checksum error".

If the upload cannot connect: hold BOOT, tap RESET, release BOOT, try again.

ESP32-S3: "Wrong boot mode detected (0x4)" means GPIO46 is being held high.
Nothing may be connected to it. On the usual S3 board the pins run
`8, 3, 46, 9, 10, 11, 12`, so a wire meant for 9 easily lands on 46.

## Themes

| Theme | Look |
|---|---|
| Stock (default) | Copy of the original 1990 oil pressure gauge, 0 to 6 kg/cm2, with the same uneven spacing |
| Alt 1 | The first design: wide sweep, 0 to 120 psi, orange needle and a number |

Press the BOOT button on the board while the gauge is running to step to the
next theme. The board remembers the choice when it is switched off. Do not hold
BOOT while powering up: that starts upload mode instead.

Below 0.5 kg/cm2 every theme shows its warning in red. The knob covers 0 to
6 kg/cm2, so on Alt 1 it stops at about 85 of 120 psi.

To add a theme, copy a file in `src/themes/`, give it its own namespace and id,
and add it to the list in `src/themes.h`.

## What you should see

1. At power-on the needle sweeps to maximum and back. The screen works.
2. The needle then follows the knob. Maximum comes at about three quarters of
   a turn, because the C3 cannot measure all the way to 3.3 V.
3. With no potentiometer connected, the needle may wander or sit near zero.
   A still needle does not prove the knob is connected.

| Problem                       | Fix                                              |
|-------------------------------|--------------------------------------------------|
| Screen stays dark             | Check VCC, GND and BLK                           |
| Backlight on, no picture      | Check SCL, SDA, DC, CS and RES                   |
| Black shows as white          | `panel.invert = false` in `src/main.cpp`         |
| Red and blue are swapped      | `panel.rgb_order = true` in `src/main.cpp`       |
| Needle ignores the knob       | Touch the middle-leg wire to 3V3: if the needle goes to maximum, the board and wire are fine and the fault is at the potentiometer |
| Needle turns the wrong way    | Swap the potentiometer's outer legs              |
| Flicker or speckles           | Shorter wires, or lower `bus.freq_write`         |

Pins, knob range and warning level are in `src/config.h`.
