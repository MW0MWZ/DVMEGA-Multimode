# Voice headers, mode profiles and playback evidence

This record describes the frames observed in the bench captures and the
sequences used for downlink playback. UART lengths include the three-byte
MMDVM protocol-1 envelope, `E0 length command`, plus any mode-specific
tag. The logs for several tests preserved decoded fields and frame
counts after the temporary voice captures were deleted. These summaries
preserve that evidence. The retained YSF FICH codewords are included
as an appendix without voice payloads.

## Framing at a glance

| Mode | Start | Voice | End |
|---|---|---|---|
| D-STAR DV | `0x10`, 44 UART bytes including the 41-byte CRC-checked header | `0x11`, 15 bytes including 12 bytes of voice and slow data | `0x13`, 3 bytes |
| DMR simplex slot 2 | Voice Link Control header inside a `0x1A` burst, 37 UART bytes | `0x1A` with six-burst voice superframes | Terminator with Link Control inside `0x1A` |
| YSF/C4FM | FICH FI header inside `0x20`, 124 UART bytes including the tag and 120-byte air frame | FICH FI communications in the same command | FICH FI terminator in the same command |
| P25 Phase 1 | HDU, DUID `0x0`, `0x30`, 103 UART bytes | LDU1 `0x5` and LDU2 `0xA`, `0x31`, 220 bytes | TDU, DUID `0x3`, `0x31`, 22 bytes in the successful replay |
| NXDN4800 | Link-control information in the `0x40` data path. The physical uplinks used late entry. | `0x40`, fixed 48-byte air frame plus tag and envelope | Captured NXDN release reused in the 25-frame replay |
| M17 | Link setup, `0x45`, sync `55 F7`; 52 UART bytes with tag and air frame | `0x46`, sync `FF 5D`; 52 bytes | `0x49` indication on RX. Replays used a framed transmit EOT with `55 5D` sync. |

The [serial dispatcher](../firmware/modem.cpp) and the per-mode source
files are the implementation references.

## D-STAR DV

- The first dedicated stock-profile bench remained responsive to the
  host and captured no complete DV call. Stock disassembly showed that
  D-STAR reads the RX bit directly. The DMR-specific complement had
  been applied unnecessarily in the D-STAR bench. Removing it fixed
  header and stream acquisition.
- On the corrected direct UART run, the physical board delivered
  **one `0x10` header (44 bytes), 181 `0x11` data frames (15 bytes each),
  and one `0x13` EOT (3 bytes)**. The modem's D-STAR receiver ran its
  header CRC check. We replayed the header, the first 100 voice frames
  and EOT at normal power. The modem reported 2.525 seconds TX active,
  then idle and zero credits. The operator heard clear voice.
- The AVR simulator checked the D-STAR header interleaver against all
  660 original table positions. A separate simulated pin-to-pin
  comparison recovered the CRC-checked header, 24 data frames and EOT,
  byte for byte. That run validates digital framing in the model.
- On the combined scanning bench, the direct DV memory delivered
  voice data to the Pi. WPSD reconstructed and logged a non-repeater
  header and did not accept it as a routed call. The retest used
  438.800 MHz, zero offset, `URCALL=CQCQCQ`, the hotspot callsign
  with module `B` in RPT1, and the same callsign with module `G`
  in RPT2. WPSD accepted it in late entry and logged **8.6 seconds,
  1.0% BER**, followed by a return to scanning.
- After the host image installation, the dashboard showed a completed
  D-STAR INFO network entry to CQCQCQ of 7.1 seconds and 0% network
  loss. That entry records the WPSD network side. Handheld audio
  was confirmed on the dedicated bench above.

[D-STAR receive](../firmware/DStarRX.cpp) · [D-STAR transmit](../firmware/DStarTX.cpp)

## DMR simplex

- A stock-derived receive-only profile initially delivered no call
  even after the handheld frequency was corrected to 438.800 MHz.
  The stock disassembly showed the board-specific RX bit complement
  in its DMR path. The revised diagnostic produced a real slot 2
  voice header and end, with **1.8 seconds and 0.1% BER**. Color code
  was 1.
- The operator's test capture contained **three Voice LC headers,
  60 voice bursts and a Terminator with LC**. The first bounded
  sequence sent one header, one six-burst voice superframe and the
  terminator. The radio opened with uncertain speech. The longer
  candidate sent three headers, 24 voice bursts and the terminator.
- The original TG 4000 sample did not prove handheld audio on stock.
  A complete **BrandMeister TG 91, slot 2** call from stock WPSD
  became the control. Its archived playback sequence used three
  headers, 24 voice bursts and one terminator. The control's header
  and terminator data sync was `D5D7F77FD757`, and the voice sync
  `7F7D5DD57DFD` appeared at the start of each of the four superframes.
  The operator heard clear voice on repeated custom replays.
- Live WPSD sent 40 frames on the dedicated DMR bench and the
  operator heard clear audio. The 28-frame TG 91 control also gave
  clear voice on the combined build. Automatic uplink scanning
  logged DMR late entry and **10.6 seconds, 0.4% BER**.

[DMR RX](../firmware/DMRDMORX.cpp) · [DMR TX](../firmware/DMRDMOTX.cpp)

## YSF/C4FM profiles and FICH

We used the FICH CRC to identify the profile from frame bytes, since
the handset labels and WPSD's RF band setting convey different fields.
The 25-byte FICH follows the five-byte YSF sync. The FICH records carry
frame kind, data type, deviation and DG-ID. They contain no speech
from the frame's voice channels.

| Test setting or run | What was observed |
|---|---|
| Wide receiver profile with the handheld in Narrow | Two uplinks yielded zero YSF frames. WPSD status polling continued. |
| Handheld VW / Voice Wide attempt | Dedicated attempted capture yielded zero YSF UART frames across 395 status replies. No CRC-valid VW FICH was captured and VW interoperability remains unverified. |
| Handheld Wide, before FICH inspection | 58 captured modem frames in the replay window. Two RF logs to DG-ID 00 measured 5.8 s at 0.6% BER and 5.5 s at 1.0% BER. A 20-frame excerpt triggered handset activity. |
| Wide with the handheld testing WV and DN labels | The instrumented capture contained 49 modem frames. All six retained FICH samples decoded as Wide V/D-1, DG-ID 00, with one header and five communications records. The replay gave audible voice. These samples give no separate Wide DN result. |
| Explicit Wide V/D-1 | 64 modem frames. All six retained FICH samples matched the preceding Wide V/D-1 capture. The 20-frame replay contained the header, voice and terminator. The operator heard audio. |
| Narrow DN / V/D-2 with WPSD LowDeviation enabled, first TX polarity | 57 RF modem frames, 0.6% BER. The captured uplink and WPSD's UART downlink both decoded as Narrow DN, DG-ID 00. The 20-frame replay produced no visible activity on the TinySA or handheld. |
| Narrow DN with corrected TX polarity | 41 RF modem frames, 0.6% BER. The repeated 20-frame replay retained the same CRC-valid Narrow DN FICH and the operator heard clear voice. The fix cleared transceiver R2 TX inversion and retained the host TXInvert in the AVR interrupt handler. |
| Combined-bench Wide V/D-1 | Automatic acquisition by late entry, 6.8 seconds and 0.6% BER. |

The [complete retained FICH sample table](evidence/ysf-fich.tsv) contains
36 records, including the physical uplink control fields and the
corresponding WPSD-to-modem UART fields where captured. The loopback logs
recorded an appended terminator in the 20-frame excerpts. The six-sample
FICH slices ended before the terminator. Narrow V/D-1, a separate Wide
DN decode and full-rate data remain outside the confirmed results.

[YSF RX](../firmware/YSFRX.cpp) · [YSF TX](../firmware/YSFTX.cpp)

## P25 Phase 1

- With NAC `0x293`, the receive diagnostic logged an actual header,
  voice and end. The first direct replay capture contained **six voice
  LDUs**. It lacked a usable HDU or terminator and yielded no handheld
  decode.
- An isolated WPSD loopback on TG 91 first sent only the HDU before
  the modem completed its short burst. After correcting credit
  accounting and allowing 560 bytes of the shared FIFO for P25, the
  UART wrote a complete sequence. It started with one 103-byte HDU
  (DUID 0), followed with four LDU1/LDU2 pairs (DUIDs 5 and 10, 220
  bytes each) and ended with one 22-byte TDU (DUID 3).
- The first complete UART sequence produced no visible TinySA
  response. With the corrected physical TX polarity, the same
  10-frame framing produced about one second of audible P25 voice.
  The excerpt carried 1.44 seconds of LDUs. The modem returned idle.
- In all-mode scanning, the first P25 attempts reached WPSD's UART
  as LDU1/LDU2 frames with NAC `0x293` but produced no accepted call.
  An offline A/B replay isolated WPSD's ID lookup filter, and
  `OverrideUIDCheck=1` let WPSD accept the next physical call.
  The successful all-mode call lasted **9.9 seconds at 2.8% BER**.

[P25 RX](../firmware/P25RX.cpp) · [P25 TX](../firmware/P25TX.cpp)

## NXDN4800

- The first isolated RAN 1 uplink produced late entry followed by a
  lost indication, at 3.3 seconds and 4.0% BER. The later RAN 1,
  TG 1 bench logged late entry and an orderly transmit end, at
  **7.1 seconds and 3.0% BER**. Those captures did not establish
  initial RF header acquisition.
- The successful isolated replay sent **25 NXDN modem frames**, using
  a bounded excerpt and the captured release terminator at normal
  configured RF power. WPSD logged a 2.0-second network call, the
  AVR reported inactive afterward, and the operator confirmed
  handheld reception.
- The combined bench returned from a live NXDN late entry to scan
  after **8.2 seconds at 2.2% BER**.

[NXDN RX](../firmware/NXDNRX.cpp) · [NXDN TX](../firmware/NXDNTX.cpp)

## M17

- The first receive-only proof at CAN 0 logged voice to ALL and
  an orderly end at 2.3 seconds and 1.1% BER. The dedicated receive
  and transmit bench later logged **5.4 seconds and 0.7% BER**.
  WPSD generated **one link setup, 49 stream frames and one end
  frame** for the local network loopback. The handset saw activity
  and gave no voice.
- Direct UART capture obtained the handheld's **link setup,
  48 stream frames and end indication**. The replay bypassed
  network regeneration and used repeated `55 5D` for EOT.
  The modem logged a 2.602-second TX interval. The handheld saw
  activity and gave no voice. In simavr the expected preamble,
  link setup, stream and EOT matched all 24,984 emitted bits.
- The independently encoded reference used CAN 0, destination ALL
  and Codec2 3200. The local Lyra decoder verified the link-setup
  CRC and 48 payloads byte for byte. The combined-bench simulation
  matched all 24,408 bits at its modeled TX data pin after DMR.
  On the physical combined bench the handset still reported
  activity only. A fresh codeplug-change capture yielded
  **176 voice frames**, of which 48 were replayed as a clean
  1.92-second speech clip. The reception observation stayed silent.
- A short repeat gave roughly 0.2 seconds of handheld RX
  indication. A four-burst test reselected M17 between bursts
  after an initial re-arm rejection. It gave four handheld RX
  indications and no audio with 10.13 seconds of total modem TX.
- All-mode WPSD reception succeeded at **11.3 seconds, 0.9% BER**.
  On the standard host image the continuous M17 digital transport
  ran for 10.855 seconds in simulation and 10.856 seconds on the
  real AVR with RF power commanded off.
- The operator subsequently **confirmed M17 downlink voice** on
  the DVMEGA running the standard MMDVMHost release image as part of
  the six-mode live voice checks. [On-air voice validation](test-methods.md#on-air-voice-validation)
- The operator later clarified that the silent handheld receptions were
  caused by a bug in the DM-32UV firmware, fixed by Lyra in her
  [multimode firmware](https://github.com/donttellmeimcute/DM32-nxdn-p25).
  The earlier silent bench observations are retained for the development record.

[M17 RX](../firmware/M17RX.cpp) · [M17 TX](../firmware/M17TX.cpp)
