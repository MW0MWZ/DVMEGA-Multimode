# Stock DVMEGA firmware (archive copy)

This folder keeps **unmodified archive copies of the DVMEGA's original
factory firmware**.

> **It is hosted here only for archive purposes, and to help recover a
> board to its factory firmware should that ever be needed.**

It is not part of DVMEGA-Multimode: it is not built, changed or covered by
this repository's licence. Its copyright stays with its authors.

The files come from the `DVMEGA_RH_V326_UNO`, `DVMEGA_RH_V326_MEGA`,
`DVMEGA_GMSK_UNO` and `DVMEGA_GMSK_MEGA` downloads on the
[DVMEGA downloads page](https://www.dvmega.nl/downloads/), exactly as they
come out of those zips (only the firmware is kept). Each has a `.sha256`
checksum file beside it.

| Firmware | SHA-256 |
|---|---|
| `DVMEGA_RH_V326_UNO.hex` | `bc395a78dc5f3be5a726f0e507f68ec8eff713fa9e946d2f363e3bb2e5a973fd` |
| `DVMEGA_RH_V326_UNO_JAPAN.hex` | `7e6b656655d6dd54439dc1e4f4f0e88c52bdc62a5f0a299d5dd7aeecbd02e0c3` |
| `DVMEGA_RH_V326_MEGA.hex` | `e7824f9128b43540a7a9b669a75806e9054526efa4f4dacca116b8040a1c868e` |
| `DVMEGA_RH_V326_MEGA_JAPAN.hex` | `b7c18ea2de51939217b65906c1f7db2c8babf70625f0f51121e59dc5719bf89d` |
| `dvmega_dvnode_V151A_UNO.hex` | `b70baff8e9b98e7ed3ab54f4f678ae4637ddd65c884dd4f5341e37c2d5ba0d92` |
| `dvmega_dvnode_V151A_MEGA.hex` | `b6363adf90a81131b392e7c4ba6e43f5f49b38ead06f708ed5ba4f7e5e94db9d` |

- **RH V3.26:** the radio firmware, version 3.26, in UNO (ATmega328P) and
  MEGA (ATmega2560) builds, each with a Japan variant.
- **GMSK:** the DV-Node firmware V1.51A for the GMSK (D-Star) board, in UNO
  and MEGA builds.

`DVMEGA_RH_V326_UNO.hex` is the image for the DVMEGA Raspberry Pi hotspot,
verified on hardware. See [Flashing](../README.md#flashing) for how to
restore it.

The files were checked against the downloads dvmega.nl served on
2026-12-11. Where the original downloads are still available, prefer them.
Only flash firmware intended for your exact hardware.

Check a file before flashing it:

```sh
sha256sum -c DVMEGA_RH_V326_UNO.hex.sha256
```

Firmware credit: [DVMEGA](https://www.dvmega.nl/).
