# DVMEGA HR3.27-MM multimode firmware

AVR firmware for the original single-band UHF DVMEGA Raspberry Pi hotspot
with an ATmega328P and ADF7021. It supports D-STAR, DMR simplex, YSF/C4FM,
P25 Phase 1, NXDN4800 and M17 with WPSD MMDVM protocol 1.

## Images

| Image | Purpose |
|---|---|
| [Multimode host HEX](artifacts/dvmega-hr3.27-mm-multimode-host.hex) | Standard WPSD-controlled operation in all six modes |
| [Multimode bench HEX](artifacts/dvmega-hr3.27-mm-multimode-bench.hex) | Archived diagnostic with a private transmit arm and 3.1-second burst cap |

Both images are application-only and intended for the original single-band
UHF board. Verify the [SHA-256 checksums](artifacts/SHA256SUMS).

The host image accepts ordinary WPSD mode selection and voice frames. It
has no bench transmit arm, fixed firmware burst duration or per-burst frame
cap. Normal receive scanning, end-of-stream handling, host and RF edge
watchdogs, FIFO flow control and WPSD's configured timeout still apply.
POCSAG, analog FM, AX.25 and duplex are outside the target.

**Validation status.** All six modes passed physical receive on the
combined bench. The host image was built from the same RF profiles.
M17 downlink audio is unvalidated. The DM-32UV observed RF during earlier
replays and produced no audible voice. See the [test methods and results](docs/test-methods.md) for image-specific hardware and simulation coverage.

## Build

Use AVR-GCC 7.3.0 and its accompanying AVR binutils. With the Arduino AVR
toolchain in `PATH`:

```sh
make -C firmware multimode-host
cmp firmware/multimode-host.hex artifacts/dvmega-hr3.27-mm-multimode-host.hex

make -C firmware multimode-bench-compile
avr-objcopy -O ihex -R .eeprom firmware/multimode-bench-compile.elf rebuilt-bench.hex
cmp rebuilt-bench.hex artifacts/dvmega-hr3.27-mm-multimode-bench.hex

(cd artifacts && sha256sum -c SHA256SUMS)
```

For a compiler outside `PATH`, use `AVR_PREFIX=/path/to/bin/avr-` with
make and the corresponding `avr-objcopy`. The `physical-candidate` and
`physical-shadow` targets are compile-only.

- [Test methods, equipment and validation matrix](docs/test-methods.md)
- [Chronological engineering log](docs/development-log.txt)
- [Stock HR3.26 recovery](docs/recovery.md)
- [Combined diagnostic results](docs/bench-validation.txt)

The modem code is based on MMDVM_HS. The source retains upstream
copyright and license notices. See the [GPL license](firmware/LICENCE).
