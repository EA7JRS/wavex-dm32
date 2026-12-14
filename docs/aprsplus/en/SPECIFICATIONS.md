# WAVE-X+ 2.0.0 for the Baofeng DM-32: specifications

*Firmware WAVE-X+ 2.0.0 (WaveX 1.5 + APRS+) (branch `aprs-plus` of [EA7JRS/wavex-dm32](https://github.com/EA7JRS/wavex-dm32)). Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later. The WaveX base is by uv32-wavex, GPL-3.0.*

[Español](../es/ESPECIFICACIONES.md) · [Functions](FUNCTIONS.md) · [User manual](USER_MANUAL.md) · [Index](../README.md)

> **Status.** Everything in this document is built and checked on the PC (unit tests and the simulator, `make test`). Most of it has **not yet been tried on a radio or on the air**. Where a figure was measured, it says how.

---

## 1. The radio

| Item | Value |
|---|---|
| Radio | Baofeng DM-32 (DM-32UV), DMR Tier I/II handheld |
| Approvals | FCC 2AJGM-DM32UV; EU type examination B2507035 (RED) |
| CPU | C-SKY CK803S, 168 MHz (DSP and FPU instructions checked at start, Settings > About) |
| RF transceiver | FD6818 (receiver and FM modem; SSB and AM by its baseband output) |
| DMR baseband | HR C7000 (DMR modem, AMBE+2 vocoder) |
| Display | 240 × 320 TFT, RGB565, no frame buffer |
| GPS | ATGM336H GNSS module on the board (GPS, GLONASS, BeiDou, Galileo; QZSS and NavIC as "other"), NMEA 0183 |
| Programming cable | UART0, 115200 8N1 (K1 plug) |
| Program flash | 0xDC000 = 901 120 bytes for the firmware |
| Firmware size | 806 148 bytes (`firmware/wavexplus-dm32-2.0.0.bin`), about 95 KB free (WaveX 1.5 alone: about 690 KB) |
| RAM for the stack | 14 680 bytes free; deepest call chain plus deepest interrupt 3 968 bytes; margin 10 712 bytes (`tools/stack_depth.sh`) |

## 2. Frequencies and power

### 2.1 Receive

| Range | Modes |
|---|---|
| 16 MHz – 740 MHz | FM (wide 25 kHz / narrow 12.5 kHz), digital modes on VHF/UHF |
| up to 1300 MHz | with Settings > Scan & more > *Wide receive* on (experimental) |
| 108 – 136 MHz | AM only (air band, VOR) |
| SSB | USB (labelled LSB below 10 MHz as the usual side; it is not a sideband filter), receive only, 10 Hz / 100 Hz / 1 kHz step |

### 2.2 Transmit

| Rule | Value |
|---|---|
| Hardware limits applied | 136 – 174 MHz and 400 – 470 MHz, also with the radio unlocked (the PA reaches 480 MHz; never tested above 470) |
| Amateur bands of your IARU region | Region 1: 144 – 146 and 430 – 440 MHz. Region 2: 144 – 148, 222 – 225 and 420 – 450 MHz. Region 3: 144 – 148 and 430 – 440 MHz. Outside them: "Not amateur in Region n", with the region's bands on a second line. With the region unknown, the US ranges as before |
| IARU band plan (2 m, 70 cm) | each transmission must fit its segment: Region 1 by the VHF Handbook 10.03 (February 2026), Region 2 by its 2016 plan, Region 3 by R3-004 rev. 2 (2019). PTT outside the segment is blocked, with the reason ("Band plan: …") |
| Power | Low about 1 W, Mid about 5 W, High 5 W to start (as rated in both approvals); Settings > Channel > High power > Full brings back the PA's top (about 8 W UHF, 9 W VHF), as WaveX 1.5 starts |
| Duty cycle | what the radio sends by itself (APRS beacons, digipeating, frames from the PC, CW beacon, fox, ARTS, hotspot) waits while the last 6 minutes hold 3 minutes on the air (the grant's 50 %); PTT and emergencies (EAI) are never held back |
| Never transmitted | 406.0 – 406.1 MHz (distress beacons); marine VHF 156.000 – 162.025 MHz (not a type-approved marine radio); PMR446 446.0 – 446.2 MHz |
| Refusal messages | each refused PTT names its cause: hardware range (below 136, 174 – 400, above 470 MHz), 406 MHz, marine VHF, PMR446, region and its bands, listen-only install, receive-only channel, band plan, synthesizer not locked (`rf_tx_why()` in `src/rf.c`; table in the User manual, 17). The same checks on RF sections A (FD6818) and B (FD6818B), on the transmit frequency |
| Transmit timer | Settings > Channel > TX limit: Off, 30 s, 1, 2, 3, 5 min |

## 3. Modes

| Mode | Receive | Transmit | Notes |
|---|---|---|---|
| FM | yes | yes | CTCSS (50 tones) and DCS (104 codes, normal and inverted), separate RX and TX tones |
| AM | yes | no | air band and VFO |
| SSB | yes (USB) | no | FD6818 baseband; filter 1.7 / 2.5 / 3.0 kHz (Settings > Channel > SSB filter) |
| CW (A1A) | yes (SSB, 700 Hz note, Morse decoder) | yes, experimental | carrier keyed, 5 ms raised-cosine edges, semi break-in 0.8 s; band plan CW segments only |
| DMR Tier II | yes | yes | color code 0-15, TS 1/2, group and private calls, talker alias, texts (1.5's Text format: Standard, ETSI or Motorola TMS; TMS with 16 preamble CSBKs here), replies to checks and call alerts, GPS Info / LRRP, roaming, DMR+ reflectors |
| P25 phase 1 | yes | yes | integrate-and-dump C4FM, soft-decision Golay (Chase), trunking follow |
| NXDN 4800 / 9600 | yes | yes | soft Viterbi, soft Golay on AMBE+2 (4800) |
| YSF (C4FM) | yes | yes | DN and VW; DG-ID RX filter; positions of Yaesu radios read; WIRES-X |
| M17 | yes | yes | Codec 2 3200; soft Viterbi, Chase on the LICH; the LSF frame read at the start; LSF META read (GNSS position, text) and GNSS sent with Share GPS |
| D-STAR | yes | yes | AMBE; the radio header read at the start (soft Viterbi); slow data: D-PRS, GPS-A / NMEA, D-RATS data; the lock rides over up to three missed superframe syncs |
| dPMR | no | no | taken out of this fork (not amateur), as GMRS, MURS and PMR446 |
| APRS 1200 bd AFSK | yes | yes | AX.25, FX.25, IL2P; three slicers |
| APRS 4800 bit/s FSK (EA7JRS) | yes | yes | AX.25, FX.25, IL2P; G3RUH scrambler; with the APRS LoRa+ trackers' FSK profile at 4.8 kbps, 1.2 kHz, BT 0.5; 420–450 MHz |
| POCSAG | yes | no | pager app |
| SAME (NOAA) | yes | no | weather alerts |
| SSTV | yes | no | Martin M1, Scottie S1, Robot 36, PD 120 |
| SSDV FSK | yes | no | 4800 bd ±1.2 kHz or 2400 bd, sync 2D D4, Reed-Solomon |
| Cospas-Sarsat 406 MHz | yes | no | first generation, 400 bit/s biphase-L |
| Marine DSC | yes | no | ITU-R M.493, VHF channel 70, 1200 bd FSK |
| AIS | from the cable only | no | `!AIVDM` / `!AIVDO` from an external AIS receiver; the radio cannot hear AIS (GMSK 9600 needs a ±10 kHz flat discriminator, the FD6818 gives 8 kHz voice audio) |
| MCW (CW as a 700 Hz tone on FM) | yes (decoder) | yes | CW beacon, fox, ARTS identification |

## 4. Measured performance (on the PC)

| Test | Result |
|---|---|
| APRS, WA8LMF TNC Test CD at 8 kHz (`make tnccd`) | track 1: 976 frames; track 2 (de-emphasis): 935; track 3: 100; track 4: 100 (949, 918, 100, 90 without putting bits right; Dire Wolf 1.8 on the same files: 978, 927, 100, 99) |
| APRS AX.25 in noise (`tests/aprs_test.c`) | of 40 at noise 0.5 / 0.6: 37 / 25 (27 / 11 without putting bits right) |
| P25 voice played (`tests/p25_air_test.c`) | C/N 9 dB: 79 → 96 %; 8 dB: 57 → 87 %; 6 dB: 38 → 75 % (integrate and dump) |
| M17 at C/N 3 dB (`tests/dig_air_test.c`) | 67 % → 74-80 % of frames |
| NXDN 96 at 6 dB | 73 % → 90 % |
| YSF frames with FICH right at 5 dB | 70 % → 89 % |
| DSC (`tests/dsc_test.c`) | every call heard up to a noise σ of 0.15; 4/10 at 0.2; nothing false in 40 s of noise |
| 406 MHz (`tests/b406_test.c`) | 37 of 40 bursts at C/N 10 dB with the beacon clock 1 % off |
| D-STAR voice frames right (`tests/dstar_air_test.c`) | C/N 7 dB: 63 % → 99 %; 5 dB: 36 % → 79 % (the lock no longer lost with one missed sync); clean: 98.6 % → 100 % (the radio header read at the start); noise alone: nothing |
| M17 from the start (`tests/m17_loop.c`, `tests/dig_air_test.c`) | the LSF frame read at the start: every voice frame plays (142 → 164 Codec 2 frames); C/N 5 dB 97.0 → 98.5 %, 8 dB 97.0 → 99.7 % |
| M17 META (`tests/m17meta_test.c`, `tests/m17_loop.c`) | 21 checks: GNSS and text as OpenRTX makes them read right; ours read back; over the LICH |
| D-STAR slow data (`tests/dvdata_test.c`) | 545 bytes, every byte value, out the same; about 700 bit/s net |
| NMEA (`tests/gps_test.c`, `tests/nmea_gen_test.c`, `tests/nmeaout_test.sh`) | 47 + 14 + 8 checks: RMC mode, GGA quality, GNS, ZDA, NavIC; sentences against checksums worked out apart |
| AIS (`tests/ais_test.c`, `tests/aisin_test.sh`) | 25 + 6 checks: gpsd's examples of types 1, 5, 18, 24 decoded to the values it documents; 14, 19, 21 from a separate encoder; CPA; SART; the nearest eight ships kept |
| CAT (`tests/cat_test.c`) | 41 checks; the APRS LoRa+ Rotor box's Kenwood and rigctl engines in a loop: 17/17 and 15/15 |

## 5. The programming cable

Settings > Scan & more > **Cable** chooses what the cable does. All modes run at 115200 8N1.

| Cable | What it is |
|---|---|
| PC link | WaveX's PC pages (channels, settings, firmware, screen, APRS, SSTV, pager) |
| Hotspot | MMDVM modem for MMDVMHost / Pi-Star (DMR simplex, TS2) |
| KISS TNC | KISS for APRS and packet programs (see 5.2) |
| CAT | Kenwood TS-2000 commands (see 5.3) |
| NMEA out | the GPS sentences (checked, talker GP optional) and the radio's own: waypoints, DSC calls, GO TO; in, AIS from a receiver (see 5.7, 5.8) |
| Network | PPP: the radio at 10.73.0.1, status page on port 80, rigctld on port 4532 (see 5.4), the debug log at `http://10.73.0.1/log` |
| Debug log | text lines of what the radio does; the last 2 KB kept in RAM |
| D-RATS | the cable as a D-STAR data port, as an ICOM radio's (see 5.5) |

### 5.1 PC link frame

`AB CD cmd len(2, LE) payload sum8(cmd .. payload)`; the answer has `cmd | 0x80`. PC-link frames are also taken in KISS and Debug log modes.

### 5.2 KISS TNC

| Item | Value |
|---|---|
| Frames | FEND `C0`, FESC `DB` (`DC` / `DD`) |
| Commands | 0 data, 1 TXDELAY, 2 P, 3 SlotTime, 5 FullDuplex |
| KISS port | 0: as APRS Setup's FEC; 1: AX.25; 2: FX.25 (16 check bytes); 3: IL2P |
| Frame length | 15 bytes (AX.25 S/U frames: SABM, UA, RR, DISC) up to the AX.25 maximum |
| Queue from the computer | 800 bytes, sent with p-persistence when the channel is clear |
| Where it works | Settings > Scan & more > **KISS on**: *APRS* (the APRS frequency, default) or *Channel* (where the radio is tuned: FM channel or VFO, on its TX frequency, within the band plan's data segments) |

### 5.3 CAT (Kenwood TS-2000, hamlib model 2014)

Commands end in `;`, answers too; lower case is taken; spaces and CR/LF are ignored. A command the radio does not have answers `?;`.

| Command | Set | Read answer | Meaning |
|---|---|---|---|
| `FA` | `FA00145500000;` | `FA00145500000;` | VFO A (11 digits, Hz) |
| `FB` | `FB00145850000;` | `FBnnnnnnnnnnn;` | VFO B: the transmit frequency when split |
| `FR` | `FR0;` / `FR1;` | `FR0;` | VFO received on (0 A, 1 B) |
| `FT` | `FT0;` / `FT1;` | `FT1;` | VFO transmitted on: split when it differs from FR |
| `IF` | – | 38 characters | status (see below) |
| `MD` | `MD4;` FM, `MD2;` USB, `MD5;` AM | `MD4;` | mode; `MD1;` (LSB) and others: `?;`; digital modes read as 9 |
| `TN` | `TN01;` … `TN41;` | `TN13;` | CTCSS tone to send, TS-2000 number (01 = 67.0 Hz … 41 = 250.3 Hz) |
| `TO` | `TO1;` / `TO0;` | `TO1;` | send the tone on / off |
| `CN` | `CN08;` | `CN08;` | CTCSS tone listened for |
| `CT` | `CT1;` / `CT0;` | `CT0;` | tone squelch on / off |
| `OS` | – | `OS0;` / `OS1;` / `OS2;` | shift: none, +, − |
| `OF` | – | `OF000600000;` | shift in Hz (9 digits) |
| `SM` | – | `SM00015;` | S-meter 0-30 |
| `SQ` | – | `SQ0nnn;` | squelch 0-255 |
| `TX` / `RX` | `TX;` / `RX;` | – | PTT (through every transmit check; refused: `?;`) |
| `ID` | – | `ID019;` | TS-2000 |
| `PS`, `AI`, `DA`, `SP`, `RM` | – | `PS1;`, `AI0;`, `DA0;`, `SP0;`, `RM10000;` | power on, no auto information, no data mode, no split by SP, meter |

`IF` answer, as hamlib and the Rotor box read it (positions from 0, counting `IF`):

| Position | Width | Content |
|---|---|---|
| 0 | 2 | `IF` |
| 2 | 11 | frequency received on, Hz |
| 13 | 15 | `0000+0000000000` (step, RIT/XIT, memory) |
| 28 | 1 | TX (1) or RX (0) |
| 29 | 1 | mode (as MD) |
| 30 | 1 | VFO received on (0 A, 1 B) |
| 31 | 1 | scan (0) |
| 32 | 1 | split (1) |
| 33 | 1 | tone: 0 off, 1 TONE, 2 CTCSS |
| 34 | 2 | tone number |
| 36 | 1 | shift: 0, 1 +, 2 − |
| 37 | 1 | `;` |

**Doppler.** Frequencies set by CAT or rigctld go to the VFO through `radio_cat_tune()`: only a change retunes and redraws; a change during a transmission waits for its end; the frequency is written to the settings 20 s after the last change, not at every step.

### 5.4 rigctld (port 4532, Cable = Network)

hamlib's network protocol, short and long command names. It shares the CAT's state (VFO A/B, split, tones).

| Short | Long | Meaning |
|---|---|---|
| `f` / `F hz` | `\get_freq` / `\set_freq` | frequency received on (while transmitting, `f` gives the TX frequency) |
| `i` / `I hz` | `\get_split_freq` / `\set_split_freq` | split transmit frequency (VFO B) |
| `s` / `S 1 VFOB` | `\get_split_vfo` / `\set_split_vfo` | split on/off |
| `v` / `V VFOA` | `\get_vfo` / `\set_vfo` | VFO received on |
| `m` / `M FM 0` | `\get_mode` / `\set_mode` | FM, USB, AM (also PKTFM, PKTUSB); LSB: `RPRT -1` |
| `x` / `X` | `\get_split_mode` / `\set_split_mode` | as `m` / `M` (one mode for both VFOs) |
| `c` / `C 670` | `\get_ctcss_tone` / `\set_ctcss_tone` | tone sent, 0.1 Hz (60.0 – 260.0 Hz); `C 0` off |
| `u` / `U TONE 1`, `U TSQL 1` | `\get_func` / `\set_func` | tone sent / tone squelch; `u ?` / `U ?` list `TONE TSQL` |
| `t` / `T 1` | `\get_ptt` / `\set_ptt` | PTT |
| `l STRENGTH` | `\get_level` | dB over S9; `l ?` lists `STRENGTH` |
| `\dump_state`, `\chk_vfo`, `\get_powerstat`, `q` | | as hamlib expects |

### 5.5 D-RATS

The cable is a D-STAR data port, 115200 8N1. On a D-STAR channel, bytes from the computer key up a transmission by themselves once the channel is clear (silence in the voice, the mic left out), travel in the slow data's type-3 blocks ahead of the GPS and the header, and the transmission ends 0.6 s after the last byte. Data blocks heard go to the computer. About 950 bit/s of raw slow data, about 700 bit/s with header and end.

### 5.6 Debug log

Text lines: tuning, transmit with its power, signals and their level, the caller, and once a second the decoder counts of the mode (frames, voice, error correction caught or refused, 4FSK syncs found and lost), APRS, pager, 406 MHz and SSTV. Written only as fast as the UART takes it.

### 5.7 NMEA out

The GPS module's own lines (NMEA 0183 4.10/4.11 from the ATGM336H) go out **only whole, with a right checksum and at most 82 characters** (IEC 61162-1); a line garbled on the module's UART is held back. Settings > Scan & more > **NMEA talker = GP** rewrites RMC, GGA, GLL, VTG and ZDA from `GN`/`GL`/`GB`/`GA` to `GP` (checksum again) for programs that only read `$GPRMC` / `$GPGGA`; GSA and GSV keep theirs.

Between the GPS's lines the radio writes its own, one every 200 ms at most:

| Sentence | When | Fields |
|---|---|---|
| `$GPWPL` | NMEA waypoints = GPWPL: each APRS station or object with a position (DSC ships, DMR / D-STAR / C4FM stations included) and each 406 MHz alert beacon with one, when heard with a new position; all again every 5 min and when the cable is set to NMEA out | `ddmm.mmmm,N,dddmm.mmmm,W,NAME` |
| `$PKWDWPL` | NMEA waypoints = Kenwood (as the TH-D74 / TM-D710 send them; layout as Dire Wolf's `waypoint.c`) | `hhmmss,V,lat,N,lon,W,speed kn,course,ddmmyy,altitude m,NAME,table+symbol` |
| `$CDDSC` | every DSC call heard, also its repeats | format, calling MMSI (10 digits), category, nature or 1st telecommand, communication or 2nd telecommand, position (quadrant ddmm dddmm), time hhmm, ship in distress and nature (relays), `R` / `B` / `S` |
| `$GPRMB` | with a GO TO destination and a GPS fix, every 2 s | `A,0.00,L,,NAME,lat,N,lon,W,range nm,bearing T,closing speed kn,A/V arrived,A` |

Names: up to 9 characters, `,` → `|`, `*` → `~`, other reserved characters → `_`. 406 MHz beacons are named `406` + six characters of the Hex ID; self-tests are not sent. The `$CDDSC` layout is the APRS LoRa+ app's (IEC 61162-1 not read): to be checked against a marine radio's output. A DSC call's working channel is not in the sentence.

### 5.8 AIS in (Cable = NMEA out)

What comes in on the cable in NMEA out is read too: `!AIVDM` / `!AIVDO` lines (checksum right, at most 82 characters; LF alone taken), messages in parts joined (one at a time, as receivers send them).

| Message | Read |
|---|---|
| 1, 2, 3 (class A position) | MMSI, navigational status, position, SOG, COG, heading |
| 18 (class B position), 19 (class B extended) | position, SOG, COG, heading; 19 also name and ship type |
| 5 (static and voyage), 24 (class B static) | name, call sign, ship type |
| 21 (aid to navigation) | name, type, position |
| 14 (safety text) | the text ("SART ACTIVE", "MOB TEST") |

Ships go to the APRS list by MMSI, the name as the comment, kind "AIS". At most 8 ships, the nearest (a busy harbour does not push the APRS stations out); an active AIS-SART always gets in. Alerts: an active AIS-SART (MMSI 970), MOB (972) or EPIRB-AIS (974) — navigational status 14, or not 15 — opens the alert window in red; with Settings > Scan & more > **AIS alarm** = CPA 0.5 / 1 / 2 nm, a ship whose closest point of approach comes under it within 20 minutes (from your GPS course and speed) opens it in orange. AIS ships are not sent back out as waypoints (the plotter has them). The line and the multi-part payload use the KISS input's memory (KISS is off in this mode).

## 6. Formats and protocols

| Function | Standard / source |
|---|---|
| APRS | APRS 1.0.1 / 1.1 / 1.2; tocall `APZWVX` (experimental block); Mic-E, objects, items, messages with ack, telemetry, weather |
| FX.25 | Stensat FX.25 (RS 16 / 32 / 64) |
| IL2P | IL2P 0.6 |
| DSC | ITU-R M.493: 10-bit symbols (7 information bits LSB first + count of zeros), DX/RX time diversity, formats 102/112/114/116/120/123, categories 100/108/110/112, ECC = XOR of symbols |
| Marine channels | ITU-R RR Appendix 18: ship TX 156.000 + 0.05 n (ch 1-28), 156.025 + 0.05 (n − 60) (ch 60-88); duplex heard at +4.6 MHz |
| 406 MHz | C/S T.001 first generation: BCH-1 (21 bits) and BCH-2 (12 bits) checked, two doubtful bits fixed in each |
| SSDV | UKHAS SSDV, 256-byte packets, Reed-Solomon (as the APRS LoRa+ tracker sends it) |
| SAME | NWS SAME headers |
| D-PRS | ICOM GPS-A and NMEA in the slow data |
| DMR GPS | ETSI GPS Info (embedded signalling) and LRRP; Motorola TMS (UDP 4007) |
| C4FM GPS | Yaesu's position inside the voice (as YSFGateway reads it, a Mic-E position) |
| Reflectors | ircDDBGateway / DStarGateway, M17Gateway, P25Gateway, NXDNGateway, YSFGateway / DGIdGateway, DMRGateway (DMR+: 4001-4999, status 5000, unlink 4000, `PCRewrite` prefix) |
| CAT | Kenwood TS-2000 PC control; hamlib rigctld protocol 0 |
| NMEA | NMEA 0183 4.11 (reading: RMC mode indicator, GGA quality, GNS, ZDA, system IDs 1-6); out: WPL, Kenwood PKWDWPL, DSC, RMB |
| AIS | ITU-R M.1371-5 messages 1-3, 5, 14, 18, 19, 21, 24 in `!AIVDM` / `!AIVDO` (IEC 61162-1); bit layout as gpsd's AIVDM documentation |
| KISS | KISS (Chepponis / Karn) |

## 7. Memory map of the APRS+ settings

Settings rows (91 rows, `NSET <= 91`) are kept in `saved` as WaveX 1.5 keeps them (its CPS and Channel Manager read them the same): row *i* < 19 in `saved.v[i]`; 19-27 in `x[32+i]`; 28-39 in `x[160+i]`; 40-64 in `x[165+i]`; from 65 in `x[86+i]`. 1.5's rows go up to Text format (`x[168]`); the fork's come after. Other bytes:

| Bytes | Content |
|---|---|
| `x[41..44]`, `x[46..50]` | WaveX 1.5's packed bits: CW beacon, fox and ARTS (41-42), the date last known (43-44), the trim's tenths (50)... |
| `x[45]` | Tone finder: DCS read upside down |
| `x[101]` | cable mode |
| `x[164]` | High power (1.5's row: 0 Full, 1 5 W; the fork starts at 5 W) |
| `x[168]` | Text format (1.5: Standard, ETSI, Motorola) |
| `x[169]` | SSB step |
| `x[170]` | (was HF/6m preamp; kept, unused) |
| `x[171]` | DG-ID RX |
| `x[172]` | KISS on |
| `x[173]` | NMEA talker |
| `x[174]` | NMEA waypoints |
| `x[175]` | AIS alarm |
| `x[176]` | (About's row: never written) |
| `x[177]` | bit 0: Marine DSC's Auto channel; bits 4-7: the DMR+ gateway prefix |
| `x[178..187]` | WaveX 1.5: the SAME county codes (four of 20 bits) |
| flash `FLASH_XPLUS` / `FLASH_XPLUS2` (0xFBC000 / 0xFBD000) | the fork's own record (`src/xplus.c`), "LPS3" + count, 48 bytes, two sectors used in turn, the newest good one read (the 16-byte "LPS2" record and the one-sector "PLUS" record from before are taken over): the two MMSIs (LE u32, bytes 0-7), the custom APRS frequency (12-15), Settings rows 91-94 (bytes 8-11): SSB filter, AM filter, FM narrow, RX DSP; rows 95-102 (bytes 16-23): Dual hold, Dual TX, Msg window, Beep level; bytes 24-47: the other side's own Settings rows (mode, squelch, step, SSB step, width, offset, ARS, TX / RX CTCSS and DCS, colour code, slot, talk group, power), its typed offset and talk group, and 0xB2 once set. A swap of sides is saved 3 s after the last one (one write for a run of swaps) |
| flash `FLASH_INBOX` / `FLASH_INBOX2` (0xFBE000 / 0xFBF000) | MESSAGES > Inbox kept over power-off (`src/inbox.c`): "INX1", count, the 16 entries (kind, date and time, read or not, from, text), FNV-1a sum; two sectors used in turn, written a minute after a change and at power-off |
| crash log `stack_low` | the least stack ever left over under 256 bytes (0xFFFF none), kept over a restart (`main.c` stack_watch) |
| flash `FLASH_APRS` | the APRS record: 1.5's layout, `eai` in its spare byte and `eai_code` after the group (a 1.5 record is taken over) |

## 8. Building and testing

```
export PATH=$HOME/tc/csky-elf/bin:$PATH
make -j2              # build/wavex-dm32.bin
make sim              # build/sim, the radio on the PC
sh wasm/build.sh      # the simulator for the web page
make test             # every test (about 15 minutes)
python3 tools/make_flasher.py "WAVE-X+ 2.0.0"   # the web installer
```

`tests/` holds one test per function (e.g. `cat_test.c`, `dsc_test.c`, `b406_test.c`, `dvdata_test.c`, `aprs_core_test.c`, `tnc_cd_test.c`). `tools/stack_depth.sh` adds up the deepest call chain from GCC's call graphs.

---

[![PayPal](https://img.shields.io/badge/PayPal-donate-00457C?logo=paypal&logoColor=white)](https://paypal.me/ea7jrs) APRS+ is free; a donation to EA7JRS helps with test radios.
