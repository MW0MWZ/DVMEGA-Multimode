# DVMEGA test methods and validation

The AVR application uses the MMDVM protocol 1 serial interface.
[Host compatibility](../README.md#host-compatibility) describes the
Pi-Star, Pi-Star MCP and WPSD targets. WPSD supplied the installed host
binary, gateways and dashboard for the physical tests below.

## Equipment and environment

- Original DVMEGA single-band UHF Raspberry Pi GPIO hotspot. AVR signature
  `0x1e950f` confirmed the ATmega328P. The design uses the ADF7021 RF
  transceiver. The bootloader and register analysis support the 16 MHz AVR
  and 14.7456 MHz RF-reference assumptions used in the software.
- Raspberry Pi 3 Model B Rev 1.2, 32-bit WPSD on Raspbian 11, kernel
  6.1.21-v7+, MMDVMHost `20261128_WPSD`, serial protocol 1 at 115200 baud
  on `/dev/ttyAMA0`. The tests used 438.800 MHz simplex, modem offsets of
  +300 Hz, TXInvert 1 and RXInvert 0.
- Operator's mode-capable handhelds on the same simplex channel.
  The identified M17 handheld was a Baofeng DM-32UV running Lyra custom
  firmware. Exact models or builds were not recorded for every other mode.
- TinySA Ultra+ with an antenna for qualitative RF detection. This setup
  gave a relative visual indication only. Absolute output power,
  deviation, occupied bandwidth, spectral emissions and physical
  ADF7021 latch-edge timings were not measured with calibrated instruments.
- Debian 13 x86-64 Codex LXC, AVR-GCC 7.3.0, GNU make, GCC with ASan/UBSan,
  simavr, and the installed ARM WPSD host binary under QEMU with a virtual
  UART for offline protocol playback. The LXC also ran the Lyra frame
  decoder and Codec2 3200 decoder for M17 reference checks.

## From stock to the six-mode bench

1. Read the stock bootloader signature and flash through the existing
   GPIO autoreset jumper and Arduino/STK500 wrapper. Compare application
   bytes against the verified non-Japan HR3.26 image. Verify actual stock
   recovery on the Pi with avrdude and a fresh WPSD connection. Fuse reads
   were unavailable through this bootloader.
2. Analyze stock disassembly and iterate on the UHF profiles, GPIO
   routing, interrupt service and ADF7021 transitions. Reuse the shared
   RX/TX arenas and frame queue to fit the ATmega328P. In simulator
   scenarios record the emitted TX bits and register latches, and check
   the transitions back to receive and PA-off register values.
3. Test isolated receive builds. Capture actual handheld transmissions
   through the serial protocol and WPSD. Progress to bounded single-mode
   transmit with the normal WPSD path or direct UART playback of captured
   frames, depending on the mode. The operator checks the target handheld
   for decoded audio. RF activity on the TinySA is supporting evidence
   only.
4. Flash and read back the exact combined six-mode diagnostic. Run WPSD
   with local voice gateways isolated and all six modes enabled at
   a 3-second RF hang. Key each handset for a voice call and check the
   fresh WPSD call log, BER, modem mode byte and return to scan. D-STAR
   used the hotspot's module B with a repeater-routed, zero-offset DV
   memory. P25 used NAC 0x293 with WPSD's ID lookup override, which was
   diagnosed by replaying recorded P25 UART frames into the same host
   binary with the override off and on.

## Physical RF results from the diagnostic builds

| Mode | Combined bench uplink into WPSD | Downlink evidence |
|---|---|---|
| D-STAR | 8.6 s, 1.0% BER | Operator heard clear voice on the dedicated D-STAR bench |
| DMR | 10.6 s, 0.4% BER | Operator heard clear TG 91 voice on the combined bench |
| YSF | Wide V/D-1, 6.8 s, 0.6% BER | Operator heard Wide V/D-1 and corrected Narrow DN voice on the YSF benches |
| P25 | 9.9 s, 2.8% BER | Operator heard a short voice excerpt on the dedicated P25 bench |
| NXDN4800 | 8.2 s, 2.2% BER | Operator confirmed downlink reception on the dedicated NXDN bench |
| M17 | CAN 0, 11.3 s, 0.9% BER | **Voice downlink unvalidated.** Activity indicator only |

The duration and BER are WPSD's reported values for the accepted calls.
Each accepted RF call returned to the idle scanner.

For M17, the physical comparisons included direct raw-frame replay,
WPSD re-encoded audio, independent reference Codec2 speech, a fresh clip
from the DM-32UV after a codeplug change, and four separate replays totaling
10.13 seconds of modem-reported transmit time. Lyra's offline frame decoder
verified the regenerated link setup CRC and 48 speech payloads byte for
byte. Codec2 decoded 1.92 seconds of non-silent PCM locally. The handheld
showed activity and played no voice. The physical RF symbols and the
handheld's audio decoder timing remain unmeasured. Those tests do not
establish successful M17 audio or distinguish RF acquisition from handset
audio routing.

<a id="standard-wpsd-host-image"></a>

## Standard MMDVMHost image

The `multimode-host` target drops the diagnostic arm, frame limit and
3.1-second timer while using the combined bench's RF polarity choices.
The TX path still checks the host lease and hardware edge deadlines and
returns to receive when the data stream ends. All six receive profiles
remain in the normal idle scanner.

- Application image size is 27,678 application bytes, `0x0000–0x6C1D`, and
  1,791 static SRAM bytes. Every Intel HEX record was checked, with 1,868
  bytes of space below the end of the verified stock application write
  range. The fuse-defined boundary remains unverified.
- All 21 native regression targets passed with ASan and UBSan. The test
  suite covers shared-buffer and protocol operation, mode and frame
  handling, UART recovery, TX clock transitions, RX guards, GPIO latch
  ordering and RF/host fault handling.
- Instruction-level AVR simulator probes exercised all six TX/RX mode
  transitions and observed the return to the PA-off R2 word. A separate
  YSF test stopped status polling while continuing to feed voice and
  observed the host watchdog commit PA-off before restoring RX.
- Local WPSD generated a correctly sequenced 256-packet M17 3200 voice
  stream. The simulator accepted it over the normal UART path without an
  arm. It reported one 10.855-second uninterrupted transmit interval,
  one TX latch, one RX latch and a PA-off R2 write on return to receive.
  This was simulated and provides no over-the-air audio evidence.

To run the native targets in a checkout:

```sh
cd firmware
ASAN_OPTIONS=detect_leaks=0 make $(awk -F: '/^[[:alnum:]-]*native:/{print $1}' Makefile)
```

LeakSanitizer was disabled in the LXC because process inspection was
restricted. The AddressSanitizer and UndefinedBehaviorSanitizer checks
remained enabled by the individual make targets.

See the [development log](development-log.txt) for the individual bench
runs, comparisons, simulated tests, measurements and observed failures.

### On-board host-image validation

- The WPSD GPIO autoreset wrapper identified AVR signature `0x1e950f`,
  wrote the host application and verified all 27,678 bytes against the
  HEX. The prior bench HEX and verified stock HR3.26 path were available
  for rollback. No fuse, lock-bit or bootloader write was attempted.
- With WPSD and gateways stopped, an exclusive UART test used normal
  protocol-1 frames to play the same 256-packet M17 voice stream.
  The physical modem reported a single 10.856-second TX interval and
  returned to idle. This hardware check used RF power byte zero. It
  validates transport duration and return to idle with output commanded
  off. M17 audio over RF remains unvalidated.
- An isolated instance of the installed WPSD binary opened the new
  image, saw all six mode capability bits (`0x9f`), and received six
  idle replies with ordinary transmit credits. The private bench arm
  command was rejected by the host image.
- The original WPSD configuration was backed up. Existing per-mode
  parameters, gateway addresses and the 240-second WPSD timeout were
  preserved. All six RF modes and their six network sections were
  enabled. Normal MMDVMHost, the WPSD watchdog and all six voice gateway
  services and timers restarted. MMDVMHost reported `DVMEGA HR3.27-MM
  MULTIMODE HOST` over protocol 1. A fresh six-mode on-air voice matrix
  for this image remains to be run.

### Post-flash WPSD observations

**Repeated M17 traffic.** The hotspot was linked to the
[M17-M17 reflector](https://m17.openquad.net/), module C. The WPSD log
recorded 183 network call starts attributed to N9PBD before the host
image was flashed, while the combined bench was still installed and
disarmed. It recorded 186 more on the host image and no matching RF
uplink events. The repeated pattern was about one brief burst every
0.8 seconds. This chronology points to incoming network traffic. The
operator disabled both M17 and M17 Network in WPSD, and the gateway
stopped. The traffic observation provided no M17 over-the-air audio
validation.

**Dashboard version display.** The main dashboard's Modem Type cell uses
`[WPSD] ModemFW` from `/etc/WPSD-release`, cached in the dashboard
session. On this Pi, the saved display value was `dvmpis`, while the
live MMDVMHost startup log identified protocol 1 and
`MMDVM_HS DVMEGA HR3.27-MM MULTIMODE HOST`. Separately, the Configuration
page uses `dvmpis` as the hardware profile identifier for the single-band
70 cm DV-Mega Raspberry Pi GPIO HAT. The saved display value and the
hardware profile were left in place.

### Stale TX dashboard badge and local fix

After the operator disabled M17, the WPSD dashboard continued to show
`TX: M17` alongside completed D-STAR and DMR network calls. A hard cache
reset and a private tab showed the same status. The last M17 network
start had no corresponding end in the saved log. The original
`radioinfo.php` walked all recent calls and marked any unfinished
network entry as transmitting, even after a host restart or mode
disable. The badge came from that log interpretation. It did not read
the modem's TX flag.

The current UTC day's MMDVMHost log was archived to a root-only backup
directory and cleared in place. MMDVMHost kept the same PID and remained
active. Before clearing, the log showed the WPSD binary had updated to
`20261129_WPSD`. No M17 RF audio validation followed that update.

The [local WPSD patch](evidence/wpsd-stale-tx.patch) filters unfinished
network calls before they enter the Last Heard list. A call must belong
to the current MMDVMHost process lifetime, have both its RF mode and
network enabled, and fit the configured host timeout if one is set.
Completed entries remain in the list and the patch does not alter the
raw log.

On the Pi, the archived unmatched M17 start reproduced the original
result and was suppressed by the fixed parser. The checks covered valid
live calls, older calls after restart, a stopped host, disabled RF and
network, timeout and completed history. PHP lint passed. The HTTP radio
status endpoint no longer showed M17 TX and rendered a D-STAR TX status
during the check. Installation backed up the original PHP file and
required no modem service restart. A WPSD update can replace this
local dashboard patch.

## Five-mode stable image

The stable host target builds from the standard six-mode host source and
uses the same RF profiles and normal MMDVMHost transmit controls for
D-STAR, DMR simplex, YSF/C4FM, P25 Phase 1 and NXDN4800. It omits the
M17 encoder, decoder and RF profile. MMDVM protocol 1 retains its status
layout and reports zero M17 capabilities and credits. A configuration
packet that lists M17 alongside the supported modes still enables the
supported modes when its requested initial mode is idle or supported.
Explicit mode 7 requests and M17 transmit frames are rejected.

- Native ASan/UBSan integration exercised host transmission, backpressure
  and return to idle, all five scan slots, timer rollover, NXDN receive
  framing and rejection of M17 mode requests and frames.
- The compiled AVR image reported protocol 1 and capability byte
  `0x1F` in simavr. It rejected M17 link setup, stream, packet and
  end-of-transmission commands without a TX latch. For each retained
  mode, including both YSF deviation profiles, simulated TX/RX wrote
  the same ADF7021 register sequence as the six-mode host image and
  ended with PA off. Simulated register writes do not measure RF output.
- Valid Intel HEX records cover `0x0000–0x65D1` with 26,066 application
  bytes. This is 3,480 bytes inside the verified stock application
  limit. Static SRAM usage is 1,791 bytes. Both six-mode HEX files
  still rebuild byte for byte.

The physical results above came from the named bench or six-mode host
builds. This exact five-mode HEX has yet to be flashed or tested over the
air. WPSD was used in the hardware tests. Pi-Star and Pi-Star OS with
Pi-Star MCP are intended MMDVMHost environments and are pending hardware
validation. [Verified stock recovery](recovery.md)
