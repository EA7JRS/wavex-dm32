# WAVE-X+ 2.0.0 for the Baofeng DM-32: functions in detail

*Firmware WAVE-X+ 2.0.0 (WaveX 1.5 + APRS+). Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

[Español](../es/FUNCIONES.md) · [Specifications](SPECIFICATIONS.md) · [User manual](USER_MANUAL.md) · [Index](../README.md)

This document lists what APRS+ adds to WaveX (now on 1.5), function by function: what it does, where it is, how it works inside and which source file holds it. The base functions of WaveX (channels, zones, the VFO, DMR calls, the Call and Text apps...) are in WaveX's own [guide](../../GUIDE.md) and [features](../../FEATURES.md).

Each function says whether it is **in WaveX 1.5** (it began here and WaveX took it, in its own way), was **sent to WaveX** as a pull request still open, or stays **in this fork** only.

---

## 1. APRS

### 1.1 The APRS app (WaveX 1.3, rebuilt from APRS LoRa+)

Stations heard (16 kept) with distance and bearing, your own beacons, messages, map and Setup. Transmits on APRS setup (`9`) > **AFSK 1200** (144.390, 144.800, 145.175, 144.575, 144.640, 144.930, 145.570, 145.525, 145.825 ISS, 144.660 Japan, 144.620 South Korea, or **Custom**: any frequency of 144-148 MHz typed in kHz, such as India's 144.630; the row then shows it) with the path of **APRS path** (WIDE1,2 / WIDE2-1 / WIDE2-2 / WIDE1-1 / none; 145.825 always goes with `ARISS,WIDE2-1`).

- Decoding: Mic-E, compressed and plain positions, objects, items, messages with ack, status, telemetry, weather; FX.25 and IL2P besides plain AX.25.
- Demodulator: three slicers in parallel (flat; each tone against its own level, as Dire Wolf; the audio high-passed at 1 kHz, the idea of RadioFoundry's second path). On the WA8LMF CD track 2 (de-emphasis), 520 frames before, 918 now. `src/afsk.c`, `src/ax25.c`, `src/fx25.c`, `src/il2p.c`.
- Setup: beacon on/off, smart beaconing profile, format (plain / compressed / Mic-E), FEC (AX.25, FX.25, IL2P), symbol picked from a grid, emergency (Mic-E Emergency every minute, OK twice).
- Map with the stations and the 406 MHz beacons heard (the coastline was taken out of this fork for flash).
- Messages stored in flash, quick texts (P1/P2), delete, recipient chosen from stations that take messages.

### 1.2 Group watch, GM and EAI — in WaveX 1.5 (EAI by message: this fork only)

Up to five callsigns watched as **IN** or **OUT** of range by their APRS beacons (as the APRS LoRa+ tracker's group monitor). An alert when one changes; an optional `ping` (answered `pong, 73!`). The **Group page** (`5` in the APRS list): each member with distance, bearing and age; `#` radar; `*` ping one, `0` ping all; GO TO; a quick text to all in range.

**EAI** (Emergency Automatic Information): `EAI <code>` in a message from a group member starts your emergency remotely; while it is on, the radio sends beeps or opens the microphone on the channel, besides APRS beacons; **man down** after a set number of minutes without a key press. Emergencies are never held back by the duty cycle or the band plan.

### 1.3 APRS QSY — in WaveX 1.5

A station or an object announcing its voice frequency (`146.940MHz T100 -060 R25k`, or an object named `146.94-R`) shows it on its card; `0` tunes the VFO there with offset and tones, as the APRS LoRa+ tracker does.

### 1.4 Time from APRS

With no GPS time, the clock is set from the UTC time stamps of two APRS stations that agree.

### 1.5 Positions from the digital modes

| Source | Shown as |
|---|---|
| DMR GPS Info (embedded) and LRRP | station heard by DMR, callsign from the DMR ID list, talker alias or ID |
| D-STAR D-PRS (GPS-A) or NMEA in the slow data | station heard by D-STAR (`src/dprs.c`) |
| Yaesu C4FM radios with GPS (FT-2D, FT-3D, FT5D, FTM-400, FTM-300, FT-991A…) | station heard by C4FM with the radio's model |
| Marine DSC with position | a ship (its MMSI) |
| M17 radios with GNSS in their LSF META (OpenRTX: MD-UV380, Module17...) | station heard by M17: a house, car or person by its station type, course, speed, altitude and its META text |

All of them get distance, bearing, GO TO and count for the group watch. With Settings > DMR & digital > **Share GPS** on, your own position goes as GPS Info in your DMR calls (every fourth superframe, never with privacy on) and as D-PRS in your D-STAR transmissions (tocall `APZWVX`, path `DSTAR*`), and as GNSS META in your M17 transmissions' LSF (as OpenRTX sends it).

### 1.6 Alert window — in this fork

As the APRS LoRa+ app, plotter and Display: an APRS station in emergency, a 406 MHz distress beacon or a DSC distress/urgency call (or a call for your MMSI) opens a window over any screen: who, distance and direction, position, time. OK: GO TO; `*`: its card; Back: close. The chime again every 10 s for a minute; the same one closed stays quiet for 10 minutes; several wait in turn ("1 of 2"). `src/alert.inc`.

### 1.7 List by the last heard, the heard notice and the standard symbols — in this fork

`src/aprs.c` `st_get`: a station heard again moves to the top (`aprs_ui_moved` keeps the row picked and the open card on their station); `aprs_heard_last` gives the last one heard (positions, objects, status; not messages) and whether it is new. `src/aprs_ui.inc` `aprs_heard_banner`: the notice with the APRS app closed (APRS setup > Heard: Settings row 101, xplus byte 22). Symbols: `tools/gen_aprs_syms.py` turns the aprs.fi 24 x 24 PNGs (`tools/aprs-symbols`, github.com/hessu/aprs-symbols at f2286a9, OH7LZB; per-symbol sources in its COPYRIGHT.md, two of them CC BY-SA 2.0: /= and \\L) into `src/aprs_syms.h`: 192 pictures, each with 16 colours and alpha, 4 bits a pixel (about 64 KB); the overlay character is a third table blended over the alternate symbol. Names from the APRS symbol index (github.com/hessu/aprs-symbol-index, CC BY-SA 4.0) in `src/aprs_symnames.h`. Left out: /M, /Z, \\K (brand logos) and codes the index has no symbol for.

### 1.8 A station's last packet, the list filter and the aprs.world guides — in this fork

As the APRS LoRa+ app's station card and lists. `src/aprs.c` `raw_keep` / `aprs_raw_of`: the last frame of the last 6 stations as TNC2 text (110 characters each); `src/aprs_ui.inc` `aprs_pkt_draw` (card, `2`): LAST PACKET, DECODED (type and mode, symbol name and code, SSID meaning, radio) and HOW IT GOT HERE (the sender, each `*` station of the path with the WIDEn alias after it, the last one = who you heard). The list filter (`3`): all, moving (speed > 0), weather (ST_WX), digipeaters and iGates (`#`, `&`, `r` symbols), objects; the cursor stays on its station as the list moves. From the aprs.world guides (aprs.world/guides): `aprs_group_addr` (BLNn, BLNnGROUP, NWS, SKY, CWA, ALL, QST, CQ) shown as bulletins and never acknowledged; a message to a group goes once, with no number (MS_GROUP); retries after 30 s, 1, 2, 5 min and 15 min more before "not delivered" (the guide's de facto hour, shortened as the APRS LoRa+ app does, so as not to load the channel); a -12 station (one-way tracker) is not offered for messages; the SSID symbols: -2 digipeater (`/#`), -10 internet gateway (`I&`). Already as the guides say: the 9-character addressee, at most 67 characters with no `|`, `~`, `{`, duplicate messages acknowledged again, no ack of an ack, a fill-in WIDE1-1 digipeater that traces, the paths (WIDE1-1,WIDE2-1 to start), compressed overlays a-j, the country frequencies.

### 1.9 APRS FSK 4800 with the APRS LoRa+ trackers — in this fork

`src/fsk48.c`: 2FSK at 4800 bit/s on the physical layer the digital modes use (the HR_C7000 at 4800 symbols/s, one bit a symbol at ±1.2 kHz, as D-STAR's GMSK). Sent: `ax25_tx_kind` picks AX.25, FX.25 or IL2P as APRS setup's FEC; HDLC, NRZI from level 0 and the x^17 + x^12 + 1 scrambler as the trackers' `ax25_g3ruh.cpp` (IL2P without NRZI or scrambler, as theirs), so the line is theirs bit for bit; lead of flags, a tail, symbols into the shared queue (`fsk48_chunk`, 144 a 30 ms block). Heard: the flat discriminator at 24 kHz (tap 15, 5 samples a bit): DC follower, clock from interpolated zero crossings (a sixteenth a crossing, never across a bit's end), the middle samples summed, descrambler, `ax25_rx_bit2` (the HDLC with the line bit for IL2P); three flags 8 bits apart mark the channel busy. `src/radio.c` `radio_set_aprs_fsk` (APRS setup > Modem: Settings row 102, xplus byte 23, 2 = Off with `radio_set_aprs_off`; the frequency in xplus's LPS4 record, `XP_FSKHZ`), the beacon and `radio_aprs_raw` through `phy_tx_begin`; heard only where the radio is tuned. `tests/fsk48_test.c` (in `make test`): Gaussian BT 0.5 and plain FSK at 24 kHz with level, DC, ±150 ppm, phase, inversion and noise; the trackers' encoder into ours and ours into their decoder; 973 checks. Frames read of 50 (AX.25 / FX.25 32 / IL2P) by Eb/N0: 14 dB 50/50/50, 12 dB 47/50/49, 10 dB 22/50/41, 8 dB 0/12/7.

---

### 1.10 The Yaesu FT5DE's functions — in this fork

From the FT5DE's APRS, GM and Advance manuals. `src/aprs.c` / `aprs.h`: the APRS record grows (after `eai_code`; an older one is taken over, the new fields set by `ext_defaults`): ambiguity (`aprs_fmt.c`: plain blanks the minute digits, Mic-E puts Z / L in the destination, compressed goes plain), no speed/course, my position (GPS, typed, P1-P10: `aprs_my_pos`, `aprs_has_pos`, beacons and distances without a fix), the notice, sound (`aprs_ring_new`) and list by kind (`APK_*`), SmartBeaconing Custom (`sb_now`), own paths (`frame`, up to 8 digipeaters), five status texts, 8 standard messages, message groups G1-G5 and bulletins B1-B3 (`grp_match`: a message to a group shown and sent once without a number), the pager codes and 10 DTMF memories. `src/aprs_ui.inc`: the setup rows and their pages (`AV_SUB`); `src/wx11.inc`: latitude and longitude entry. C4FM: `src/ysftx.c` puts our position (`ysf_gps_encode`) in the DCH of frames 6 and 7 with Share GPS (`tests/dig_air_test.c` reads it back through the receiver); the home screen shows a C4FM talker's distance and direction; the compass's `5` follows the last digital talker. `src/tonefind.c`: a pair of CTCSS tones switched in turn (`pair_a`, `pair_b`, `pair_n`; `tests/tonefind_test.c`: switched every 250 ms to 1 s, 10 of 10; one tone never a pair), `radio_pager_call` (`rf_tx_ctcss`), the Tone app's Pager page; `src/extras.inc`: DTMF memories. DCS search was there already (Tone scan). `tests/aprs_core_test.c`: ambiguity, typed position, own path, groups.

## 2. Navigation

### 2.1 GPS and compass with GO TO

GPS app, page 2 (Up/Down): a compass rose with course up (`#`: north up; `0`: true or magnetic), COG, speed, altitude, the likely error (ERR, from HDOP), grid locator, magnetic variation, and how far to trust the heading (2.5). With a destination (GO TO on an APRS card, a waypoint, a beacon or a DSC call) an arrow points at it with distance, bearing, how much to turn and time left. The radio has no magnetometer: the heading is the GPS course, or below 10 km/h the direction moved (2.5). Great-circle formulas of the APRS LoRa+ project. `src/nav.inc`, `src/geo.c`.

### 2.2 VOR — taken out of this fork

Tools > VOR ident (WaveX 1.5) is not in this fork: its worldwide VOR list took 43 KB of flash for a tool aside from amateur radio. The air band is still received in AM, and the Morse decoder still reads a VOR's ident on any frequency tuned.

### 2.3 Waypoints

Three places (Tools > Waypoints); `#` GO TO.

### 2.4 GPS reader to NMEA 4.11 — in this fork

`src/gps.c` reads RMC, GGA, GSA, GSV, **GNS** and **ZDA** from any talker. RMC's **mode indicator** (NMEA 2.3) decides the fix: E (dead reckoning), M (manual), S (simulator) and N are not one; field 13's V (4.10: "no navigational status") is what modules send with a good fix and is left alone. GGA quality 6-8 (estimated, manual, simulator) gives no altitude. GNS (the multi-GNSS fix some modules send instead of GGA) gives satellites, HDOP and altitude; ZDA sets the clock as RMC does. System IDs 1-6 of NMEA 4.11 (6 = NavIC) and the talkers GI / GQ count as "other" systems. `tests/gps_test.c`.

### 2.5 Heading, averaging, jumps and the module's setup — in this fork

`src/gps.c` (`fix_kept`): **heading**: from 10 km/h the RMC course (circular smoothing, weight 5/8; `hdg_conf` 2); slower, the bearing of each 15 m or more moved from an anchor point (weight 4/8; `hdg_conf` 1); standing still it is kept (`hdg_live` 0). The compass, the map's course line, the satellite page and the APRS beacon use `gps.hdg10`. **Average**: standing still, the fixes are summed (600 at most, the older half let go then); 50 m away it starts again; `gps_best()` gives it after 10 fixes (GPS screen, waypoint "here", APRS beacon). **Error**: `gps_error_m()` = HDOP x 5 m, divided by 2 after 40 averaged fixes and by 3 after 90. **Jumps**: a fix further than twice what the speed (at least 50 km/h) allows in the time since the last one, + 100 m, is left out (`gps.jumps`); three in a row are taken; after a minute without a fix anything is. **Module setup**: `gps_setup()` sends `$PCAS04,7` (GPS+BeiDou+GLONASS) and `$PCAS11,2/3/4` (pedestrian, automotive, sea) through `gps_send()` (`src/board.c`, UART1) on the first sentence after power-on; whether the module's RX is wired is not known (experimental). The module's first `$GPTXT` (not the antenna one) is kept in `gps.txt`. Flat-earth distances and a whole-number atan (0.1 degree), no floating point. `tests/gps_test.c` (walking track with a wandering course, driving, standing still, a 3 km jump, the setup sentences and their checksums).

---

## 3. Satellites — in WaveX 1.5

SAT app, as the SAT tab of APRS LoRa+:

- List sorted by the next pass with a countdown, low passes dimmed.
- Pass computed to the second (SGP4), where it rises, peaks and sets, the next two passes, the age of the orbit data.
- **Sky** page with the path of the pass; **pointing** page with the APRS LoRa+ dial (course up while walking).
- **Doppler** on each link separately (70 cm moves three times as fast as 2 m), the shift shown, a trim of ±5 kHz (`*` `#`) and the 74.4 Hz tone that arms SO-50 (`0`).
- Pass alarm 5 or 10 minutes before (Settings > Scan & more > Pass alarm).

`src/sat_ui.inc`, `src/sats.c`, `src/sgp4.c`.

---

## 4. Computer control

### 4.1 CAT for satellites and the APRS LoRa+ Rotor box — sent to WaveX (PR #110)

Settings > Scan & more > Cable = **CAT** (Kenwood TS-2000, hamlib model 2014), and **rigctld** on port 4532 with Cable = **Network**. Both share one state (`src/cat.inc`):

- **VFO A and B with split**: receive on A, transmit on B. Kenwood `FR`/`FT`/`FA`/`FB`; hamlib `S`, `I`, `V`. Before, `FB` tuned the radio like `FA`, and split was ignored.
- **CTCSS** to send (`TN`/`TO`; hamlib `C`, `U TONE`) and to listen for (`CN`/`CT`; hamlib `U TSQL`).
- **Mode**: `MD4` FM, `MD2` USB, `MD5` AM; hamlib `M FM / USB / AM`. LSB is refused (the SSB receiver is USB).
- **Status**: `IF` with VFO, split, tone and shift filled; `OS`/`OF` shift; `DA0`.
- **Doppler without wearing the flash**: `radio_cat_tune()` retunes only on a change, waits for the end of a transmission, and writes the frequency 20 s after the last change.

Checked against the APRS LoRa+ Rotor box's own Kenwood and rigctl engines (over the cable, or rigctl to 10.73.0.1:4532), which drive uplink and downlink Doppler, split, mode and uplink tone. Programs that switch VFOs instead of using split (Gpredict's *Duplex TRX*) are not supported with the single receiver; a change during a transmission is applied when PTT is released. Command tables: [Specifications §5.3-5.4](SPECIFICATIONS.md#53-cat-kenwood-ts-2000-hamlib-model-2014).

> The DM-32 does not control a rotor: it is the Rotor box that controls the radio.

### 4.2 KISS TNC with a queue — sent to WaveX

Frames from the computer wait in an 800-byte queue and go out with p-persistence (TXDELAY, P, SlotTime, FullDuplex taken). KISS port: 0 as APRS Setup, 1 AX.25, 2 FX.25, 3 IL2P.

### 4.3 Winlink over KISS — sent to WaveX (PR #107)

Settings > Scan & more > **KISS on = Channel**: KISS works where the radio is tuned (FM channel or VFO) instead of on the APRS frequency; frames go out on the channel's TX frequency when it is clear, within the band plan's data segments. AX.25 S and U frames (15 bytes: SABM, UA, RR, DISC) are now taken both ways. With Pat or Winlink Express (Packet, KISS TNC) this is Winlink to a VHF/UHF RMS packet gateway at 1200 baud; any AX.25 connected-mode program works. Use KISS port 0/1 (AX.25) or 2 (FX.25): RMS gateways do not read IL2P.

### 4.4 D-RATS — sent to WaveX (PR #108, needs #102)

Settings > Scan & more > Cable = **D-RATS**. See [Specifications §5.5](SPECIFICATIONS.md#55-d-rats). Chat, forms, short mails and small files with ICOM radios and other DM-32s.

### 4.5 NMEA out to a chart plotter or navigator — in this fork

Settings > Scan & more > Cable = **NMEA out**:

- The GPS's lines go out only whole, with a right checksum and at most 82 characters. **NMEA talker = GP** rewrites RMC, GGA, GLL, VTG and ZDA as `GP` for old programs.
- **NMEA waypoints** = *GPWPL* or *Kenwood* (`$PKWDWPL`, as the TH-D74 / TM-D710 give them to a Garmin or a plotter): the APRS stations and objects with a position (DSC ships and DMR / D-STAR / C4FM stations included) and the 406 MHz alert beacons, when heard with a new position, all again every 5 minutes.
- Every **DSC call** heard as `$CDDSC`, as a marine VHF radio gives it to the plotter.
- The **GO TO destination** as `$GPRMB` every 2 s: range, bearing, closing speed, arrival.

Layouts: [Specifications §5.7](SPECIFICATIONS.md#57-nmea-out). `src/nmea_gen.c`, `src/nmeaout.inc`, `tests/nmea_gen_test.c`, `tests/nmeaout_test.sh`.

### 4.6 Debug log — in this fork

Settings > Scan & more > Cable = **Debug log**. Text at 115200 8N1; the last 2 KB at `http://10.73.0.1/log` with Cable = Network.

---

## 5. Digital voice

### 5.1 Soft decision — P25 in WaveX 1.5; the others sent to WaveX

| Mode | What is soft |
|---|---|
| P25 | integrate-and-dump symbols (TIA-102.BAAA), IMBE Golay by Chase, noisy NID tolerated in a call |
| M17 | Viterbi weighted by slicer confidence; LICH by Chase |
| NXDN 4800 / 9600 | Viterbi weighted; NXDN 9600 with its own RRC filter (roll-off 0.2); AMBE+2 Golay by Chase (4800) |
| YSF | FICH and callsigns by soft Viterbi; DN voice by weighted majority of its three copies; VW voice by soft Golay |
| D-STAR | hard (soft gained nothing: its losses are lost syncs) |

`src/golay_soft.c`, `src/fsk4.c`, `src/p25.c`, `src/m17.c`, `src/nxdn.c`, `src/ysf.c`.

### 5.2 D-STAR keeps its lock — sent to WaveX (PR #102)

The demodulator took the sync polarity from where the frame before began (data, since D-STAR has a sync every third frame); now the polarity of the last sync found is kept. Before, 15 to 18 lock losses per transmission with some callsigns. `src/fsk4.c`, `tests/dstar_lock_test.c`.

### 5.2.1 D-STAR rides over missed syncs — in this fork

D-STAR has its data sync only once a superframe (every 21 frames, 0.42 s). The demodulator looked for a sync at every third of a superframe and dropped the lock after three misses, so a single missed sync lost the superframe and the lock; now it looks only where the sync must be, a weaker match is enough there, and it keeps the lock over up to three missed superframes (1.7 s). The first lock still needs a full sync twice, so noise does not start anything. Measured with `tests/dstar_air_test.c` (GMSK, white noise, the radio's filters): voice frames right at C/N 7 dB 63 % → 98 %, at 5 dB 36 % → 79 %. Soft decision on the voice's Golay words was tried too and gave nothing measurable (+0.5 %), so it is not there. `src/fsk4.c` (`sync_every`), `src/dstar.c`.

### 5.2.1b The start of every D-STAR and M17 transmission — in this fork

D-STAR: when the first data sync is found, the 747 symbols before it (frame sync, the 660-bit radio header, the first voice frame) are sliced back from it and the header decoded (soft Viterbi). A good FCS shows the callsigns at once and proves the lock, so the voice plays from the first frame (before, the first superframe, about 0.4 s, was lost waiting for a second sync). Joined in the middle, the FCS fails and it works as before. M17: the LSF frame before the first stream frame is read the same way (the callsigns and META at once, not 240 ms later from the LICH), and a "sync" with the preamble right before it (the LSF's, the stream's upside down, or a match inside the LSF) is passed over, so the lock comes on the first stream frame and every voice frame plays (142 → 164 Codec 2 frames in `tests/m17_loop.c`). `src/fsk4.c` (`fsk4_pre`), `src/dstar.c`, `src/m17.c`.

### 5.2.3 APRS: one or two bits put right — in this fork

A 1200 bd frame whose FCS fails by one wrong bit, or two side by side (a wrong tone sample flips two bits through NRZI), is put right, as Dire Wolf's FIX_BITS does, and taken only if it then reads as an APRS frame (sane addresses, UI, PID F0, text). WA8LMF TNC Test CD at 8 kHz: track 1 949 → 976, track 2 918 → 935 (Dire Wolf 927), track 4 90 → 100; AX.25 in the noise of `tests/aprs_test.c` 27 → 37 and 11 → 25 of 40. `src/ax25.c` (`fix_bits`).

### 5.2.2 M17 GNSS and text (LSF META) — in this fork

The LSF's META field, with no encryption, as OpenRTX and the M17 specification 2.x send it: subtype 1 a GNSS position (24-bit latitude and longitude, altitude, speed, bearing, station type), subtype 0 a text of up to four 13-character blocks. A position puts the station on the APRS list as one heard by M17 (and on NMEA waypoints, the map, GO TO, the group watch), with its META text as the comment. With Share GPS on, your own transmissions carry your GNSS position in their LSF (OpenRTX shows it). `src/m17meta.c`, `src/m17.c`, `tests/m17meta_test.c`.

### 5.3 C4FM as on a Yaesu — sent to WaveX

Settings > DMR & digital > **DG-ID RX**: only transmissions with that DG-ID are heard (All = Yaesu's 00). **DG-ID per channel** (bug 46): a YSF channel's talk group field (record byte 30, 1-99) is its DG-ID; `radio_dgid_sent()` picks a DG-ID typed in Reflectors on this channel, then the channel's, then Reflectors' (x[40]), then as heard; `radio_dgid_cmd()`: WIRES-X and DTMF commands go with 00 on a channel with its own (DGIdGateway: "DGId=0 for Wires-X"). Edit channel shows the row as DG-ID (Radio's = 0). `tests/dgid_test.sh`. Positions of Yaesu radios with GPS are read (see 1.5).

### 5.4 DMR

- **Roaming** (in WaveX 1.5; Settings > DMR & digital > Roaming: Off / On / Keep TG; Roam below −115…−90 dBm; Roam after 5 s…5 min; 6 dB margin; a repeater that does not answer is skipped 5 min; SK2 or a key: Roam now). Sent to WaveX.
- **Text format** (WaveX 1.5: Standard, ETSI or Motorola TMS, with its replies and acknowledgements): this fork sends Motorola TMS after 16 preamble CSBKs, as BrandMeister's SMS service answers only those.
- **DMR+ reflectors** in DV > Reflectors (PR #105): link 4001-4999, status 5000, unlink 4000, DMRGateway prefix (9 → 94370 for `PCRewrite=2,94000,2,4000,1001`); reminder: DMR+ on TG9, TS2.

### 5.5 Reflectors — in WaveX (DMR+: sent, PR #105)

DV > **Reflectors** on a digital channel: link, unlink, status and echo for D-STAR (REF/XRF/DCS), M17 (M17-/URF), YSF (WIRES-X rooms, DG-ID), P25 and NXDN (talk group = reflector, 9999 unlink, 10 parrot), DMR as G4KLX's DMRGateway takes them: plain 4000 / 5000 for BrandMeister and TGIF (PassAllPC, TGDynRewrite), 9990 parrot, DMR+ (4001-4999, 5000, 4000, with the PCRewrite prefix), XLX (DMRGateway.cpp's user control with Base 64000: Base+4000+nnn links XLXnnn, Base+1..26 module A..Z, Base unlinks, Base+1000 status; talk on TG 6). `src/gw.inc`, `tests/dmrplus_test.sh`. D-STAR's list (`src/dstar_refl.h`, `tools/gen_dstar_refl.py`): DStarGateway's DStar_Hosts.json together with the REF / XRF / DCS names in PA7LIM's BlueDV host lists (`tools/dstar_refl_pa7lim.txt`, read 2026-12-14): 295 REF, 612 XRF, 548 DCS, the numbered ones first, then the lettered ones (DCSCAT, REFJPN...); `tests/dstar_refl_test.sh`.

**WIRES-X and FCS rooms** — this fork (DV > WIRES-X, YSF channel, through a node running YSFGateway):

- **P1: all rooms** of the node and **P2: FCS rooms** (a WIRES-X search for "FCS"), 20 at a time with the total; Up/Down and OK connects to the one picked; P1/P2 in the list: the 20 before / after. The node's reply (about 1 KB in up to four blocks) is read as it arrives, with its checksum, into the scope's waterfall memory, so it costs no RAM.
- **An FCS room by its number**: type three digits and `#` (290 → FCS00290). The radio sends the DTMF keys `A290` in its C4FM voice, as a Yaesu radio does, and YSFGateway links that FCS room. Five digits and `#` connect a room by its ID as before; `*` unlinks.
- The DTMF keys are the AMBE+2 tone frames YSFGateway looks for, bit for bit (`tests/wiresx_test.c` runs YSFGateway's own DTMF rules on them); requests and long replies are checked against YSFGateway's WIRES-X code there too. `src/extras.inc`, `src/ysftx.c`, `src/ysf.c`.

### 5.6 Repeaters with their mode — in WaveX 1.5

Zone > Repeaters: DMR, D-STAR, C4FM, P25, NXDN and M17 repeaters open in their mode with tones each way, color code, slot and talk group. Loaded with `tools/repeaters.html` from your RepeaterBook export (or CHIRP / Anytone CSV), nearest first, nothing uploaded.

---

## 6. Receivers for safety and weather

### 6.1 Distress beacons 406 MHz — in this fork

MARINE > **Distress beacons**: Cospas-Sarsat first-generation EPIRB / ELT / PLB on 406.031 MHz (P1/P2: 406.025 / 406.037). Both BCH codes checked, two doubtful bits fixed in each. List (alert red, self-test grey; 6 beacons kept, one per Hex ID), card (Hex ID, protocol, MMSI or serial, position with distance and bearing, GO TO), `*`: **121.5 MHz homing** (AM) with a big signal bar and its peak. Receive only; the radio never transmits in 406.0-406.1 MHz. `src/b406.c`, `src/sar.inc`.

### 6.2 Marine DSC — sent to WaveX (PR #106)

MARINE > **Marine DSC**: ITU-R M.493 on VHF channel 70 (156.525 MHz), receive only.

- Receiver: 1200 baud, 1300 Hz = 1, 2100 Hz = 0, each tone correlated against its own level (FM pre-emphasis does not matter), phasing, DX/RX copies weighed together (soft), ECC checked. 8 calls kept; a repeat within 10 minutes is counted, not new.
- List: distress red, urgency orange, safety yellow. Card: who called, who it is about, nature of distress, position with distance and bearing, time, channel proposed, GO TO. Calls with a position go to the APRS list as a ship.
- **Your MMSIs** (up to two, `#`): a call to one of them, or an area call over where you are, opens the alert window as *DSC CALL FOR YOU*.
- **Listening on the channel**: `#` on a call or in its alert tunes the channel it proposes (16 for distress and urgency without one). **Auto channel** (`*`) goes there by itself for a call for you and for a distress, as a marine radio does. Back, or 5 minutes without signal, returns to channel 70.
- PTT does nothing in the app, on channel 70 or on the channel listened to: the DM-32 is not a type-approved marine radio, and no acknowledgement is ever sent.

`src/dsc.c`, `src/dscapp.inc`.

### 6.3 AIS from a receiver on the cable — in this fork

The radio cannot hear AIS (GMSK 9600 on 161.975 / 162.025 MHz needs a flat discriminator ±10 kHz wide; the FD6818 gives 8 kHz voice audio). With Cable = **NMEA out**, an AIS receiver on the cable (dAISy, the APRS LoRa+ MAPRS transponder, a plotter's AIS out through a multiplexer...) gives it `!AIVDM` sentences: messages 1-3, 5, 14, 18, 19, 21 and 24 are read (`src/ais.c`). Ships go to the APRS list by MMSI with their name, speed and course (the nearest 8; an active SART always), with GO TO. An active **AIS-SART, MOB or EPIRB-AIS** opens the alert window in red; Settings > Scan & more > **AIS alarm** (CPA 0.5 / 1 / 2 nm within 20 minutes) opens it in orange for a **collision risk**, from your GPS course and speed (`src/aisin.inc`). Layouts: [Specifications §5.8](SPECIFICATIONS.md#58-ais-in-cable--nmea-out).

### 6.4 Weather — in WaveX 1.5

Weather app, four pages (P1/P2): **NOAA** (seven channels with an S-meter each, the strongest first), **Alerts** (SAME headers decoded: what, issued, for how long, where, by whom), **APRS** (weather stations heard, nearest first, anywhere in the world), **Area** (up to four SAME county codes; with any set, only those alerts sound). `src/weather.inc`, `src/same.c`.

### 6.5 SSTV and SSDV

- **SSTV** (app): Martin M1, Scottie S1, Robot 36, PD 120. The radio stays in FM while open.
- **SSDV images** (IMAGES) — in WaveX 1.5: pictures sent in FSK by the APRS LoRa+ tracker and app (4800 bd ±1.2 kHz or 2400 bd), drawn as packets arrive, kept in flash; 434.000 MHz or the channel you are on. E.g. an eQSL from the APRS LoRa+ app.

---

## 7. Operating aids

| Function | Where | Detail |
|---|---|---|
| **Tone finder** — in 1.5 | Tools > Tone scan | CTCSS or DCS of a signal named in 1-2 s from the flat discriminator audio; OK keeps it for RX and TX; `#` DCS the other way up |
| **CW beacon and fox** — in 1.5 | Morse app, Down | text every 1-60 min with `{CALL}`, `{LOC}`, `{VBAT}`; dashes at stepped power; ARDF fox MOE…MO5 in its minute of five, MO homing; 700 Hz tone on FM; waits for a clear channel; any key stops it |
| **ARTS as Yaesu's** — in 1.5 | Morse app, Down, Mode ARTS | both radios on the same DCS; a 1 s poll every 15/25/30 s; IN RANGE / OUT OF RANGE after four polls; callsign in Morse every 10 min |
| **Clock** — in 1.5 (time from APRS: this fork) | Clock app | keeps running without GPS time; time from APRS or typed (Down); seconds, weekday, UTC beside local, source |
| **Scope** — in 1.5 | SCOPE app | real width, frequency scale, marker (`*` `#` knob) with frequency and S level, OK listens there, P1/P2 signal to signal, peak hold, noise floor, waterfall, ±1 MHz, centre (`5`), pause (`0`) |
| **ARS by region** — this fork (1.5: Auto offset, one plan) | Settings > Channel > ARS | the usual split of your IARU region's plan for a frequency typed in the VFO, following Up/Down |
| **IARU region** — in 1.5 | Settings > Zones & region > Region | Auto (GPS, last position or time zone) or R1/R2/R3 |
| **IARU band plan** | automatic | in this fork it blocks; WaveX wants a warning-only version after 1.5 |
| **Amateur bands only** | automatic | in this fork only |
| **Status bar** — sent | everywhere | unread envelope, battery colours (green ≥50 %, yellow 30-50, orange 15-30, red), signal bars in S-meter colours, red TX bars by power |
| **LED All** — in 1.5 | Settings > Display & sound > LED | emergencies red flash, muted signal orange, unread two orange blinks, scanning short blink, low battery red |
| **Themes APRS+** — in 1.5 | Settings > Display & sound > Theme | APRS+ auto (sun at your position), light, dark, and night in amber, red, green or blue |
| **Audio RX/TX** — in 1.5 | Settings > FM / DMR & digital | Mic TX for FM and its own for digital, RX AGC, RX gain, mic meter while transmitting FM |
| **IMAGES / MARINE tiles** — this fork | home | IMAGES: SSTV, SSDV; MARINE: Marine DSC, Distress beacons, AIS ships (APRS list). SSTV, SSDV and the 406 MHz receiver share one 2 KB buffer (`src/imgmem.h`, each takes it and starts clean): ~2.9 KB of RAM back |
| **DV tile and DV step** — this fork | home; SK1 | DV tile (where P25 was): P25 trunking, Reflectors, WIRES-X, DMR check; Back goes to DV. SK1: Channel → FM → Analog list (AM, SSB, CW) → DV list (DMR, D-STAR, C4FM, P25, NXDN 4800 / 9600, M17); in each the last picked lit, OK or its digit; Back stays; SK1 again → the next (Analog → DV → channels); from a digital mode SK1 goes to the channels. M17's Codec 2 decoder, D-STAR's MBE coder and P25's frame bits run one at a time (radio.c picks one) and share one 11.6 KB block (`src/dvmem.h`, each takes it and starts clean): ~8.2 KB of RAM back |
| **Digital voice audio** — this fork | every digital mode | Frame repeat now also in **DMR** (the TIA-102.BABA rules NXDN and C4FM use) and **M17** (a frame lost to noise or never seen: the last good one again, at 3/4, 1/2, 1/4; a frame whose number does not follow on is noise that got through the Viterbi: not played, and it does not end the call; D-STAR already did it). Voice band filter 250 Hz – 3.5 kHz (hum and hiss out). **Level match**: modes and talkers brought toward one loudness, slowly, within ±6 dB (with the AGC off, before your fixed gain). The gain glides over each frame and a soft limiter rounds the peaks. **Start margin** 40 ms, +20 ms after each gap in a call (up to 120 ms; −10 ms after a call without one); after a gap it refills before playing on (one pause, not a stutter). Radio check: *gaps N/M ms*. Beeps are left as they are. `tests/voice_test.c` |
| **Mode CW (A1A)** — this fork, experimental | SK1, Analog list; Settings > Mode | Receive: SSB 700 Hz below the dial, the Morse decoder's text and WPM on the home card. Transmit: the carrier keyed (raised-cosine edges of 5 ms on the PA drive, PA off with the key up), PTT as a straight key with 0.8 s semi break-in; the Morse app, CW beacon and fox send A1A in this mode. Band plan kind CW: Region 1 144.000 – 144.400 and 432.000 – 432.400 (beacon segments 144.400 – 144.490 and 432.400 – 432.490 split out), Region 2 and 3 weak-signal segments; attended only. CAT MD3. `tests/cw_test.sh`, `tests/rf_test.c`, `tests/bandplan_test.c` |
| **Analog receive: filters and RX DSP** — this fork, experimental | Settings > Channel > SSB filter, AM filter; Settings > FM > FM narrow, RX DSP | The FD6818 is a BK4819 (ID 0x4819): its 0x43 filter by mode. SSB and AM had the narrowest, 1.7 kHz (muffled speech): now 1.7 / 2.5 / 3.0 kHz (CW keeps 1.7); FM narrow can receive at 6.25 kHz. SSB / AM gain control: holds 1.5 s in SSB and comes back about 30 dB/s (no pumping between words). **RX DSP** (Off by default): the receive audio through the processor (the HR_C7000 takes it, the digital voice path plays it): Clean (voice band filter, level match, soft limiter; in CW a 700 Hz band pass about 225 Hz wide), + Notch (adaptive line enhancer, a steady whistle −45 dB, speech kept), + NR (the same predictor with a 1.25 ms delay, its output: a note in band-limited noise about +5 dB SNR), Notch+NR. About 80 ms more delay. Settings rows 91-94 in the fork's own sector. `src/adsp.c`, `tests/adsp_test.c`, `tests/rf_test.c` |
| **MESSAGES and the inbox** — this fork | home (envelope tile) | Group tile: Inbox, APRS messages, Pager, Text (Back returns to it); a red badge with the unread count. The inbox (`src/inbox.c`) takes a copy of every text as its source receives it: APRS (messages and bulletins), POCSAG, FLEX (capcode), DMR (sender ID), WaveX texts, D-STAR (MY and the 20-character message, once complete), M17 (source and META text). 16 kept, newest first, stamped with the clock; the same sender and text within 10 minutes once (D-STAR and M17 repeat theirs). OK reads one (then dimmed), # opens it in its app. About 1.2 KB of RAM. `tests/inbox_test.c` |
| **FM radio RDS** — this fork | FM radio (SK2) | programme type (RDS / RBDS by region), TP / TA (a note when traffic starts; another network's via EON, with its frequency), RT+ artist - title, clock time CT (the clock when there is no GPS time), AF: weak for 4 s → each AF tried 60 ms, moves if 8 stronger and the same PI, at most every 20 s; 50 µs de-emphasis outside the Americas. Blocks C and D have no error flags on the RDA5807: each is taken when it comes twice alike. `src/rds.c` |
| **SSB step** | Settings > Channel | 10 Hz, 100 Hz or 1 kHz when tuning SSB (the 10/8/6/4 m calling channels, the HF/6m preamp offset, the CB app and 27 MHz turning to AM by itself: taken out of this fork) |
| **High power** | Settings > Channel > High power | 1.5's row (Full / 5 W); this fork starts at 5 W, as both approvals rate the radio |
| **Start-up screen** | start-up | WaveX's antenna and waves over *WaveX+* (a picture from WaveX's PC page still replaces it) |

---

## 8. Performance and robustness

- **Settings kept as WaveX 1.5 keeps them** (saved.x as 1.5 lays it out), so WaveX's CPS and Channel Manager read them the same. The fork's own rows come after 1.5's (x[169..175]); Marine DSC's Auto channel and the DMR+ prefix share x[177]; the two MMSIs and the WaveX zone's skips 41..56 are in the fork's own flash record (`src/xplus.c`), kept in two sectors used in turn: a power cut while saving leaves the copy before.
- **Stack watch**: every 5 s the radio checks how much of the stack has never been used; if it ever falls under 256 bytes, the least is kept over a restart, a toast says so once, and Tools > Radio check shows "Stack low N B" in red, a warning before a fault.

- Signal path built with `-O2` (in WaveX 1.5) (demodulators, FEC, vocoders, drawing), the rest for size. Settings > About shows the CPU, DSP/FPU and its ID words.
- No flicker (issue #74; in WaveX 1.5): self-updating screens drawn in one pass.
- M17 voice no longer overruns the stack (Codec 2 arrays moved to the idle AMBE state).
- 2 KB more RAM: DCS names as a table in flash.
- SSTV, SSDV, Distress beacons and DSC keep the radio in FM while open (issue #88).

---

[![PayPal](https://img.shields.io/badge/PayPal-donate-00457C?logo=paypal&logoColor=white)](https://paypal.me/ea7jrs) APRS+ is free; a donation to EA7JRS helps with test radios.
