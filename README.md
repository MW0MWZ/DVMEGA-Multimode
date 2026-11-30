# DVMEGA HR3.27-MM multimode bench firmware

This snapshot preserves the exact hardware-tested build for the original
single-band UHF DVMEGA Raspberry Pi hotspot with an ATmega328P and ADF7021.
It is a diagnostic build. Normal WPSD operation leaves transmit disarmed.
The bench harness must explicitly arm each burst and the firmware caps
each burst at 3.1 seconds.

The [tested Intel HEX](artifacts/dvmega-hr3.27-mm-multimode-bench.hex)
contains 28,092 bytes at application addresses `0x0000–0x6DBB`. Its
[SHA-256 checksum](artifacts/SHA256SUMS) is published alongside it. Static
SRAM is 1,800 bytes. Do not flash this image on dual-band or other boards.

Physical receive passed in D-STAR, DMR, YSF, P25, NXDN and M17 with all
six modes enabled in WPSD and a 3-second RF hang. The combined build
produced clear DMR audio. Earlier single-mode tests exercised D-STAR,
YSF, P25 and NXDN downlinks. M17 downlink produced a receive indicator
without audio. See the [combined bench notes](docs/bench-validation.txt)
and [stock recovery notes](docs/recovery.md).

## Rebuild

Use AVR-GCC 7.3.0 and its accompanying AVR binutils. With the Arduino AVR
toolchain in `PATH`:

```sh
make -C firmware multimode-bench-compile
avr-objcopy -O ihex -R .eeprom firmware/multimode-bench-compile.elf rebuilt.hex
cmp rebuilt.hex artifacts/dvmega-hr3.27-mm-multimode-bench.hex
(cd artifacts && sha256sum -c SHA256SUMS)
```

If the compiler is outside `PATH`, pass `AVR_PREFIX=/path/to/bin/avr-`
to make and use that toolchain's `avr-objcopy`. The archived image was
rebuilt byte for byte from the archived source before this snapshot.

The modem code is based on MMDVM_HS. The source files retain their
upstream copyright and license notices. See [GPL license](firmware/LICENCE).
