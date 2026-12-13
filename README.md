<div align="center">

<img src="assets/wavex-logo.png" width="140" alt="WaveX logo">

# WaveX — custom firmware for the Baofeng DM-32

**A new operating system for the Baofeng DM-32 DMR handheld.** Phone-style apps, a Call app for private DMR calls, P25 with trunking, NXDN, YSF with WIRES-X, M17, D-STAR, APRS, satellites, SSTV both ways, FLEX and POCSAG pagers, NOAA alerts, a spectrum scope, the repeaters near your ZIP code, a network page on the cable, and Pac-Man.

Install it from your browser. No software to install. The radio's update mode is never touched, so Baofeng's firmware can always go back on.

![Version](https://img.shields.io/badge/firmware-1.5-2EB7FF)
![Size](https://img.shields.io/badge/size-693%20of%20880%20KB-orange)
![MCU](https://img.shields.io/badge/MCU-C--SKY%20CK803S-blue)
![License](https://img.shields.io/badge/license-GPL--3.0-green)
![Views](https://komarev.com/ghpvc/?username=uv32-wavex-wavex-dm32&label=views&color=8a2be2)
[![Discord](https://img.shields.io/badge/Discord-join%20the%20chat-5865F2?logo=discord&logoColor=white)](https://wavexradio.com/discord)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-buy%20us%20a%20coffee-FF5E5B?logo=ko-fi&logoColor=white)](https://ko-fi.com/wavexradio)

**[🌐 wavexradio.com/dm32](https://wavexradio.com/dm32/)** · **[⚡ Install it now](https://wavexradio.com/dm32/install)** · **[🛠 Build your radio](https://wavexradio.com/dm32/build)** · **[🧰 WaveX CPS](https://wavexradio.com/dm32/cps)** · **[🎨 Studio](https://wavexradio.com/dm32/studio)** · **[📖 Features](docs/FEATURES.md)** · **[📺 YouTube](https://www.youtube.com/@WaveX-Radio)**

**[▶ Watch the video tour](https://www.youtube.com/watch?v=DjnWMp19cbg)** · **[🎮 Try it in your browser](https://wavexradio.com/dm32/try)** · **[📡 Repeaters by ZIP code](https://wavexradio.com/dm32/repeaters)** · **[🩺 Radio check](https://wavexradio.com/dm32/check)** · **[💬 Discord](https://wavexradio.com/discord)** · **[☕ Support](https://ko-fi.com/wavexradio)**

<img src="screenshots/banner.png" alt="WaveX DM-32 screens: home, apps, Call, Text, P25, scope">

</div>

> [!IMPORTANT]
> **Back up first.** Run the [backup page](https://wavexradio.com/dm32/backup) once while the radio is still on Baofeng's firmware: it saves your calibration and channels. Unlike the UV-32, the DM-32 **can always go back to stock**: WaveX never writes the radio's update mode, so Baofeng's own firmware installs again with the same installer, even after a failed install.
>
> **You use this at your own risk.** Transmitting needs an amateur licence. Read [Legal and safety](#legal-and-safety) before you key up.

---

## APRS+ in this fork (EA7JRS)

This fork is WaveX **1.5** plus what Manuel, EA7JRS, has added from the [APRS LoRa+](https://github.com/EA7JRS/APRS-LoRa-Plus) project. Much of what began here is now in WaveX itself (1.3 and 1.5: see below); this list is what only this fork has. **Built and checked on the PC (tests and simulator); not yet tried on a radio.** Firmware: `firmware/wavex-dm32-1.5-aprsplus.bin` and its installer. Documentation, in English and Spanish: [docs/aprsplus](docs/aprsplus/README.md).

### Only in this fork

- **Message and missed-call window** (reported by OE1PNN as bugs 41 and 42). A DMR text opens a window over any screen and lights it: who (callsign and ID) and the text, until a key; OK reads it, # calls back. A DMR private call to your ID opens one too, and if you don't answer within 30 s it becomes "Missed call", kept in the Inbox with its time and counted. Settings > Display & sound > **Msg window**: DMR and calls (to start), all messages, off, or silent. [User manual, 11](docs/aprsplus/en/USER_MANUAL.md#11-digital-voice-and-reflectors).
- **Sides A and B, each a whole radio; dual watch in any mode** (reported by OE1PNN as bugs 25, 29 and 34 and point 31). Each side keeps its own mode (CW too), squelch, step, width, offset, tones, DMR colour code / slot / talk group and power: a setting changed on A no longer shows on B. Dual watch puts the other side's whole state on the receiver when it is heard, so FM and DMR (or any digital mode) mix: a DMR side in use is no longer broken by the looks at the other side, and a DMR other side is heard with its decoder. Settings > Scan & more > **Dual hold** (3 s to start; 5 s, 10 s, Short, 1 s) and **Dual TX** (Side A, or the side heard). The second card shows the other side's mode, tone or colour code / slot / talk group. A talk group picked in Contacts or the Call app on a DMR channel is called on that channel (it went to the VFO); Recent calls picks the channel before the VFO; leaving SSTV puts back the channel. [User manual, 2](docs/aprsplus/en/USER_MANUAL.md#sides-a-and-b-dual-watch).
- **Why PTT is refused, in words** (reported by OE1PNN as bug 38): every refusal used to say "Out of TX band". Now it names the cause, on RF sections A and B alike: no transmitter below 136 MHz or on 174-400 / above 470 MHz (hardware: CB, HF, 6 m, air band are receive only), 406.0-406.1 MHz never transmitted, marine VHF receive only (not a type-approved marine radio), PMR446 receive only, not amateur in your region (with its bands), listen-only install, receive-only channel (no TX frequency), synthesizer not locked. Receive / transmit table in the [User manual, 17](docs/aprsplus/en/USER_MANUAL.md#17-transmit-limits).
- **EAI by message** (APRS Setup > EAI by message, EAI code): `EAI <code>` in a message from a member of your group starts your emergency for the time set, `EAI STOP <code>` ends it, as the APRS LoRa+ tracker does. WaveX 1.5 left it out (no other station starts the radio transmitting); here it is off until you set a code and turn it on.
- **High power 5 W to start**: Settings > Channel > High power is 1.5's row, but starts at 5 W, as both approvals rate the radio (Full: the PA's top).
- **Motorola TMS with 16 preamble CSBKs**: 1.5's Text format = Motorola sends them with 16, as BrandMeister's SMS service answers only those.
- **Time from APRS**: with no GPS time, the clock is set from the UTC stamps of two stations that agree.
- **IARU band plan** (2 m and 70 cm, by the region above): each transmission must fit the segment it falls in. Region 1 follows the VHF Handbook 10.03 (February 2026), Region 2 its band plan of 2016 and Region 3 the document R3-004 rev. 2 (2019). FM and digital voice stay out of the CW / SSB, EME and beacon segments; APRS and other data only where the plan takes data (Region 1: 144.800 and the all-mode segments, never a repeater input); what the radio sends by itself (beacons, digipeater, CW beacon, fox, ARTS, the hotspot) only where unattended operation is allowed; and, in Region 1, FM wide (25 kHz) not where the plan says 12 kHz (Region 2 measures its 12 kHz at -6 dB, which 5 kHz FM fits). The radio says which segment stopped it ("Band plan: ..."). It also says so before you key: a note on the home screen the first time the frequency comes into a segment that is not for that mode ("CW / SSB / beacons segment / Not for FM voice in Region 1"), and when the APRS frequency chosen is not a data one. Emergencies (EAI) are never held back. Outside the amateur bands (with the radio unlocked) the plan does not apply.
- **Transmit only on the amateur bands of your IARU region** (Settings > Zones & region > Region, or found from the GPS, the last position or the time zone): Region 1 144-146 and 430-440 MHz, Region 2 144-148 and 420-450 (and 222-225), Region 3 144-148 and 430-440. Until now the US ranges applied everywhere, so in Europe the radio sent on 420-430 and 440-450 MHz (PMR446 among them) and on GMRS, none of them amateur there. The radio says "Not amateur in Region 1" and lists the region's bands on a second line. With the region not known, 144-148 and 420-450 MHz, never PMR446 (446.0-446.2) nor GMRS. The GMRS and MURS channels, PMR446 and the dPMR receiver were taken out of this fork: not amateur.
- **ARS (automatic repeater shift) by region** (Settings > Channel > ARS): a frequency typed in the VFO takes the usual split of the band plan of your IARU region. Region 1: 2 m outputs 145.600-145.7875 MHz, -600 kHz; 70 cm outputs 438.650-439.425 MHz, -7.6 MHz, and 430.025-430.375 MHz, +1.6 MHz. Region 2, the US plan (145.1-145.5 and 146.61-147.0 -600 kHz, 147.0-147.4 +600 kHz, 442-445 +5 MHz, and now 447-450 -5 MHz). Region 3: only the 2 m splits it shares (146.61-147.4 MHz). It also follows the VFO as you move it with Up / Down: the split of the new frequency, and off again outside the repeater range when ARS put it (an offset you set by hand stays).
- **M17 and NXDN receive: soft decision.** The Viterbi decoders weigh each bit by how sure the 4FSK slicer was (1..5; a symbol far beyond the outer level is an FM click and counts as doubtful), and NXDN 9600 gets its own RRC filter (roll-off 0.2) instead of none. On the PC (`tests/dig_air_test.c`, FM channel with noise): M17 at C/N 3 dB 67 % → 74-80 % of frames with about 30 % fewer wrong data bits; NXDN48 at 6 dB 78 % → 79-83 %; NXDN96 at 4 dB 28 % → 61 %, at 6 dB 73 % → 90 %. Ten minutes of noise give no false M17 voice frame.
- **More soft decision** (each bit weighed by how sure the 4FSK slicer was): the AMBE+2 voice's two Golay words by Chase decoding in NXDN 4800 (the four least sure bits tried both ways; `src/golay_soft.c`, shared with P25); YSF's FICH and callsigns by a soft Viterbi, its DN voice by a weighted majority of its three copies, its VW voice by P25's soft Golay; M17's LICH by Chase. On the PC (`tests/dig_air_test.c`, `tests/golay_soft_test.c`): NXDN 4800 voice frames decoded right at C/N 4 / 5 / 6 dB 64 / 86 / 96 % → 78 / 90 / 97 %, fewer wrong ones played; YSF frames whose FICH passes at 4 / 5 / 6 dB 39 / 70 / 91 % → 66 / 89 / 97 %, DN voice right 56 / 73 / 84 % → 64 / 81 / 93 %; M17 whole LSF from the LICH at 3 / 4 dB 5 / 24 → 12 / 35. NXDN 9600 voice stays hard (soft gained nothing there), and so does D-STAR: tried on its voice, it gained nothing (its losses are lost syncs, not bit errors).
- **APRS: a third slicer that reads each tone against its own level** (as Dire Wolf), for audio with de-emphasis, where 2200 Hz comes in several dB below 1200 Hz. Measured with the WA8LMF TNC Test CD at 8 kHz (`make tnccd`, `tests/tnc_cd_test.c` says how): track 1 (40 minutes of Los Angeles traffic, flat, as the radio hears) 951 → 954 frames, track 2 (the same with de-emphasis) 520 → 751, track 3 100 → 100, track 4 88 → 89. Dire Wolf on the same 8 kHz files: 978, 927, 100, 99. About 400 bytes of RAM. Then **a slicer on the audio high-passed at 1 kHz**, each tone against its own level (the high pass is the idea of RadioFoundry's second decision path; written here for these correlators), in place of the one with an offset: track 1 949, **track 2 918** (Dire Wolf 927, RadioFoundry 802), track 3 100, track 4 90, and more frames in the noise test (27 of 40 at 0.5, 23 before). FX.25 and IL2P as they were. About 370 bytes more of RAM.
- **D-STAR keeps its lock with every callsign.** Besides the fix below, `tests/dstar_lock_test.c` checks it with headers that made the original lose the lock 15 to 18 times a transmission (sent to WaveX as PR #102).
- **D-STAR receive no longer drops a superframe now and then.** The demodulator took the sync's polarity from where the frame before began; D-STAR has a sync every third frame, so that point was data, and the sync was missed when the data's sign came out the wrong way: the lock went, and with it 420 ms of voice. Now the polarity of the last sync found is kept (`src/fsk4.c`).
- **C4FM as on a Yaesu: DG-ID and the GPS of the Yaesu radios.** Settings > DMR & digital > DG-ID RX: only the transmissions with that DG-ID are heard (All, as Yaesu's 00, hears every one), and the DG-ID sent "as heard" is that one. A Yaesu radio with its GPS on (FT-2D, FT-3D, FT5D, FTM-400, FTM-300, FT-991A...) sends its position inside the voice, as its group monitor (GM) uses it: the radio reads it (the layout YSFGateway reads, an APRS Mic-E position) and the station shows in the APRS app as heard by C4FM, with distance, bearing, GO TO and the radio's model, and counts for the group watch (Group page, IN / OUT of range). Yaesu's own GM polling is not in: its format is not published.
- **DMR positions in the APRS app, and yours in your calls.** A DMR radio's GPS Info or LRRP report puts it on the APRS list as a station heard by DMR, with its callsign from the DMR ID list (or its talker alias, or its ID), distance and bearing, and in the group watch. With Share GPS on, your position goes as GPS Info in the embedded signalling of your DMR calls (every fourth superframe; not with privacy on, it would go in the clear), as ETSI radios and MOTOTRBO show it.
- **DMR+ in Tools > Reflectors.** On a DMR channel: *DMR+ reflector* (type 4001-4999, OK: a short private call links it), *Link status (5000)*, *Unlink (4000)*, and *Gateway prefix* for DMRGateway with more than one network (9: the reflector goes as 94370, as `PCRewrite=2,94000,2,4000,1001` expects). The line below reminds that DMR+ reflectors are heard and talked to on TG9, time slot 2 (TG8 where DMRGateway puts DMR+), and shows the talk group and slot set now. `tests/dmrplus_test.sh`.
- **APRS: one or two bits put right.** A frame whose FCS fails by one wrong bit (or two side by side) is put right, as Dire Wolf's FIX_BITS does, and kept only if it reads as APRS: WA8LMF TNC Test CD track 2 918 → 935 (Dire Wolf 927), track 4 90 → 100.
- **The start of every D-STAR and M17 transmission.** D-STAR's radio header and M17's LSF frame are read when the first sync is found: the callsigns at once, and the voice from the first frame (D-STAR lost about 0.4 s of every transmission; M17 up to half a second).
- **Any APRS frequency.** Settings > Zones & region > APRS > Custom: any 2 m frequency typed in kHz (India's 144.630, for one), kept and shown on the row.
- **M17 positions and texts.** An M17 radio's GNSS position in its LSF META (OpenRTX: MD-UV380, Module17...) puts it on the APRS list as a station heard by M17, with its course, speed, altitude and META text; with Share GPS on, your M17 transmissions carry your position the same way.
- **D-STAR rides over missed syncs.** The lock now survives up to three missed superframe syncs instead of being lost at the first: voice frames right at C/N 7 dB 63 % → 98 %, at 5 dB 36 % → 79 % (`tests/dstar_air_test.c`).
- **D-PRS in D-STAR.** The position an ICOM radio (IC-705, ID-52, ID-5100...) sends in its voice, as D-PRS (GPS-A) or as NMEA, shows in the APRS app as a station heard by D-STAR, with distance and bearing, and counts for the group watch. With Settings > DMR & digital > Share GPS on, your own position goes in your D-STAR transmissions the same way, so D-STAR gateways put you on APRS-IS (`src/dprs.c`; tocall APZWVX, path DSTAR*).
- **KISS TNC with a queue.** Frames from the computer no longer get lost when the channel is busy: they wait and go out with p-persistence, as a TNC sends them; TXDELAY, P, SlotTime and FullDuplex are taken, and the KISS port picks AX.25, FX.25 or IL2P.
- **Winlink and other packet programs over KISS.** Settings > Cable = KISS TNC, then **KISS on = Channel**: KISS works where the radio is tuned (an FM channel or the VFO), not on the APRS frequency: what is heard there goes to the computer, and its frames go out there, on the channel's TX frequency, once that channel is clear (p-persistence, with the program's TXDELAY, P and SlotTime). With Pat or Winlink Express (Packet, KISS TNC) that is Winlink to a VHF/UHF RMS packet gateway at 1200 baud; any AX.25 connected-mode program works the same way. AX.25 S and U frames (SABM, UA, RR, DISC: 15 bytes) were refused both ways, received and from the computer: now taken. The queue from the computer holds 800 bytes (was 420): a window of several I frames. Use KISS port 0 or 1 (AX.25) or 2 (FX.25): RMS gateways do not read IL2P. *KISS on = APRS* (the default) is as before. `tests/aprs_core_test.c`.
- **D-RATS.** Settings > Cable = **D-RATS**: the cable is a D-STAR data port, as an ICOM radio's (115200 8N1; in D-RATS, the radio's port). On a D-STAR channel, data from the computer keys up a transmission by itself once the channel is clear (silence in the voice, the mic left out), goes in the slow data's data blocks ahead of the GPS and the header, and the transmission ends 0.6 s after the last byte; the data blocks heard go to the computer. About 950 bit/s of slow data (some 700 bit/s with the header and the end): chat, forms, short mails and small files, with ICOM radios and other DM-32s. The bytes wait in the KISS queue's memory (the two modes never run together). `tests/dvdata_test.c` (545 bytes over the air, every byte value, out the same).
- **CAT for satellites and the APRS LoRa+ Rotor box.** Settings > Cable = CAT (Kenwood TS-2000, hamlib model 2014) and rigctld on port 4532 (Cable = Network) now share one state: **VFO A and B with split** (FR / FT and FB; hamlib's `S` / `I`): receive on A, transmit on B, the uplink of a satellite. Before, FB tuned the radio like FA, and split, tones and mode were ignored. **CTCSS** to send and to listen for (TN / TO, CN / CT; hamlib's `C` and `U TONE` / `U TSQL`), the **mode** (MD 4 FM, 2 USB, 5 AM; hamlib's `M`; LSB is refused: the SSB receiver is USB), the shift (OS / OF), and IF with the VFO, split and tone filled. **Doppler without wearing the flash**: a correction every second or two retunes only what changed, redraws only then, waits for the end of a transmission, and the frequency is kept 20 s after the last change, not at every step. The APRS LoRa+ Rotor box (Kenwood over the cable, or rigctl to 10.73.0.1:4532) and any program that uses split keep a pass in tune, uplink and downlink (Gpredict's *Duplex TRX*, which switches VFOs, is not for a single receiver). `tests/cat_test.c` (41 checks); the rotor box's own Kenwood and rigctl engines were run against it in a loop on the PC (a SO-50 pass, 20 Doppler steps, SSB, split off).
- **NMEA 0183 4.11.** The GPS reader takes RMC's mode indicator (a dead-reckoning, manual or simulated position is no fix), GGA's quality 6-8, GNS, ZDA and NavIC. **Cable = NMEA out** passes only whole lines with a right checksum and at most 82 characters, can rewrite RMC/GGA/GLL/VTG/ZDA as `GP` for old programs (NMEA talker), and adds the radio's own sentences for a chart plotter or navigator: APRS stations and 406 MHz beacons as waypoints (`$GPWPL`, or Kenwood's `$PKWDWPL` as the TH-D74 / TM-D710 give them; NMEA waypoints), DSC calls as `$CDDSC` as a marine radio gives them, and the GO TO destination as `$GPRMB`. `tests/gps_test.c`, `tests/nmea_gen_test.c`, `tests/nmeaout_test.sh`.
- **AIS from a receiver on the cable.** The radio can't hear AIS itself, but with Cable = NMEA out it reads the `!AIVDM` sentences of an AIS receiver on the cable (dAISy, the APRS LoRa+ MAPRS transponder...): messages 1-3, 5, 14, 18, 19, 21, 24. Ships go to the APRS list and map by MMSI with name, speed and course (the nearest 8), an active AIS-SART, MOB or EPIRB-AIS opens the alert window, and Settings > Scan & more > AIS alarm (CPA 0.5 / 1 / 2 nm within 20 minutes) warns of a collision risk. `tests/ais_test.c` (gpsd's AIVDM examples), `tests/aisin_test.sh`.
- **Distress beacons** (MARINE): Cospas-Sarsat 406 MHz EPIRB, ELT and PLB (first generation) from the FM discriminator, as the APRS LoRa+ app decodes them: on 406.031 MHz (P1/P2: .025 / .037), both BCH codes checked (two doubtful bits fixed in each), the list (an alert in red, a self-test in grey), the beacon's card (Hex ID, protocol, MMSI or serial, position, distance and bearing from you, OK: GO TO) and *: 121.5 MHz homing with a large signal bar and its peak. On the PC (`tests/b406_test.c`) 37 of 40 bursts at C/N 10 dB with the beacon's clock 1 % off; not yet tried with a real beacon (its self-test will tell). The radio never transmits in 406.0-406.1 MHz.
- **Marine DSC** (MARINE): Digital Selective Calling on VHF channel 70 (156.525 MHz, ITU-R M.493), receive only, as the APRS LoRa+ app decodes it: 1200 baud FSK correlated tone by tone, each against its own level (FM pre-emphasis does not matter), the phasing, and each symbol's two copies (DX and RX) weighed together. The list shows the calls heard (distress in red, urgency in orange, safety in yellow) and a call's card who called, who it is about, the nature of distress, the position with distance and bearing, the time, the channel proposed and GO TO. A distress alert, relay or acknowledgement, or an urgency call, opens the alert window wherever you are; a call with a position goes to the APRS list as a ship (its MMSI). PTT does nothing in the app (channel 70 is DSC only and this is not a marine radio). **Your MMSIs** (up to two, # in the app): a call to one of them, or an area call over where you are, opens the alert window as *DSC CALL FOR YOU*. **Listening on the channel**: # on a call or in its alert tunes the radio to the channel it proposes (16 for distress and urgency without one), to listen: Back, or 5 minutes without a signal, brings it back to channel 70. With **Auto channel** on (*) it goes there by itself for a call for you and for a distress, as a marine radio does. Receive only: no acknowledgement is sent, and PTT stays off there too. The radio has one receiver: stay on channel 70 not to miss a call (one lasts less than half a second). `tests/dsc_test.c` (calls built as M.493 sends them, over the air with noise, pre-emphasis, clock errors and a burst on the DX copy: every call heard up to a noise sigma of 0.15, nothing taken from 40 s of noise), `tests/dscapp_test.sh`.
- **Alert window**, as the APRS LoRa+ app, plotter and Display: an APRS station in emergency or a 406 MHz distress beacon opens a window over any screen (who, how far and which way, where, when); OK: GO TO, *: its card, Back: close; its chime again every 10 s for a minute; the same one closed stays quiet for 10 minutes.
- **APRS map** with the 406 MHz beacons heard on it (the coastline was taken out of this fork for flash).
- **IMAGES and MARINE**: two home tiles that gather apps. IMAGES: SSTV (receive and send) and SSDV; MARINE: Marine DSC, the distress beacons (406 MHz, 121.5 homing) and AIS ships (from a receiver on the cable). SSTV, SSDV and the beacon receiver run only inside their apps, never two at once, so they share one 2 KB buffer (`src/imgmem.h`): about 2.9 KB of RAM back for the stack.
- **DV**: a home tile in P25's place with the digital voice apps (P25 trunking, Reflectors, WIRES-X, DMR check), and two lists on SK1: Channel → FM → Analog (AM, SSB, CW) → DV (DMR, D-STAR, C4FM, P25, NXDN 4800 / 9600, M17; the last one picked comes up lit) → Channel. M17's Codec 2 decoder, D-STAR's MBE coder and P25's frame bits run one at a time and share one block (`src/dvmem.h`): about 8.2 KB of RAM back for the stack.
- **Digital voice audio**: frame repeat also in DMR (the rules NXDN and C4FM use) and M17 (a frame lost to noise, or never seen, plays the last good one again, quieter each time); a voice band filter (250 Hz – 3.5 kHz); a slow level match so every mode and talker sounds about as loud (±6 dB); the gain glides over each frame and a soft limiter rounds the peaks; the start margin grows after a gap in a call (40 to 120 ms), so a late decoder gives one pause instead of a stutter. `tests/voice_test.c`.
- **Mode CW (A1A)**, experimental: SK1, Analog list. Receives as SSB 700 Hz below the dial with the Morse decoder's text on the home card; transmits the carrier itself, keyed with 5 ms soft edges, PTT as a straight key (0.8 s semi break-in), and the Morse app, CW beacon and fox in A1A. Only in the band plan's CW segments, never the beacon segments. To be checked on the bench before the air.
- **Analog receive** (experimental): SSB and AM filters of 1.7 / 2.5 / 3.0 kHz (they were fixed at 1.7: muffled), FM narrow at 6.25 kHz, smoother SSB gain control, and RX DSP: the analog audio through the processor with a voice filter and even level, a 700 Hz CW filter, an automatic notch for whistles and noise reduction (`src/adsp.c`). Off by default.
- **MESSAGES**: an envelope tile with a red badge for the new ones. Inbox: every text received in one list, newest first (APRS messages and bulletins, POCSAG and FLEX pages, DMR and WaveX texts, D-STAR and M17 text messages); # opens one in its own app. The tile also gathers APRS messages, the Pager and Text.
- **No games**: Snake, Tetris, Flappy and Pac-Man taken out of this fork. A radio for field and emergency work keeps its battery, its processor time and its screen for the radio. About 8.4 KB of flash and 1.2 KB of RAM back (the RAM goes to the stack). The website's app-hiding bits for the apps after it are kept.
- **FM radio, more RDS**: the programme type (RDS in Europe and Asia, RBDS in the Americas), TP and TA (a note when traffic news starts, also another network's through EON with its frequency), RadioText+ (artist and title), the clock time (the radio's clock when there is no GPS time; Clock says "From FM radio (RDS)"), and the alternative frequencies: with the signal weak for 4 s the radio tries each AF and moves to a stronger one carrying the same station (PI checked). 50 µs de-emphasis outside the Americas (it was 75 µs everywhere). `src/rds.c`, `tests/rds_test.c`.
- **SSB step**: SSB tunes by Settings > Channel > SSB step (10 Hz to start, 100 Hz or 1 kHz) and shows to 10 Hz, labelled USB (LSB below 10 MHz: the usual side, not a filter). (The 10/8/6/4 m calling channels, the HF/6m preamp offset, the CB app and 27 MHz turning to AM by itself were taken out of this fork.)
- **Debug log on the cable** (Settings > Cable = Debug log): what the radio is doing as text lines, 115200 8N1, for any serial terminal or the PC page: tuning, transmit with its power, signals and their level, the caller, and once a second the counts of the mode's decoder (frames, voice, what the error correction caught or refused, 4FSK syncs found and lost), APRS, pager, 406 MHz and SSTV. Written only as fast as the UART takes it, so nothing waits. The last 2 KB are kept in RAM: they come first, and with Cable = Network they are at `http://10.73.0.1/log`.
- **Status bar**: an envelope while something is unread (an APRS message, a text, a page; it goes when its app is opened); the battery in the APRS LoRa+ tracker's colours (green from 50 %, yellow 30-50, orange 15-30, red below); the signal bars in the S-meter's colours and following the signal as it changes (grey when the tone or code keeps it muted); transmitting, red bars by the power going out (Low about 1 W: 1, Mid about 5 W: 3, High: 4), the channel's own power level included, also in the S-meter and its "TX Low / Mid / High".
- **The APRS+ logo at start-up**: the start-up screen shows the APRS+ logo over *WaveX+* (`assets/aprsplus-logo.png`, made for the panel by `tools/make_logo.py`: 163x196 in the panel's RGB565 with error diffusion, only the lit spans kept, 45 KB of flash). A picture of your own put in by the PC page still takes its place.
- **M17 voice no longer overruns the stack.** Codec 2's frame synthesis kept 5.6 KB of arrays on the stack: with what calls it, 7.7 KB, where this firmware has 4.3 KB (the original WaveX has more RAM to spare). The arrays now use the AMBE codec's state, idle while M17 plays. Also: Radio check's lines 64 characters (they were 96, 1.1 KB of stack), the KISS queue to the PC 512 bytes, D-STAR's D-PRS buffers shared. `tools/stack_depth.sh` adds up the deepest call chain from GCC's call graphs against the free stack: 3.8 KB needed with the deepest interrupt, 4.3 KB free.
- **2 KB more RAM for the stack**: the 209 DCS code names (Settings > DCS) were built in RAM at start; they are now a table in flash.

### From this fork, now in WaveX

In 1.5, each in WaveX's own way: satellites, weather (SAME, NOAA, APRS weather), VOR, SSDV images, the tone finder, the CW beacon, fox and ARTS, the APRS group watch with man down (without EAI by message), APRS by satellite and QSY, the scope, repeaters with their mode, DMR roaming, audio settings that say RX or TX, the P25 receiver (integrate and dump, soft Golay), the 50 % duty cycle, no 406.0-406.1 MHz and 470 MHz top, the IARU region for automatic sends, APRS+ themes, LED patterns, screens without flicker, the signal path at -O2, and SSTV kept in FM. In 1.3: the APRS rebuild (FX.25, IL2P, messages, symbols, digipeater), the GPS screen, the compass with GO TO, the S-meter and the scan fix.

`make test` runs the tests on the PC. Details: [docs/aprsplus](docs/aprsplus/README.md), [docs/FEATURES.md](docs/FEATURES.md).

[![PayPal](https://img.shields.io/badge/PayPal-donate-00457C?logo=paypal&logoColor=white)](https://paypal.me/ea7jrs) APRS+ is free; a donation to EA7JRS helps with test radios.

## New in 1.5

- 📶 **DMR with Baofeng's own firmware and the other makes** ([#75](https://github.com/uv32-wavex/wavex-dm32/issues/75)): private call requests, radio checks (ETSI and Motorola forms) and call alerts are answered, confirmed data is acknowledged, and Motorola TMS texts are read and acknowledged. New in Settings > DMR & digital: **DMR replies** (On; the radio only ever answers its own ID) and **Text format**: Standard (what Anytone, TYT and Baofeng's own firmware send), ETSI or Motorola. Texts between WaveX radios work as before.
- 🚓 **A new P25 receiver** (EA7JRS, [#85](https://github.com/uv32-wavex/wavex-dm32/pull/85)): integrate-and-dump C4FM, soft-decision Golay and a NID flywheel, for weak and fading signals. Scan passes encrypted calls, and encrypted voice is muted instead of played as noise.
- 🔀 **DMR roaming from Settings** (EA7JRS, [#77](https://github.com/uv32-wavex/wavex-dm32/pull/77)): Roaming On or Keep TG, Roam below, Roam after, and Roam now on a key; the card goes back to the channel's talk group after a call. **dPMR** shows the caller's and the called ID ([#83](https://github.com/uv32-wavex/wavex-dm32/issues/83)).
- 🖼 **SSTV transmit:** IMAGES > SSTV's send page (**#** on the receive page) sends your start-up picture or a test card in Robot 36/72, Martin M1/M2 or Scottie S1/S2, with your callsign in a bar and in Morse after it (FM, ham bands only, never the satellite sub-bands). Pictures now start from their VIS code, and SSTV keeps the radio in FM while it is open (EA7JRS, [#90](https://github.com/uv32-wavex/wavex-dm32/pull/90)).
- 📟 **FLEX pager** (1600 bps, as P2000) beside POCSAG, with a capcode filter and the Pager mode and Page alert settings (remko janse, [#60](https://github.com/uv32-wavex/wavex-dm32/pull/60)). **FM radio presets**: 10 of them, **#** saves, **\*** lists (remko janse, [#65](https://github.com/uv32-wavex/wavex-dm32/pull/65)). RDS names show on weaker stations too.
- 🌦 **Weather** (EA7JRS, [#56](https://github.com/uv32-wavex/wavex-dm32/pull/56)): NOAA SAME alerts decoded, only for your counties if you set them (up to four), the seven NOAA channels with an S-meter each, and APRS weather stations nearest first.
- 🛰 **Satellites** (EA7JRS, [#48](https://github.com/uv32-wavex/wavex-dm32/pull/48)): sorted by the next pass, the pass to the second, sky and pointing pages, Doppler on both links. APRS through the ISS (145.825, [#52](https://github.com/uv32-wavex/wavex-dm32/pull/52)) and APRS QSY ([#70](https://github.com/uv32-wavex/wavex-dm32/pull/70)).
- 📍 **APRS group watch** (EA7JRS, [#71](https://github.com/uv32-wavex/wavex-dm32/pull/71)): who in your group is in range, a radar, ping and poll, man down and an emergency signal; a My beacon page; a Packet sound setting; APRS+ themes ([#58](https://github.com/uv32-wavex/wavex-dm32/pull/58)).
- 📈 **Scope** (EA7JRS, [#53](https://github.com/uv32-wavex/wavex-dm32/pull/53)): a frequency scale, a marker, S units, peak hold and the noise floor. **Hunt** keeps the six strongest signals it found (**1**-**6** listens, **\*** clears).
- 🧭 **More tools** (EA7JRS): VOR (the nearest VORs, tune one, check its ident, your radial from the GPS, [#54](https://github.com/uv32-wavex/wavex-dm32/pull/54)), SSDV images in FSK ([#68](https://github.com/uv32-wavex/wavex-dm32/pull/68)), a CTCSS and DCS tone finder ([#45](https://github.com/uv32-wavex/wavex-dm32/pull/45)), a CW beacon, a fox and ARTS in the Morse app ([#44](https://github.com/uv32-wavex/wavex-dm32/pull/44), [#72](https://github.com/uv32-wavex/wavex-dm32/pull/72)), repeaters with their mode ([#69](https://github.com/uv32-wavex/wavex-dm32/pull/69)). Waypoints now show an arrow, distance and bearing.
- 🎚 **Audio settings that say RX or TX** (EA7JRS, [#78](https://github.com/uv32-wavex/wavex-dm32/pull/78), [#76](https://github.com/uv32-wavex/wavex-dm32/issues/76)): Mic TX for FM and for the digital modes, FM RX gain, digital RX AGC and RX gain, and a mic meter while you talk. **Roger**: Off, On, Long, Low or Melody, with a Roger level.
- 📡 **Transmit:** High power starts at Full, as on Baofeng's firmware (5 W is the other choice). Never on 406.0-406.1 MHz (the emergency beacons' band); the factory range tops out at 470 MHz. What the radio sends by itself (beacons, the CW fox, ARTS, frames from the PC) keeps a 50 % duty limit over 6 minutes and follows your IARU region; PTT is never held back (EA7JRS, [#86](https://github.com/uv32-wavex/wavex-dm32/pull/86), [#50](https://github.com/uv32-wavex/wavex-dm32/pull/50)). **Freq trim** in 0.1 ppm steps ([#67](https://github.com/uv32-wavex/wavex-dm32/issues/67)).
- 🎨 **Outdoor theme** (black, with a bright yellow bar, [#75](https://github.com/uv32-wavex/wavex-dm32/issues/75)), LED patterns ([#57](https://github.com/uv32-wavex/wavex-dm32/pull/57)), screens drawn without flicker (EA7JRS, [#80](https://github.com/uv32-wavex/wavex-dm32/pull/80), [#74](https://github.com/uv32-wavex/wavex-dm32/issues/74)), Settings rows in one size, and a ring round the selected app (Eric, [#93](https://github.com/uv32-wavex/wavex-dm32/pull/93)). Time zone: **#** opens the UTC offset.
- 🔑 A key held for Key lock also unlocks. The Call app keeps P1, P2, Back and OK while it transmits, and hands-free talk ends after 3 minutes when no TX limit is set. The GPS app turns the GPS on and off with **\***.
- 🛠 `make demo` builds the browser emulator and serves it on your computer (Eric, [#51](https://github.com/uv32-wavex/wavex-dm32/pull/51)).
- ⏸ **VOX is not in 1.5.** It is being rebuilt on the microphone level Baofeng's firmware reads; a VOX level kept from 1.4 is turned off. dPMR, SSB and AM stay receive only.
- 🧰 **New on the website:** the [WaveX CPS](https://wavexradio.com/dm32/cps) (beta), with zones and channels, repeaters, satellites, contacts and IDs, settings, Studio and live tools in one place; the classic [My radio](https://wavexradio.com/dm32/radio) page is still there. The [WaveX Channel Manager 1.2.2 beta](https://wavexradio.com/dm32/manager) reads and writes 1.5's settings.

## New in 1.4

- 🔄 **Updated to 1.4.1 (December 12):** the [WaveX Channel Manager](https://wavexradio.com/dm32/manager) (1.2 beta) can read back the radio's repeaters, satellites, start-up picture and DMR ID database, list the radio's own zones (the WaveX zone, the old radio's zones) as the ZONES app shows them, and write only what changed: the radio sends a checksum of each part of its channel memory. Nothing else changes; DMR is exactly as in 1.3.
- 🔊 **P25 sounds clean.** A badly hit voice frame is repeated or muted (the P25 vocoder standard's rules) instead of played as a squawk, and receive audio no longer drops out while the screen updates: a timer interrupt collects it now (reported by Kr on Discord). NXDN, YSF and dPMR get the same repeat and mute.
- 🎙 **Digital transmit keeps up** when the radio is busy: several voice frames are encoded per pass when it falls behind, and P25 builds its next voice unit in the slot interrupt if the queue runs low, so no gaps and no "Transmit stopped (no slots)" in the middle of an over. PTT pressed again while an over is ending starts a new one.
- 📻 **NXDN ignores noise:** a call starts only with a VCALL that passes its CRC (or a whole SACCH superframe), at 4800 and 9600. A minute of noise used to bring about 30 false calls, now none ([uv32 #115](https://github.com/uv32-wavex/wavex-uv32/issues/115)).
- 📡 **YSF through hotspots and repeaters:** sent at the standard wide deviation with a lead-in preamble, so MMDVM / WPSD hotspots decode it and your callsign shows (W4PFI, [#63](https://github.com/uv32-wavex/wavex-dm32/pull/63)).
- 🌍 **Tools > Reflectors** (EA7JRS, [#59](https://github.com/uv32-wavex/wavex-dm32/pull/59)): link and unlink reflectors through Pi-Star / MMDVMHost hotspots and repeater gateways. D-STAR (REF / XRF / DCS from a list; Route: Gateway now sends the repeater header MMDVMHost needs), M17, P25 and NXDN talk groups, the YSF DG-ID, and the DMR parrot and unlink.
- ✈️ **Air band:** between 108 and 136 MHz the radio always listens in AM, whatever the mode (a VFO left on NXDN ran the NXDN decoder there). **HUNT** picks a signal's mode only from frames it can decode, otherwise FM.
- 🧰 **Settings > Decoders** no longer stops P25 receive (or NXDN, YSF, M17, D-STAR and dPMR; reported by Kr). The **APRS app** listens in FM on the APRS frequency even when the VFO was on DMR. A channel made from the VFO keeps the VFO's mode.
- 📶 **DMR is exactly as in 1.3.**
- 🛠 `tools/build-csky-toolchain.sh` makes its folders and downloads the sources it needs.

## New in 1.3

- 📶 **DMR on the newer DM-32 (01.050 radios, "RF section B" in Radio check) works.** Those radios have a different RF chip, and WaveX fed its receive audio to the DMR chip the classic radios' way; 1.3 does it the way Baofeng's own 01.050 firmware does, and only listens to the channel's colour code there, as the stock firmware does. Side by side, every radio hears every other at once ([#11](https://github.com/uv32-wavex/wavex-dm32/issues/11), [#31](https://github.com/uv32-wavex/wavex-dm32/issues/31)).
- 📶 **DMR after a call or your own transmission:** the receiver lets go of the last sender's timing on its own, so the next caller is heard (the "silent until I change the time slot" problem on simplex hotspots). Watchdogs restart a transmission or a receiver that stalls.
- 🗂 **Channel mode:** tick zones with **0** in ZONES and Up / Down and the knob run through them as one list; Scan > My zones scans them. Hold **SK1**: from the VFO back to the channels, or on a channel to the next ticked zone.
- 📍 **APRS rebuilt** (EA7JRS, [#42](https://github.com/uv32-wavex/wavex-dm32/pull/42)): messages with acks, every position format read, symbols (pick yours: APRS > 9 Setup > Symbol), station cards, SmartBeaconing profiles, FX.25 and IL2P, a fill-in digipeater (off by default).
- 🧭 **GPS** (EA7JRS): the fix expires, satellites and signals, 2D / 3D and HDOP, a compass page with GO TO and magnetic variation, great-circle distances ([#38](https://github.com/uv32-wavex/wavex-dm32/pull/38), [#40](https://github.com/uv32-wavex/wavex-dm32/pull/40), [#41](https://github.com/uv32-wavex/wavex-dm32/pull/41)). **S-meter** to S9+60 ([#39](https://github.com/uv32-wavex/wavex-dm32/pull/39)).
- 🖼 **SSTV receive**, **POCSAG from the flat audio** (512 / 1200 / 2400) and a **computer page** over the cable with the pager history, APRS map, SSTV pictures and audio (Jlecouffe, [#32](https://github.com/uv32-wavex/wavex-dm32/pull/32), [#33](https://github.com/uv32-wavex/wavex-dm32/pull/33), [#36](https://github.com/uv32-wavex/wavex-dm32/pull/36)).
- 🔎 **Scan** moves on from a digital channel when the call ends ([#37](https://github.com/uv32-wavex/wavex-dm32/issues/37), [#43](https://github.com/uv32-wavex/wavex-dm32/pull/43)); leave a channel out of scans for good (**\*** twice while scanning, or **4** in the channel list).
- 🎚 **CTCSS and DCS** each with its own Receive and Transmit; tones and codes from the RF chip with your radio's calibrated levels, as Baofeng's firmware sends them; the DCS turn-off code at the end.
- 📻 **AM** on the VFO and in dual watch (side B listens in AM when that channel is AM, [#35](https://github.com/uv32-wavex/wavex-dm32/issues/35)); dual watch stays on after power-off ([#30](https://github.com/uv32-wavex/wavex-dm32/issues/30)); a UTC offset ([#29](https://github.com/uv32-wavex/wavex-dm32/issues/29)); FM broadcast station name ([#34](https://github.com/uv32-wavex/wavex-dm32/issues/34)); your own talk group names.
- 🧹 **The VFO starts clean:** a typed frequency no longer carries the last repeater's offset and tone (a message says what was turned off). A signal muted by the tone or code shows a grey meter and "no tone".
- 🛠 **Tools > DMR check** shows what the DMR modem received and sent, for DMR bug reports. A crash now shows a "WaveX stopped" screen instead of going dark.
- 📖 **[User guide](docs/GUIDE.md)**: every key, mode and app, with pictures.

## New in 1.2

- 🔊 **FM receive with no audio, fixed.** On many radios FM only played with dual watch, scan or an app open: with Text alerts on, the receiver stayed in a texts-only mode.
- 🔇 **Squelch:** it could stay open at every level since 1.1.2. Only the noise reading opens it now; the signal level only keeps it open, counted from your radio's own quiet reading. New installs start at SQ 4; a squelch set with P1/P2 stays after power-off.
- 📶 **DMR:** no more getting stuck "in call" after the first call.
- 🎙 **VOX** could hold the transmitter on (newer 01.050 radios): it listens to the mic now, PTT takes over, a 60 s limit, and "VOX TX" on the home screen.
- 📻 **YSF, NXDN, P25, M17, D-STAR:** the carrier drops as soon as PTT is released.
- 👀 **Dual watch** no longer flashes between the sides, and PTT no longer turns it off. The battery saver no longer leaves the radio deaf.
- 🎛 **SK1 goes through every mode again**, and YSF / D-STAR channels no longer show as DMR.
- 🗂 **Per channel:** squelch, power, AM / SSB receive and a DMR receive talk group list. **Zones:** delete your own (\* twice), copy an old radio zone into yours (5), 250 nearest repeaters (was 32), and Settings > Zones & region (hide zones, 27 time zones, APRS frequency and path, CB regions).
- 💡 Type a channel number to jump to it; an LED setting with a standby blink; a Green theme; the radio's ID in Settings > About; an APRS map; DAPNET 439.9875 and your own frequency in the Pager.
- 🌐 **Website:** the voice codec from every Baofeng DM-32 firmware (01.032 to 01.050); backup **Restore** and the radio's ID on the backup page; more CSV layouts and zone splitting in the zone editor; your own contacts in the DMR ID database; a [usage guide](https://wavexradio.com/dm32/guide).
- 🔑 **Install without the keys (beta):** the installer can also load WaveX through the radio's boot ROM, as RadioFoundry's installer does: pick **No keys**, leave the radio off, click Connect and install, then switch it on. It checks it's a DM-32 before writing anything and never writes Baofeng's bootloader. Update mode (PTT + SK1) stays the usual way, and its first answer no longer fails when the cable still holds the radio's power-on bytes.
- 🟥 The installer and the builder now ask you to tick that WaveX is still being worked on and has bugs.

## New in 1.1.2

- 🔌 **Cable link fixed.** Sending settings, channels, zones, repeaters or a boot picture from the website failed on most radios ("the radio didn't answer", 0 bytes back) while reading worked. The radio threw away long messages from the PC part-way through. That's fixed, on any cable. Also: holding PTT for more than about 51 seconds could let go for a moment.
- 🌐 **Website and installer:** the DM-32 pages now pick the cable's port the same way the UV-32 pages do (Chrome's list, every time), and a connected page lets go of the cable when you switch to another window, so it no longer blocks the installer.
- 🚓 **P25 transmit fixed:** the robotic voice is gone (a faster voice encoder; louder, limited mic). P25 receive no longer clicks on a damaged frame.
- 📶 **DMR fixes:** bursts were cut short; newer 01.050 radios didn't key their amplifier on DMR; calls were sometimes muted as "Encrypted (no key)"; the radio could stop hearing a station after transmitting; a call could be cut short.
- ⌨️ Hold Back unlocks the keys from any screen; a quick SK1 press does its own action even when an SK1 hold action is set.
- ⚠️ **Known issue:** DMR from a classic DM-32 (01.049) to a newer 01.050 radio isn't heard yet; the other way works. Being worked on.

> **"Windows wouldn't open that port"?** Another program has the cable. Quit **SignalRGB** (it takes serial ports for itself) and other RGB lighting software, CHIRP, the Baofeng software and 3D printer software such as Cura, close other WaveX tabs, then unplug the cable, plug it back in and connect again.

## New in 1.1.1

- 📻 **Newer DM-32s with Baofeng firmware 01.050** (DM32.NRFB, FD6818B radio chip) are supported. WaveX finds the chip at every start and sets it up by itself, so there is one firmware for both. On these radios the squelch never closed and the signal meter read about 36 dB high; both are fixed and checked on a 01.050 radio. To go back to stock on one of them, use Baofeng's 01.050 file.
- 🔌 **Cable link:** the cable port is set up only while its line is quiet and from the radio's real clock, so the website can always reach the radio. Tools → Radio check shows the bytes heard on the cable.
- 🌐 Website: the DM-32 pages no longer stop with an error right after reading the radio, and the installer takes the voice codec from Baofeng's 01.048, 01.049 or 01.050 file.

## New in 1.1

- 🗂 **4,000 channels in 128 zones** stored on the radio. Edit, add, delete and move channels on the radio, or import CHIRP/CSV at [wavexradio.com/dm32/zones](https://wavexradio.com/dm32/zones).
- 🔎 **Find any channel** by name across every zone; **priority channel**; **scan all zones**.
- 🔁 **Any repeater offset** (±600 kHz, 1.6, 3, 5, 7.6, 12 MHz or a custom one) and **any DMR talk group** (type it in the Call app and press Group).
- ⌨️ **Programmable keys**: SK1 short press, and SK1 / SK2 / P1 / P2 held.
- 📍 **GPS track logger** with GPX export, **NOAA weather alert** (1050 Hz), **satellite pass alarm**, **sleep timer**.
- 🏷 Talker alias send, battery saver, watchdog and crash log, antenna check, VOR ident, frequency counter (experimental).

## Why

The DM-32 has a colour screen, GPS, a DMR baseband and a fast processor, and the stock firmware uses a fraction of it. WaveX is written from scratch in C for the radio's C-SKY CK803S, with its own UI, its own radio logic and its own digital modes.

## Highlights

| | |
|---|---|
| 📱 **Phone-style apps** | The WaveX look from the UV-32: home card, app grid and a dock (Call, Text, Radio, Settings). 8 themes plus Auto, brightness, dimming, your own boot picture and sound. |
| 📞 **Call app** | Private DMR calls like a phone: keypad, ringing, answer and decline, recents and redial. Call sign and name from the DMR ID database, with distance and direction. |
| 📶 **DMR** | Tier II voice, talkgroups, contacts, talker alias, roaming, emergency, call alert, radio check, Tier III trunking receive, privacy with your own keys. Answers the radio checks, call alerts and texts of Baofeng's own firmware and the other makes. |
| 🚓 **P25 and trunking** | P25 Phase 1 receive and conventional transmit; P25 trunking receive follows the control channel and its alternates, with talkgroup hold and lockout. |
| 🔀 **More digital modes** | NXDN 4800/9600 with trunking receive, Yaesu System Fusion with **WIRES-X room control** (room lists, FCS rooms by number), M17 (Codec 2), D-STAR, reflector linking through hotspots. |
| 📡 **Repeaters near you** | Type your ZIP code at [wavexradio.com/dm32/repeaters](https://wavexradio.com/dm32/repeaters): the repeaters around you go into the radio, and it shows the nearest by GPS with offset, tone, distance and direction. No reflash. |
| 🛰 **Satellites** | Fresh orbits from the website; the radio works out the passes to the second, points you and follows Doppler on both links. APRS through the ISS. |
| 🧰 **WaveX CPS** | Plug in the cable and open [wavexradio.com/dm32/cps](https://wavexradio.com/dm32/cps): zones and channels (import from CHIRP), repeaters, satellites, contacts and the DMR ID database, settings, Studio and live tools, all without reinstalling. The classic [My radio](https://wavexradio.com/dm32/radio) page is still there, and the [Channel Manager](https://wavexradio.com/dm32/manager) works offline. |
| 🌐 **Network on the cable** | The radio as a live web page at 10.73.0.1 over the programming cable, and rigctld on port 4532 for ham programs. Also MMDVM hotspot, KISS TNC and CAT. |
| 📍 **GPS, APRS, waypoints** | Position, grid, compass, APRS with smart beaconing, waypoints with distance and direction, Share GPS over DMR. |
| 📈 **Scope, signal graph, hunt** | Spectrum scope with waterfall, marker, S units and peak hold, needle S-meter, signal graph, fox hunt with mode detection and a list of what it found, tone finder, VOR. |
| 📻 **Analog and extras** | FM with CTCSS/DCS, roger, 1750 Hz, air band receive (AM), wide receive to 1300 MHz, broadcast FM with RDS and presets, NOAA weather with SAME alerts, POCSAG and FLEX pagers, SSTV send and receive, SSDV, Morse with a CW beacon and fox. |

Full list: **[docs/FEATURES.md](docs/FEATURES.md)**

<div align="center">
<img src="screenshots/call.png" width="200"> <img src="screenshots/p25.png" width="200"> <img src="screenshots/repeat.png" width="200"> <img src="screenshots/wiresx.png" width="200">
</div>

## Install it in 5 minutes

You need: a DM-32 (DM-32UV), its USB programming cable (two-pin K-plug), and **Chrome or Edge on a computer** (they support Web Serial).

1. **Back up first:** run the [backup page](https://wavexradio.com/dm32/backup) once, with the radio on Baofeng's firmware.
2. Close Baofeng's CPS and CHIRP.
3. **Update mode:** radio off, cable in, then hold **PTT** and **SK1** while turning it on, until the green light shows. (Or, new in 1.2 and still beta: pick **No keys** in the installer, leave the radio off and switch it on after clicking Connect and install.)
4. Open **[the web installer](https://wavexradio.com/dm32/flash)** and click **Get the free codec** for digital voice (any Baofeng version works, 01.032 to 01.050; or pick your own Baofeng file).
5. Click **Connect and install** and choose the cable's port. About 1 to 2 minutes; the radio restarts into WaveX.

**Then make it yours:** turn the radio on normally with the cable in and open the [WaveX CPS](https://wavexradio.com/dm32/cps) for channels, repeaters, satellites, settings and Studio (or the classic [My radio](https://wavexradio.com/dm32/radio) page).

Offline: `firmware/wavex-dm32-1.5-installer.html` is the same installer as one file. Every version, each with its installer, firmware, source and SHA-256 checksums: [wavexradio.com/dm32/releases](https://wavexradio.com/dm32/releases).

**The voice codec:** WaveX does not contain Baofeng's voice codec. The installer takes it from Baofeng's own free DM-32 firmware on your computer and writes it to its own slot on the radio.

## Build from source

```sh
sh tools/build-csky-toolchain.sh     # C-SKY GCC, installs to ~/tc
make                                 # -> build/wavex-dm32.bin
python3 tools/make_flasher.py 1.5    # -> build/wavex-dm32-installer.html
make sim                             # desktop simulator
make test                            # the tests on the PC
sh wasm/build.sh                     # the browser emulator on wavexradio.com
make demo                            # the browser emulator, served on your computer
```

`src/` builds byte-for-byte into `firmware/wavex-dm32-1.5.bin`. Personal builds: `make EXTRA=-DWAVEX_MINE` adds your own channel list as a zone; make `src/mine.h` from a CHIRP .csv with `tools/gen_mine.py` (it is never part of this repository).

## Status

| | |
|---|---|
| ✅ Confirmed on a real radio | Install with the WaveX installer, receive, transmit, screen, keys and apps, repeaters and satellites sent from the website, app hiding from the builder |
| 🧪 Tested in an emulator or on the bench only (feedback welcome) | Going back to stock from WaveX, WIRES-X room control on air, the network page and rigctld with real ham programs, P25/NXDN trunking on a live system |

If you try something from the second row, please [open an issue](../../issues/new) with what happened.

## Legal and safety

- **By default, transmit is locked in the firmware** to the amateur bands of your IARU region (144–148 MHz, 420–450 MHz at most; never PMR446). Everything else is receive-only. A build can instead be **listen only**, or, after the user accepts a disclaimer, use the radio's factory range.
- No trunked transmit, no encrypted transmit on P25/NXDN, no encryption on ham bands, no 220 MHz or CB transmit, and never on 406.0-406.1 MHz (the emergency beacons' band) in any build.
- What the radio sends by itself (APRS beacons, the CW beacon and fox, ARTS, frames from the PC) waits when it has been on the air for half of the last 6 minutes, and follows your IARU region. PTT is never held back.
- You need an **amateur licence**. This fork has no GMRS, MURS, PMR446 or dPMR: they are not amateur services. Check your own country's rules.
- No warranty. Not affiliated with or endorsed by Baofeng. Baofeng is a trademark of its owner.

## Community and support

- **[💬 Discord](https://wavexradio.com/discord)**: live help, setups, feature ideas and release news.
- **[🗺 Roadmap](https://wavexradio.com/roadmap)**: see what's being built and vote on what comes next.
- **[☕ Ko-fi](https://ko-fi.com/wavexradio)**: WaveX is free and stays free. Tips pay for test radios and hosting.

## Contributors

Thanks to **Manuel EA7JRS** (APRS, GPS, compass, S-meter, scan, distances, reflectors; in 1.5 the P25 receiver, roaming, weather and SAME, satellites, scope, VOR, SSDV, the tone finder, CW beacon, fox and ARTS, APRS group watch, LED patterns, the audio settings and the transmit limits), **Jlecouffe** (SSTV, POCSAG, the computer page), **W4PFI** (YSF through hotspots), **remko janse** (the FLEX pager and FM radio presets) and **Eric** (the local demo and the Apps screen) for their pull requests, and to everyone who tested and reported on Discord and GitHub.

## License

GPL-3.0, see [LICENSE](LICENSE). Parts: the P25 IMBE vocoder by Pavel Yazev (GPL), the MBE 2400 front end and Golay code from Radio Foundry (MIT, notices kept in the files), Codec 2 (LGPL), SSTV receive ported from PicoSSTV by Jonathan P Dawson (MIT, notice in `src/sstv.c`). D-STAR and YSF follow the JARL and Yaesu specifications, with DM32-nxdn-p25 by lyra XE1POC (GPL-3.0) and MMDVMHost as references for the frame details (D-STAR header interleave and bit orders, YSF framing; noted in `src/dstar.c` and `src/ysf.c`). The installer's no-keys way is ported from RadioFoundry's web flasher and carries its universal loader (MIT, the notice is in `tools/flasher-template.html`). Reflector lists: D-STAR from DStarGateway's DStar_Hosts.json (G4KLX), M17 from the M17 Project's host files (reflector data by DVRef, CC BY 4.0); see `src/dstar_refl.h` and `src/m17_refl.h`. Voice frame repeat and mute follow the P25 vocoder standard (TIA-102.BABA). FLEX is written from multimon-ng's FLEX decoder (GPL). SSDV follows Philip Heron's ssdv (GPL-3.0) and RadioLib's SSDVClient (MIT); its Reed-Solomon code is Phil Karn's (KA9Q, LGPL; the notice is in `src/rs8.c`). The VOR list is from OurAirports (public domain), the SSTV transmit timings from N7CXI's mode specifications.

<div align="center">

⭐ **If WaveX is useful to you, a star helps other DM-32 owners find it.**

[💬 Join the Discord](https://wavexradio.com/discord) · [☕ Buy us a coffee](https://ko-fi.com/wavexradio)

</div>
