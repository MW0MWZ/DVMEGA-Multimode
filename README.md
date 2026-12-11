<h1 align="center">DVMEGA-Multimode</h1>

<p align="center">
  <strong>Open multimode firmware for the original DVMEGA Raspberry Pi hotspot</strong><br>
  D-Star · DMR · YSF · P25 · NXDN · M17 · POCSAG · dPMR
</p>

<p align="center">
  <a href="https://github.com/MW0MWZ/DVMEGA-Multimode/actions/workflows/build.yml"><img alt="Build" src="https://github.com/MW0MWZ/DVMEGA-Multimode/actions/workflows/build.yml/badge.svg"></a>
  <a href="https://github.com/MW0MWZ/DVMEGA-Multimode/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/MW0MWZ/DVMEGA-Multimode?sort=semver&label=release"></a>
  <a href="https://github.com/MW0MWZ/DVMEGA-Multimode/releases"><img alt="Downloads" src="https://img.shields.io/github/downloads/MW0MWZ/DVMEGA-Multimode/total"></a>
  <a href="firmware/LICENCE"><img alt="Licence: GPL-2.0" src="https://img.shields.io/badge/licence-GPL--2.0-blue"></a>
</p>

<p align="center">
  <a href="https://www.dvmega.nl/wp-content/uploads/2018/11/RPI_SBR.png"><img alt="DVMEGA single-band Raspberry Pi hotspot" src="https://www.dvmega.nl/wp-content/uploads/2018/11/RPI_SBR-300x220.png" width="300"></a>
  <a href="https://www.dvmega.nl/wp-content/uploads/2018/11/RPI_DBR.png"><img alt="DVMEGA dual-band Raspberry Pi hotspot" src="https://www.dvmega.nl/wp-content/uploads/2018/11/RPI_DBR-300x197.png" width="300"></a><br>
  <sub>DVMEGA single-band and dual-band Raspberry Pi hotspots. Photos: <a href="https://www.dvmega.nl/raspberry-hotspot/">DVMEGA, dvmega.nl</a></sub>
</p>

DVMEGA-Multimode turns the original DVMEGA Raspberry Pi hotspot into an
MMDVM_HS-compatible modem that MMDVM-Host drives like any other, on its
original ATmega328P and ADF7021, with no hardware changes. It also builds
for the DVMEGA shield on an Arduino Mega.

| | |
|---|---|
| **Modes** | D-Star · DMR · YSF · P25 · NXDN · M17 · POCSAG (transmit) · dPMR |
| **Operation** | Simplex hotspot, 70 cm, and 2 m on dual-band boards |
| **Host** | MMDVM-Host (protocol 1), as an MMDVM_HS modem on `/dev/ttyAMA0` at 115200 |
| **Hardware** | DVMEGA Raspberry Pi hotspot (GPIO): ATmega328P + ADF7021<br>DVMEGA shield on an Arduino Mega: ATmega2560 + ADF7021 (untested) |

| Mode | Stock HR3.26 | DVMEGA-Multimode |
|---|:---:|:---:|
| D-Star | ✅ | ✅ |
| DMR (simplex) | ✅ | ✅ |
| YSF / C4FM | ✅ | ✅ |
| P25 Phase 1 | ❌ | ✅ |
| NXDN 4800 | ❌ | ✅ |
| M17 | ❌ | ✅ |
| POCSAG paging (transmit) | ❌ | ✅ |
| dPMR (untested on air) | ❌ | ✅ |
| D-Star over the DV-RPTR host protocol | ✅ | ✅ |

## Features

- **MMDVM_HS protocol.** Works with an unmodified MMDVM-Host, MMDVMCal,
  Pi-Star and WPSD, which recognise it as an MMDVM_HS hotspot.
- **Every stock mode, plus P25, NXDN, M17, POCSAG and dPMR,** in the
  original 32 KB of flash.
- **MMDVMCal BER tests** in D-Star, DMR, YSF, P25 and NXDN, as Pi-Star
  runs them for auto calibration.
- **Separate RX and TX frequencies,** so `RXOffset` and `TXOffset` work.
- **Low receive gain** (AGC off, LNA in high-linearity mode), which gives a
  lower BER with a nearby radio than the stock automatic gain.
- **Stock behaviour kept:** the status LED and TX/RX pins, BlueDV's RF
  power command, older MMDVM-Host configuration frames and the DV-RPTR
  host protocol for D-Star.
- **Safe to try.** The bootloader is untouched, so you can always go back
  to stock.

The modem has no RSSI: the DVMEGA cannot read it, and the stock firmware
doesn't either.

## Frequencies

| Band | Boards | Frequencies | Japan build |
|---|---|---|---|
| 70 cm | single-band and dual-band | 430.000 – 450.000 MHz | 430.000 – 440.000 MHz |
| 2 m | dual-band | 144.000 – 148.000 MHz | 144.000 – 146.000 MHz |

The modem refuses (NAKs) frequencies outside these bands. A POCSAG
frequency outside them disables only POCSAG. 450 MHz is the top of 70 cm in
any country; Japan's allocations end at 146 and 440 MHz, so the Japan build
stops there.

### Two radios

A dual-band board has two ADF7021s, one per band. As the stock firmware
does, the modem picks the radio from the frequency MMDVM-Host sets:
below 200 MHz the 2 m radio, otherwise the 70 cm one. Nothing changes in
MMDVM-Host: set a 2 m or a 70 cm frequency, and the modem switches.

- At start-up the modem looks for the 2 m radio, as stock does (it counts
  the radio's clock). On a single-band board 2 m frequencies are refused.
- RX and TX must be in the same band, as one radio does both: a pair split
  across 2 m and 70 cm is refused.
- A POCSAG frequency may be in the other band: the modem changes radio for
  the pages, and back afterwards.
- `RXInvert` and `TXInvert` are ignored: the radio is on the board, so the
  polarity is fixed, as in the stock firmware. D-Star is non-inverted; every
  other mode is inverted. It is the same on both bands.

> **2 m is untested on air.** It follows the stock firmware's VHF register
> settings and radio selection, and passes the native tests, but has not
> yet been tried on a dual-band board.

## LED

The status LED and the TX (A0) and RX (A1) pins behave as the stock
firmware's.

## Identification

The modem reports itself MMDVM_HS-style, with the commit it was built from:

```
MMDVM_HS-v1.6.4 <date> 14.7456MHz ADF7021 DV-Mega FW by WG5EEK dPMR GitID #<commit>
```

The Mega build adds ` Mega` before ` dPMR`, and the Japan build ` Japan`
after it. ` dPMR` tells MMDVM-Host that the modem has dPMR, as MMDVM_HS
with dPMR does.

It follows the MMDVM_HS form: version, build date, crystal and radio.
Pi-Star, Pi-Star MCP and MMDVMCal use it to recognise the board. Over the
DV-RPTR protocol the modem still answers as stock (`DV-MEGA R3.26A`).

## Download

Each [release](../../releases) has the firmware ready to flash:

| File | For |
|---|---|
| `dvmega-multimode-<version>.hex` | the DVMEGA Raspberry Pi hotspot (ATmega328P) |
| `dvmega-multimode-<version>-japan.hex` | the same, limited to Japan's 430–440 MHz |
| `dvmega-multimode-<version>-mega.hex` | the DVMEGA shield on an Arduino Mega (ATmega2560) |
| `dvmega-multimode-<version>-mega-japan.hex` | the same, limited to Japan's 430–440 MHz |

The Mega images are built from the same code with the Mega's pin map, but
have not been tried on a board yet.
| `SHA256SUMS` | checksums |

## Flashing

### The bootloader wire

The DVMEGA Raspberry Pi boards need one wire soldered on before they can be
flashed: it lets the flasher reset the ATmega328P into its bootloader.
Solder it from the pad to the header pin marked *Connect here*. Only the Pi
boards need it; the Arduino shields don't.

<p align="center">
  <img alt="Bootloader wire on the single-band Raspberry Pi DVMEGA" src="images/flash-wire-singleband.png" width="640"><br>
  <sub>Single-band Raspberry Pi DVMEGA (Fig. 1)</sub>
</p>

<p align="center">
  <img alt="Bootloader wire on the dual-band Raspberry Pi DVMEGA" src="images/flash-wire-dualband.png" width="640"><br>
  <sub>Dual-band Raspberry Pi DVMEGA (Fig. 2)</sub>
</p>

<p align="center">
  <sub>Figures: DVMEGA, from the <a href="https://www.dvmega.nl/wp-content/uploads/2018/11/DVMEGA-BlueDV-manual.pdf">DVMEGA BlueDV installation manual</a> (dvmega.nl)</sub>
</p>

### Flashing the firmware

Stop MMDVM-Host (and anything else using `/dev/ttyAMA0`), then flash
through the DVMEGA's bootloader with `avrdude`, using your host's GPIO
auto-reset wrapper:

```sh
avrdude -p m328p -c arduino -P /dev/ttyAMA0 -b 115200 \
  -U flash:w:dvmega-multimode-<version>.hex:i
```

WPSD and Pi-Star can also update DVMEGA firmware from their own tools.
Leave the fuses, lock bits and bootloader alone. Only flash firmware meant
for this board.

To go back to stock, flash the stock HR3.26 image the same way:

```sh
avrdude -p m328p -c arduino -P /dev/ttyAMA0 -b 115200 \
  -U flash:w:DVMEGA_RH_V326_UNO.hex:i
```

MMDVM-Host should then report `DVMEGA HR3.26`.

On an Arduino Mega, flash through its USB port and bootloader instead (no
wire needed), with the Mega image; to go back to stock, use
`DVMEGA_RH_V326_MEGA.hex` the same way:

```sh
avrdude -p m2560 -c wiring -P /dev/ttyACM0 -b 115200 -D \
  -U flash:w:dvmega-multimode-<version>-mega.hex:i
```

Unmodified copies of the
factory firmware are kept in [`stock-firmware/`](stock-firmware/), only for
archive purposes and to help recover a board to its factory firmware should
that ever be needed. `DVMEGA_RH_V326_UNO.hex` is the image for the Raspberry
Pi hotspot; check it against its `.sha256` first.

## Host set-up

In `MMDVM-Host.ini`:

```ini
[Modem]
Protocol=uart
UARTPort=/dev/ttyAMA0
UARTSpeed=115200
```

On an Arduino Mega, `UARTPort` is the Mega's USB serial port, usually
`/dev/ttyACM0`.

Then set your frequencies and enable the modes you want as usual.

dPMR needs an MMDVM-Host with dPMR support. It uses the NXDN radio
settings (both are 4FSK at 2400 symbols/s).

## Building

The firmware builds with AVR-GCC 7.3.0, from Arduino's
`avr-gcc-7.3.0-atmel3.6.1-arduino7` tool chain:

```sh
make -C firmware multimode-host    # -> firmware/multimode-host.hex
make -C firmware test              # native tests (host g++)
```

`MEGA=1` builds for the Arduino Mega and `JAPAN=1` the Japan image, for
example `make -C firmware multimode-host MEGA=1 JAPAN=1`. Use
`AVR_PREFIX=/path/to/bin/avr-` for a compiler outside `PATH`. The image
carries the commit and its date; the same commit gives the same bytes.
`firmware/stack_audit.py` estimates the worst-case stack from the image's
disassembly.

## Credits

- **[DVMEGA-Multimode](https://github.com/mjwgeek/DVMEGA-Multimode)** by
  Mike WG5EEK: the port of the MMDVM_HS modem to the DVMEGA's ATmega328P,
  and the six-mode firmware this builds on.
- **[MMDVM_HS](https://github.com/juribeparada/MMDVM_HS)** by Jonathan
  Naylor G4KLX and Andy Uribe CA6JAU, which provides the protocol code and
  the host protocol, building on [MMDVM](https://github.com/g4klx/MMDVM)
  by Jonathan Naylor G4KLX.
- **MW0MWZ**: v1.6.4 (POCSAG, MMDVMCal support, low-gain receive and
  stock HR3.26 parity), clean-up and tooling.
- **[DVMEGA](https://www.dvmega.nl/)** for the hardware, the stock firmware,
  the board photos and the bootloader wire figures.

With thanks to Lyra for the DM-32UV firmware used in the original
multimode over-the-air testing, and to the WPSD team. Each source file
names its copyright holders.

## Licence

GPL-2.0. See [`firmware/LICENCE`](firmware/LICENCE).
