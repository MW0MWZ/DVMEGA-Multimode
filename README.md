# DVMEGA HR3.27-MM multimode firmware

This AVR backport extends the original **single-band UHF DVMEGA Raspberry
Pi GPIO hotspot** from three digital voice modes to six. It keeps D-STAR,
DMR simplex and YSF/C4FM, and adds P25 Phase 1, NXDN4800 and M17. It uses
the board's ATmega328P and ADF7021 and speaks MMDVM protocol 1 over UART.
The scope is UHF simplex digital voice. See [what was left out and how
we fit six modes on the AVR](#what-we-left-out-and-what-we-optimized).

**Stable five-mode release.** [Download the five-mode HEX and its SHA-256 checksum](https://github.com/mjwgeek/DVMEGA-Multimode/releases/tag/hr3.27-mm-stable).
It supports D-STAR, DMR simplex, YSF/C4FM, P25 Phase 1 and NXDN4800.
Disable M17 and M17 networking in the host configuration when using this image.
The five retained modes were exercised on hardware during development.
The exact five-mode HEX passed build, protocol and AVR simulation checks.
An on-board flash and over-the-air test of this exact HEX are pending.

**Six-mode development build.** A single bench build received live RF calls in all six
modes through the host. The standard MMDVMHost image was subsequently
flashed and read back on the same board. WPSD was the host used for
physical validation, including startup with all six modes and gateways. The table below
identifies the image used for each downlink test.
**M17 over-the-air transmit audio remains unvalidated.** The handheld
detected RF during the M17 bench replays and played no voice.

[Host compatibility](#host-compatibility) · [Images](#firmware-images) · [Development](#from-stock-firmware-to-six-mode-operation) ·
[Mode results](#what-worked-over-the-air) · [Voice headers and YSF profiles](docs/voice-framing.md) · [Build](#rebuild-and-verify) ·
[Recovery](docs/recovery.md)

## Host compatibility

The firmware targets **MMDVMHost protocol 1**. The intended Raspberry Pi
host environments include classic Pi-Star, Pi-Star OS with the Pi-Star MCP
dashboard, and WPSD. Configure the host for the original single-band UHF
GPIO DVMEGA, simplex operation, and the board's UART at 115200 baud.

| Host environment | Status for this firmware |
|---|---|
| [Pi-Star](https://www.pistar.uk/) | Intended MMDVMHost configuration. This image has yet to be tested on classic Pi-Star. |
| [Pi-Star OS with Pi-Star MCP](https://www.pistar.uk/beta/) | Intended MMDVMHost configuration. This image has yet to be tested on Pi-Star OS. |
| WPSD | Physical flash, UART startup and the on-air tests described below used this host. |

The installed host build and its gateways determine which modes are
available in the dashboard and on the network. M17 requires an
M17-capable MMDVMHost build and an appropriate gateway for network use.
The [Pi-Star OS package list](https://github.com/MW0MWZ/MMDVM_APK)
does not list an M17 gateway.

The AVR HEX uses the original DVMEGA GPIO autoreset bootloader.
The [verified flashing and recovery path](docs/recovery.md) is the AVR
Arduino/STK500 workflow exercised on WPSD. Other distributions may
package different reset wrappers and flash tools.

## Firmware images

[Download the six-mode pre-release HEX files and checksums](https://github.com/mjwgeek/DVMEGA-Multimode/releases/tag/hr3.27-mm-host).

| Image | Flash | Static SRAM | Behavior |
|---|---:|---:|---|
| [Five-mode stable host HEX](artifacts/dvmega-hr3.27-mm-five-mode-host.hex) | 26,066 B | 1,791 B | Standard MMDVMHost control for five modes. The firmware excludes M17. |
| [Multimode host HEX](artifacts/dvmega-hr3.27-mm-multimode-host.hex) | 27,678 B | 1,791 B | Standard MMDVMHost mode selection, scanning and transmit. Uses ordinary modem commands with no bench arm, fixed burst duration or per-burst frame cap. |
| [Multimode bench HEX](artifacts/dvmega-hr3.27-mm-multimode-bench.hex) | 28,092 B | 1,800 B | Archived six-mode diagnostic with a private transmit arm and a 3.1-second RF burst cap. |

All three are application-only HEX files for the original single-band UHF
board. The five-mode image ends at `0x65D1`, leaving 3,480 bytes before
the end of the verified stock application range. The six-mode host image ends at `0x6C1D`, 1,868 bytes below the end of the
stock application range previously written and verified on the board.
The bootloader did not expose the fuses. The configured host timeout, normal
end-of-stream handling, queue flow control, and host and RF edge
watchdogs continue to apply. [SHA-256 checksums](artifacts/SHA256SUMS) ·
[Stock recovery instructions](docs/recovery.md)

## From stock firmware to six-mode operation

1. **Established stock recovery.** We identified the ATmega328P over the
   original GPIO autoreset jumper, read back the AVR, and compared the
   application against the non-Japan HR3.26 HEX. A physical stock restore
   wrote and verified all 29,546 application bytes. WPSD then detected
   HR3.26 again on the original UART.
2. **Ported the radio and modem paths to fit the AVR.** Stock disassembly
   guided the UHF GPIO and RF profiles. We kept one active RX decoder,
   one active TX encoder, shared queues and AVR program-memory tables.
   We tuned the mode profiles and checked bit output, TX/RX state changes,
   FIFO pacing and fault paths before full bench playback.
3. **Worked through receive and transmit one mode at a time.** We
   checked real handheld uplinks in WPSD, then used live network
   traffic or a controlled replay to test the downlink. DMR provided a
   known-good control from a stock BrandMeister TG 91 call. The custom
   firmware replayed it with clear audio, and a later bounded DMR build
   delivered clear audio from live WPSD traffic. P25 needed FIFO pacing
   and TX polarity corrections. YSF Wide and Narrow DN were verified
   separately, and Narrow DN needed its own TX polarity correction.
4. **Tested automatic switching on one combined image.** We enabled all
   six modes at once, set a 3-second WPSD RF hang, and isolated the voice
   gateways. The operator transmitted one mode at a time. WPSD logged
   each call and the modem returned to idle scanning after it. The P25
   retest used WPSD's radio-ID lookup override. D-STAR used a
   repeater-routed DV memory on the hotspot's module B.
5. **Installed the standard MMDVMHost build.** The new image kept
   the RF profiles from the combined bench and removed the diagnostic
   arm and fixed burst limits. After flash verification and a
   transmit-transport check with RF power commanded off, WPSD opened
   the modem with all six capabilities and ordinary transmit credits.
   The original Pi configuration was backed up before restoring the
   six RF modes and their network services.

[Chronological engineering log](docs/development-log.txt)

## What we left out and what we optimized

The build leaves out **POCSAG paging, analog FM, AX.25 packet radio and
duplex operation**. Those features are outside the six-mode UHF simplex
port. The installed stock HR3.26 image was preserved for recovery.

The ATmega328P has 32 KiB of flash and 2 KiB of SRAM. To fit all six
modes alongside the original bootloader, we made these changes:

- The modem keeps **one active RX decoder and one active TX encoder**.
  Each uses shared storage sized for the largest mode. Switching modes
  reinitializes the active objects in place. [Shared modem state](firmware/modem.cpp)
- Modes reuse **one transmit FIFO**. The host image reserves up to
  560 bytes for P25 because its LDUs are larger and the tested host retains a
  credit in reserve. The other modes use their smaller queue limits
  within the same storage. [Shared FIFO](firmware/SerialRB.cpp)
- Large lookup tables live in **AVR program flash** via `PROGMEM`.
  Packing the upper nibbles of the DMR slot-type decode table reduced
  that table from 8 KiB to 5 KiB while preserving all 2,048 entries.
  [DMR slot-type tables](firmware/DMRSlotType.cpp)
- D-STAR calculates the **660 header interleave positions** as needed.
  RX and TX share the position generator, and a byte-for-byte loopback
  checked the resulting header and voice stream.
  [D-STAR framing tests](docs/voice-framing.md#d-star-dv)
- The AVR build uses **size optimization, link-time optimization and
  unused-section removal**. [Build rules](firmware/Makefile)

The resulting host HEX occupies **27,678 bytes of application flash**
and **1,791 bytes of static SRAM**. That leaves 257 bytes of SRAM before
runtime stack use. The flash image fits 1,868 bytes below the verified
HR3.26 application end. [Memory and validation details](docs/test-methods.md#standard-mmdvmhost-image)

## What worked over the air

Uplink results are from real handheld transmissions with all six modes
enabled on the **combined bench**. Downlink results identify the build on
which the operator made the observation. BER and duration are from WPSD.

| Mode | Combined-bench handheld uplink | Handheld downlink observation |
|---|---|---|
| D-STAR | 8.6 s, 1.0% BER | Clear voice on the dedicated D-STAR bench |
| DMR simplex | 10.6 s, 0.4% BER | Clear TG 91 voice on the combined bench and on the dedicated live WPSD bench |
| YSF/C4FM | Wide V/D-1, 6.8 s, 0.6% BER | Audible Wide V/D-1 and clear corrected Narrow DN on dedicated YSF benches |
| P25 Phase 1 | 9.9 s, 2.8% BER | About one second of voice on the corrected P25 bench |
| NXDN4800 | 8.2 s, 2.2% BER | Operator confirmed downlink reception on the dedicated NXDN bench |
| M17 | CAN 0, 11.3 s, 0.9% BER | **Voice downlink unvalidated.** The DM-32UV showed RX activity and played no voice. |

For M17, we tried raw-frame replay, WPSD-regenerated frames, independently
encoded Codec2 speech, and a fresh handheld capture after a codeplug
change. The local Lyra decoder recovered a valid link setup and all 48
speech payloads from the reference stream. Codec2 decoded 1.92 seconds of
non-silent audio locally. On the physical bench, four separate bursts
totaled 10.13 seconds of modem-reported airtime and produced four RX
indications. Physical RF symbols and handheld Codec2 timing remain
unmeasured. The repeat result leaves RF acquisition and handset audio
handling open. [Detailed mode tests](docs/test-methods.md#physical-rf-results-from-the-diagnostic-builds)

## Voice headers and mode-specific tests

The [voice framing record](docs/voice-framing.md) walks through the
actual D-STAR DV header and EOT capture, DMR Voice LC and terminator
bursts, YSF FICH frames and deviation variants, P25 HDU/LDU/TDU pacing,
NXDN late entry and release, and M17 link setup and Codec2 stream
tests. It includes unsuccessful attempts alongside the confirmed
results. The [YSF FICH evidence](docs/evidence/ysf-fich.tsv) has the
retained encoded fields and CRC-validated classifications for the
Wide V/D-1 and Narrow DN tests. The attempted VW capture yielded no
decodable frames.

## Equipment and validation boundaries

| Environment | What it established |
|---|---|
| Original UHF DVMEGA on a Raspberry Pi 3 Model B Rev 1.2, WPSD MMDVMHost `20261128_WPSD`, 115200 baud on `/dev/ttyAMA0` | Bootloader signature, application flash verification, real WPSD UART communications, mode scanning and the physical radio tests above |
| Operator's mode-capable handhelds, including a Baofeng DM-32UV with Lyra firmware for M17 | Live voice uplink and receive-side observations on 438.800 MHz simplex, with +300 Hz modem offsets |
| TinySA Ultra+ with an antenna | Qualitative RF activity only. Absolute power, deviation and spectral emissions remain unmeasured. |
| Debian 13 x86-64 LXC, AVR-GCC 7.3.0, ASan/UBSan, simavr and the WPSD host under QEMU | Reproducible builds, 21 native regression targets, modeled register and latch transitions, host-loss recovery and offline Codec2 checks |

On the standard host image, the AVR simulation accepted an uninterrupted
10.855-second M17 sequence and observed one return to RX followed by a
PA-off register write. The actual modem accepted an equivalent
10.856-second sequence and returned to idle with RF power commanded off.
These tests validate transport duration and shutdown behavior under the
tested conditions. A complete on-air voice matrix for the standard image
is still pending, along with calibrated RF measurements and physical
latch-edge timing. [On-board host-image validation](docs/test-methods.md#on-board-host-image-validation)

## WPSD observations after the flash

Repeated M17 calls on reflector module C appeared as incoming network
traffic in WPSD both before and after the new image was flashed. The logs
showed zero matching RF uplinks. The operator disabled M17 and M17
networking while investigating, and the calls stopped reaching the
hotspot.

One unfinished M17 log entry still held the red TX badge after M17 was
disabled, including in a private browser tab. We reproduced the server
parser behavior, archived and cleared the active log, and installed a
local dashboard patch that ignores unfinished calls from a previous
host process, disabled modes and expired calls.
[Dashboard diagnosis and patch](docs/test-methods.md#stale-tx-dashboard-badge-and-local-fix)

WPSD's dashboard can display `dvmpis` because the Modem Type cell reads
saved metadata. The current firmware identity is the string in
MMDVMHost's protocol startup log, `MMDVM_HS DVMEGA HR3.27-MM MULTIMODE HOST`.
[Post-flash observations](docs/test-methods.md#post-flash-wpsd-observations)

## Rebuild and verify

Use AVR-GCC 7.3.0 and its accompanying AVR binutils. With the Arduino AVR
toolchain in `PATH`:

```sh
make -C firmware five-mode-host
cmp firmware/five-mode-host.hex artifacts/dvmega-hr3.27-mm-five-mode-host.hex
make -C firmware five-mode-integration-native

make -C firmware multimode-host
cmp firmware/multimode-host.hex artifacts/dvmega-hr3.27-mm-multimode-host.hex

make -C firmware multimode-bench-compile
avr-objcopy -O ihex -R .eeprom firmware/multimode-bench-compile.elf rebuilt-bench.hex
cmp rebuilt-bench.hex artifacts/dvmega-hr3.27-mm-multimode-bench.hex

(cd artifacts && sha256sum -c SHA256SUMS)
```

Both archived HEX files were rebuilt byte for byte from the repository
source. For a compiler outside `PATH`, pass `AVR_PREFIX=/path/to/bin/avr-`
to make and use that toolchain's `avr-objcopy`. The `physical-candidate`
and `physical-shadow` targets are compile-only.
[Native regression commands](docs/test-methods.md#standard-mmdvmhost-image)

- [Modem protocol, shared state and mode selection](firmware/modem.cpp)
- [Idle receive scanner](firmware/scan.h)
- [ADF7021 mode profiles](firmware/adf_rx_plan.cpp)
- [Physical RF transport and watchdogs](firmware/physical_candidate.cpp)
- [Stock HR3.26 recovery](docs/recovery.md)
- [Combined diagnostic results](docs/bench-validation.txt)

## Acknowledgments

Thank you to **Lyra (`donttellmeimcute`)**. Her modified Baofeng DM-32UV
firmware made this over-the-air multimode testing possible. We used the
Lyra-equipped handheld in the bench work and used her project's M17
frame decoder for the offline link-setup and speech-payload checks.
[Lyra's DM32-nxdn-p25 firmware on GitHub](https://github.com/donttellmeimcute/DM32-nxdn-p25)

The DVMEGA modem code is based on MMDVM_HS. The source retains upstream
copyright and license notices. [GPL license](firmware/LICENCE)
