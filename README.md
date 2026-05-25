# Selenite

Arduino Nano firmware for a WS2812B LED strip controlled by a common 24-key NEC IR remote.

## Hardware

- Board: Arduino Nano ATmega328
- LED strip: WS2812B on digital pin 2
- IR receiver: digital pin 3
- LED count: 19
- Serial monitor: 115200 baud

## Remote Protocol

The sketch expects NEC IR commands at address `0xEF00`. Incoming packets are printed to the serial monitor with their protocol, address, command, assumed label, raw data, and repeat status.

Repeat frames reuse the last real command. Only brightness up and brightness down repeats are handled, so holding a brightness button keeps dimming or brightening. Repeated color and mode commands are ignored to avoid accidental mode changes from noisy repeat frames.

## Remote Commands

| Button label | Command | Firmware action | Result |
| --- | --- | --- | --- |
| Brightness up | `0x17` | `BrightnessUp` | Raises strip brightness by 16, or lightning intensity when strobe mode is active. |
| Brightness down | `0x16` | `BrightnessDown` | Lowers strip brightness by 16, or lightning intensity when strobe mode is active. |
| Off | `0x15` | `PowerOff` | Turns the strip off. |
| On | `0x14` | `PowerOn` | Turns the strip on using the current solid color. |
| Red | `0x13` | `Red` | Solid red. |
| Green | `0x12` | `Green` | Solid green. |
| Blue | `0x11` | `Blue` | Solid blue. |
| White | `0x10` | `White` | Solid white. |
| Scarlet | `0x0F` | `Scarlet` | Solid scarlet. |
| Light green | `0x0E` | `LightGreen` | Solid light green. |
| Periwinkle | `0x0D` | `Periwinkle` | Solid periwinkle. |
| Flash | `0x0C` | `Fire` | Animated fire effect. |
| Orange | `0x0B` | `Orange` | Solid orange. |
| Mint | `0x0A` | `Mint` | Solid mint. |
| Aubergine | `0x09` | `Aubergine` | Solid aubergine. |
| Strobe | `0x08` | `Lightning` | Lightning sparkle effect based on the current color. |
| Tangerine | `0x07` | `Tangerine` | Solid tangerine. |
| Sky | `0x06` | `Sky` | Solid sky blue. |
| Purple | `0x05` | `Purple` | Solid purple. |
| Fade | `0x04` | `Confetti` | Pulsing two-pixel confetti fade effect. |
| Yellow | `0x03` | `Yellow` | Solid yellow. |
| Aqua | `0x02` | `Aqua` | Solid aqua. |
| Violet | `0x01` | `Violet` | Solid violet. |
| Smooth | `0x00` | `Pacifica` | Slow ocean-wave effect seeded from the previous and current solid colors. |

## Build

```sh
~/.platformio/penv/bin/pio run
```

Upload with the PlatformIO environment `nanoatmega328old`.
