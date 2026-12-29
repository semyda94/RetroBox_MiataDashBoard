# RetroBox_MiataDashBoard

Digital dashboard for a 1990 Mazda MX-5 (Miata) NA.

First step of the dashboard project: one small gauge on a 1.28" GC9A01 round
screen, with a potentiometer standing in for the oil pressure sender.

Never connect the ESP32 to the car's 12 V or to the car's own sender wire. For a
parked test on the real sender, use the circuit in `wiring/sender_wiring.svg`,
powered from a USB power bank.

`INPUT_IS_SENDER` in `src/config.h` picks the input: `true` for the car's oil
pressure sender, `false` for a potentiometer on the desk. In sender mode the
screen says NO SENDER if the sender wire is broken or shorted, or if the signal
wire to the ESP32 comes loose. The sender figures are
not yet checked against a mechanical gauge.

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

## Themes and units

| Theme | Look |
|---|---|
| Stock (default) | Copy of the original 1990 oil pressure gauge, with the same uneven spacing |
| Alt 1 | The first design: wide even sweep, orange needle and a number |

| Unit | Dial |
|---|---|
| kg/cm2 (default) | 0, 2, 4, 6 |
| psi | 0, 30, 60, 90 |

Use the BOOT button while the gauge is running:

- **Tap:** next theme
- **Hold for 3 seconds:** next unit

Every theme works with every unit, and the board remembers both when it is
switched off. Do not hold BOOT while powering up: that starts upload mode
instead. RST only restarts the board.

The knob covers 0 to 6 kg/cm2, which is 85 psi, so it stops just short of 90.

To add a theme, copy a file in `src/themes/`, give it its own namespace and id,
and add it to the list in `src/themes.h`. Units are listed in `src/units.h`.

## Low pressure warning

Below 0.8 kg/cm2 (about 11 psi) for half a second, the whole screen flashes red
twice a second. It stops once the pressure is back above 1.0 kg/cm2. For the
first 5 seconds after power-on there is only a steady red sign, to give the
engine time to build pressure.

| 1990 1.6 engine | Normal pressure |
|---|---|
| 1000 rpm | 2.0 to 3.0 kg/cm2 (28 to 43 psi) |
| 3000 rpm | 3.0 to 4.0 kg/cm2 (43 to 57 psi) |

Source: [Moss Miata, 1990 specifications](https://mossmiata.com/miata-1990). The
0.8 limit is a warm idle minimum quoted on a forum, not checked against the
workshop manual.

**The gauge does not know the engine speed, so it cannot tell that a pressure
fine at idle is too low at high rpm.** Keep an eye on the needle.

The levels and timing are in `src/config.h`.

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
