# DVMEGA HR3.27-MM firmware downloads

The [GitHub pre-release](https://github.com/mjwgeek/DVMEGA-Multimode/releases/tag/hr3.27-mm-host)
provides direct downloads of both verified Intel HEX files and their
[SHA-256 checksums](SHA256SUMS).

- **Multimode host** uses ordinary MMDVM protocol 1 commands with no
  bench transmit arm or fixed bench burst cap.
- **Multimode bench** is the archived diagnostic image with a private
  transmit arm and 3.1-second burst cap.

Both images target the original single-band UHF DVMEGA GPIO hotspot
with an ATmega328P. See [host compatibility](../README.md#host-compatibility),
[test results](../docs/test-methods.md) and [stock recovery](../docs/recovery.md)
before choosing an image.
