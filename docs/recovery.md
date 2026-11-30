# Stock HR3.26 recovery

This board recovers through its AVR Arduino/STK500 bootloader
(`m328p`, GPIO autoreset, 115200 baud). The hardware test used the WPSD
`/usr/bin/avrdude` autoreset wrapper on `/dev/ttyAMA0`. On Pi-Star or
Pi-Star OS with Pi-Star MCP, check the installed AVR flasher, GPIO reset
path and UART before using the command below. The verified non-Japan
stock application HEX is `/usr/local/bin/firmware/dvmega_gpio.hex` on the
tested host. Its SHA-256 is
`bc395a78dc5f3be5a726f0e507f68ec8eff713fa9e946d2f363e3bb2e5a973fd`.

For authorized recovery, record the active host services, stop MMDVMHost
and the watchdog and timers that can restart it, check UART exclusivity, and
verify the stock HEX checksum. The tested command was:

```sh
/usr/bin/avrdude -p m328p -c arduino -P /dev/ttyAMA0 -b 115200 \
  -U flash:w:/usr/local/bin/firmware/dvmega_gpio.hex:i
```

Retain AVR signature and post-write verification. Leave fuses, lock bits,
and the bootloader alone. Restore the captured service states and verify
that MMDVMHost owns the UART and reports protocol 1 and DVMEGA HR3.26.
The stock comparison verified all 29,546 application bytes on hardware.

The stock HEX can also be recovered from the original development
workspace's `references/DVMEGA_RH_V326_RPI.zip`. The original raw
readback is kept in that workspace and is unsuitable as a flash image.
