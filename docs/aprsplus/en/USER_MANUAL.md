# WAVE-X+ 2.0.0 for the Baofeng DM-32: user manual

*Firmware WAVE-X+ 2.0.0 (WaveX 1.5 + APRS+). Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

[Español](../es/MANUAL_USUARIO.md) · [Specifications](SPECIFICATIONS.md) · [Functions](FUNCTIONS.md) · [Index](../README.md)

> **Before you start.** Back up the radio while it still runs Baofeng's firmware ([backup page](https://wavexradio.com/dm32/backup)). The DM-32 can always go back to stock. Transmitting needs the right licence. You use this firmware at your own risk. Most APRS+ functions are tested on the PC but **not yet on a radio**.

## Contents

1. [Install](#1-install)
2. [Keys and home screen](#2-keys-and-home-screen)
3. [The apps](#3-the-apps)
4. [Settings](#4-settings)
5. [APRS](#5-aprs)
6. [Group watch, EAI and alerts](#6-group-watch-eai-and-alerts)
7. [GPS, compass and GO TO](#7-gps-compass-and-go-to)
8. [Satellites](#8-satellites)
9. [Satellites with the computer or the APRS LoRa+ Rotor box (CAT)](#9-satellites-with-the-computer-or-the-aprs-lora-rotor-box-cat)
10. [Packet, Winlink and D-RATS](#10-packet-winlink-and-d-rats)
11. [Digital voice and reflectors](#11-digital-voice-and-reflectors)
12. [Distress beacons (406 MHz)](#12-distress-beacons-406-mhz)
13. [Marine DSC](#13-marine-dsc)
14. [Weather](#14-weather)
15. [SSTV and SSDV images](#15-sstv-and-ssdv-images)
16. [Tools](#16-tools)
17. [Transmit limits](#17-transmit-limits)
18. [Troubleshooting](#18-troubleshooting)

---

## 1. Install

1. Download `firmware/wavexplus-dm32-2.0.0-installer.html` from the repository and open it in Chrome or Edge (they have Web Serial).
2. Plug the programming cable into the radio and the computer.
3. Follow the page. The radio's own update mode is never written, so Baofeng's firmware can go back on.

At start-up the radio shows the **WAVE-X+** logo (WaveX and APRS LoRa+ together), *Radio · APRS+ · Data network* and *by EA7JRS*. A picture of your own put in by the PC page takes its place.

<img src="../img/boot.png" width="200" alt="Start-up screen: the WAVE-X+ logo">

## 2. Keys and home screen

| Key | Press | Hold |
|---|---|---|
| PTT | talk | – |
| SK1 | channel → VFO FM → **Analog**: a list (AM, SSB, CW) → **DV**: a list of the digital modes (DMR, D-STAR, C4FM, P25, NXDN 4800, NXDN 9600, M17; the last one picked lit; OK or its digit), then back to the channels | on the VFO: back to the channels |
| SK2 | broadcast FM radio (RDS: name, programme type, TP/TA, artist - title, clock time, AF) | as set in Settings > Keys |
| OK | the apps | – |
| Back | delete a digit | 1.5 s: lock / unlock the keys |
| Up / Down, knob | next channel or VFO step | – |
| P1 / P2 | squelch down / up | as set in Settings > Keys |
| 0-9 | channel number or frequency | – |
| `*` | swap sides A and B | 0.8 s: monitor |
| `#` | scan on / off | – |

<img src="../img/home.png" width="200" alt="Home screen">

The **status bar** at the top shows the clock, the GPS pin (green with a fix), an **envelope** while an APRS message, a text or a page is unread, the **signal bars** in the S-meter's colours (grey when a tone or code mutes the signal; red bars by the output power while transmitting) and the **battery** in colour: green from 50 %, yellow 30-50 %, orange 15-30 %, red below.

### Sides A and B, dual watch

The red **A** or **B** on the home screen is the side on the receiver. `*` swaps the two sides. **Each side is a whole radio of its own**: its channel or VFO frequency, and the VFO's mode (CW too), squelch, step, width, offset and ARS, CTCSS / DCS tones, DMR colour code, slot and talk group, and power. A setting changed on one side stays on that side. The second card shows the other side: its frequency, channel and name, its mode, and what it listens for (tone or code; colour code, slot and talk group on DMR).

**Dual watch** (the DUAL app, `OK`) also listens to the other side. While the side in use is quiet, the radio takes a short look at the other side: every 0.3 s, or every second when the side in use is digital, so its decoder keeps its sync.

- **When the other side is heard**, the radio switches to it completely. Its own decoder, tone or code and squelch are used, and its name shows in orange on top ("B: …"). The second card then shows the side the radio will come back to.
- **Mixed modes work.** One side can be FM and the other DMR, or any other combination. A digital side has 1.5 s to show a call; a carrier with no call (a repeater's idle carrier) is left alone for 5 s.
- **Dual hold** (Settings > Scan & more): how long the other side stays after it goes quiet: *3 s* (to start), *5 s*, *10 s*, *Short* (as WaveX: at once) or *1 s*.
- **Dual TX** (Settings > Scan & more): PTT talks on *Side A* (the side in use, to start), or on the side that is *Heard*, while it is on the receiver.
- **Any key** while the other side is on the receiver brings the side in use back first, and then acts there.

In the DUAL app, `Up` / `Down` pick the other side's channel (or VFO step) and `P1` / `P2` its zone. Dual watch stays on after power-off.

**Channels are kept.**
- A talk group picked in Contacts, or typed in the Call app, while on a DMR channel is called **on that channel**, until another channel is chosen. Before, the radio went to the VFO.
- Recent calls picks the channel of the zone in use on that frequency before the VFO. Its list shows the time, the name and the frequency, and `*` shows a call whole: callsign and name (from the ID database), DMR ID, date and time, frequency, length and level; `#` calls back, `OK` goes there.
- The DMR caller stays on the home card for 5 s after the call ("Last: …"), even after a short one.
- Your APRS message delivered or not: a note on the screen ("Delivered to …" / "Not delivered: …") and a sound (two rising notes, or a low one), unless Msg window is Off or silent.
- Leaving SSTV puts the radio back on the channel or VFO it was on.

## 3. The apps

OK on the home screen. `1`-`9` open a tile, `0` the next page, Back home. The bottom row: CALL, TEXT, RADIO (home), SETUP (Settings).

<img src="../img/apps.png" width="200" alt="Apps, page 1">

| Page | Apps |
|---|---|
| 1 | DV (P25 trunking, Reflectors, WIRES-X, DMR check), SCOPE, SCAN, CONTACTS, ZONES, CHANNELS, RECENT, APRS, SAT |
| 2 | WEATHER, REPEAT, FM, PAGER, DUAL, CLOCK, SIGNALS, HUNT, TOOLS |
| 3 | GPS, IMAGES (SSTV, SSDV), MARINE (DSC, beacons, AIS), MESSAGES |

## 4. Settings

OK, then SETUP (gear). Up/Down pick a row, OK/P2 next value, P1 previous, Back leaves.

| Group | Rows (APRS+ ones in **bold**) |
|---|---|
| Channel | Mode, Squelch, Step, **SSB step** (10 Hz / 100 Hz / 1 kHz), Width, Offset, **ARS**, TX power, **High power** (Full / 5 W; starts at 5 W), TX limit, Busy lock |
| FM | CTCSS, DCS (separate receive and transmit), Roger, **Mic TX**, VOX, MDC ID, **DTMF lead-in** |
| DMR & digital | Color code, Timeslot, Talkgroup, Trunking, **Roaming** (Off / On / Keep TG), **Roam below**, **Roam after**, Talk tone, **Mic TX** (digital), **RX AGC**, **RX gain**, Decoders, Call freq, **Share GPS**, **Text format** (Standard / ETSI / Motorola), Send alias, **DG-ID RX** |
| Display & sound | Theme (**APRS+ auto, light, dark, amber, red, green, blue**), Brightness, Backlight, When idle, **LED** (All), Clock, Time zone, Start-up sound, End beep, **Beep level** (Mid to start, Low, High: the beeps on the speaker; the volume knob still sets the speaker), Pager mode, Page alert, **Msg window** |
| Lock & power | Auto lock, Power-on PIN, Auto off, Sleep timer, Battery saver, Watchdog, PTT latch, Battery trim |
| Scan & more | Resume, Scan, Priority ch., **Dual hold**, **Dual TX**, Scan at start, Weather alert, GPS track, Pass alarm, Wide receive, Freq trim, GPS, Text alerts, **Cable**, **KISS on** (APRS / Channel), **NMEA talker** (As sent / GP), **NMEA waypoints** (Off / GPWPL / Kenwood), **AIS alarm** (Off / CPA 0.5, 1, 2 nm) |
| Keys | SK1 key, SK2 key, SK1 hold, SK2 hold, P1 hold, P2 hold |
| Zones & region | WaveX zone, Old zones, Time zone, **Region** (Auto, IARU R1/R2/R3). The APRS settings are all in the APRS app (`9`: setup) |
| About | version, CPU, DSP/FPU |

## 5. APRS

<img src="../img/aprs_list.png" width="200" alt="APRS list"> <img src="../img/aprs_card.png" width="200" alt="A station's card"> <img src="../img/aprs_map.png" width="200" alt="APRS map"> <img src="../img/aprs_packet.png" width="200" alt="Last packet">

**First steps**

1. APRS app > `9` setup > **AFSK 1200**: your country's frequency (144.800 in Europe, 144.390 in North America...). 145.825 is the ISS: it is sent with the path `ARISS,WIDE2-1`.
2. APRS app > `9` setup > **Path**: WIDE1,2 by default; WIDE2-1 in busy areas.
3. APRS app, `9` Setup: your callsign and SSID (Back on a letter deletes, P1/P2 change the SSID), **Beacon On**, the smart beaconing profile, the format, the FEC and the **symbol** (a grid of icons).

**In the list**

| Key | Does |
|---|---|
| OK | the station's card |
| 1 | messages |
| 3 | filter: all, moving, weather, digipeaters and iGates, objects |
| 5 | the group page |
| 9 | Setup |
| 0 | the map |
| P2 | send a beacon now |
| `#` | beacon interval |
| `*` | your callsign |

**On a station's card**: `2` its **last packet**: the frame as heard, what it says (type, symbol, SSID meaning, radio) and how it got here (who sent it, each digipeater that repeated it and the alias it used, who you heard it from; the last 6 stations are kept); OK message; `0` **QSY** (tunes the VFO to the frequency the station announces, with offset and tones); `#` GO TO; `*` add to / remove from the group; Up/Down the next station.

**Messages**: digits type (like a phone), `#` delete, `*` who to, Up/Down the stations that take messages, P1/P2 quick texts, OK send. Messages to you are acknowledged; yours are sent again after 30 s, 1, 2 and 5 min until acknowledged (then 15 min more for a late ack). To a group (ALL, QST, CQ, BLNn...) it goes once, with no number and no ack asked; group and bulletin messages heard (BLN, NWS, SKY, ALL, QST, CQ) are shown and never acknowledged. A -12 station (one-way tracker) is not offered for messages.

**Emergency**: Setup > Emergency, OK twice: Mic-E Emergency beacons every minute; OK stops them.

**The list is by the last heard**: a station heard again goes to the top, so the first row is always the latest. The row you are on (and a card you have open) stays on its station while the list moves. With the APRS app closed, a station heard shows a short notice at the top: its symbol, callsign, distance and direction, how it came (direct or which digipeater) and its text. APRS app > `9` setup > **Heard**: *New stations* (to start), *All* (each one heard, the same one once a minute at most) or *Off*. Not over another notice, an alert or while you transmit.

**FSK 4800 with the APRS LoRa+ trackers** (UHF, 420–450 MHz). APRS app > `9` setup > **Modem**: *AFSK 1200* (the usual APRS, with any radio), *FSK 4800* or *Off* (the APRS modem off: nothing heard or sent on APRS). FSK 4800 is two-tone FSK at 4800 bit/s, 1.2 kHz deviation, with the same scrambler and NRZI as G3RUH 9600, so it is what an APRS LoRa+ tracker sends and hears with its FSK profile set to **4.8 kbps, 1.2 kHz deviation, shaping BT 0.5** on the same frequency. Its frequency is the **FSK 4800** row below (asked for the first time you choose it), by the IARU 70 cm band plan of your region: **432.500 MHz** in Regions 1 and 3 (Region 1's APRS frequency in its all-modes segment, as the APRS LoRa+ iGates), 433.025 MHz in Region 2 (its data segment); it is kept. Keep FSK off 433.775, the LoRa APRS channel. The APRS app then beacons and sends its messages there; to hear, put the VFO or an FM channel on that frequency (the list says "Listening on 432.500 FSK"). APRS setup's FEC applies (AX.25, FX.25, IL2P). Commercial radios (Yaesu, Kenwood) do not hear this mode: for them, AFSK 1200. The radio cannot send 9600 bit/s.

**Symbols**: the standard APRS pictures, the aprs.fi set by Heikki Hannikainen OH7LZB (github.com/hessu/aprs-symbols) that most APRS programs and maps use, both tables and the overlay characters drawn on the symbol; the names from his APRS symbol index. The three brand logos of the set (Apple, Windows, Kenwood) are left out: the radio shows their code on a grey disc.

**As the Yaesu FT5DE's APRS menu** (APRS app > `9` setup):
- **My position**: *GPS*, *Typed* or a memory *P1-P10*; **Positions** keeps them (OK types latitude then longitude in degrees, 3653000 = 36.53000, `#` N/S or E/W; `#` in the list keeps the GPS position there, `*` uses that one, `0` clears it). With a typed position the beacons go without a GPS fix, and distances are worked out from it.
- **Ambiguity** (Off, 1-4 digits blanked: 36°31.8' becomes 36°31.' with 1, 36°3 .' with 3) and **Speed/course** (On / Off) in the beacon. Compressed format sends plain when ambiguity is on.
- **Notice kinds**, **Sound kinds** and **List kinds**: the notice of a station heard, a short sound, and what is kept in the station list, by kind of packet (Mic-E, position, weather, object, item, status, other; and for the sound: messages, group messages, bulletins, ACK/REJ, your beacon, your message).
- **SB custom**: the Smart profile *Custom*'s low and high speed, slow and fast rate, turn angle, slope and time.
- **Own paths**: up to 4 typed paths (`WIDE1-1,WIDE2-2`, up to 8 digipeaters), chosen in **Path** as *Own 1-4*.
- **Status sent** (#1-#5) and **Status 2-5**: five status texts, one sent. **Std messages**: 8 texts that `P1` / `P2` put in a message you write. **Msg groups**: G1-G5 (a message addressed to one of them is shown: ALL, CQ, QST, or your own group, such as REMER; it is sent once, with no number) and B1-B3 (bulletins starting with them: BLN, NWS, SKY).
- **Units** (metric, nautical, imperial) and **Coordinates** (DD.ddddd, DD MM.mmm, DD MM SS), the same as on the GPS screen.

## 6. Group watch, EAI and alerts

**Group**: on a station's card `*` adds it (up to five). The group page (`5` in the list) shows each member IN or OUT of range with distance, bearing and age. OK card, `#` radar, `*` ping one (answer `pong, 73!`), `0` ping all, P1/P2 a quick text to all in range.

**EAI**: a group member can start your emergency with a message `EAI <code>`. While it is on, the radio beeps or opens the microphone on the channel and sends APRS beacons. **Man down** starts it after minutes without a key press.

**Alert window**: an emergency heard (APRS emergency, a 406 MHz beacon, a DSC distress or a DSC call for your MMSI) opens over any screen.

<img src="../img/alert.png" width="200" alt="APRS emergency alert">

OK: GO TO. `*`: the card. Back: close. It chimes every 10 s for a minute; the same one, once closed, stays quiet 10 minutes.

## 7. GPS, compass and GO TO

<img src="../img/gps.png" width="200" alt="GPS"> <img src="../img/compass.png" width="200" alt="Compass">

GPS app: fix, latitude, longitude, grid, altitude, speed, course and satellites by system. Down: the **compass**. Course up (`#`: north up, `0`: true / magnetic). With a destination (GO TO from an APRS card, a waypoint, 406 MHz beacon or DSC call) the arrow points to it, with distance, bearing, how much to turn and time left. The radio has no magnetometer: when you stand still the heading is that of your last movement.

**How far to trust it.** Below 10 km/h a GPS module's own course wanders 20 degrees and more, so walking, the heading is taken from the last 15 m or more you moved, and smoothed; from 10 km/h it is the GPS course. The Heading row of the compass says which: *GPS course, +-5* (green), *slow, +-15*, or *last movement* (standing still); the GPS screen marks the slow one with `~`. The corner shows **ERR**: the likely position error in metres (feet), HDOP x 5 m. Standing still, the fixes are averaged (up to 10 minutes' worth): the GPS screen shows that position, ERR drops (to a third after about 90 fixes; "avg" in green), and a waypoint saved "here" and your APRS beacon use it. Move 50 m and the average starts again. A fix that jumps further than your speed allows (a reflection off buildings, a glitch) is left out; three in a row are taken, as you really moved.

**The GPS module (experimental).** Settings > Scan & more > *GPS systems*: As is, or GPS+BeiDou+GLONASS. *GPS motion*: As is, Walk, Car, Sea (the module's motion model, how much it smooths). Sent to the module (an ATGM336H, CASIC `$PCAS04` / `$PCAS11` commands) when it starts talking after power-on. "As is" sends nothing. The DM-32's GPS line was only ever read: if the module's receive pin is not wired these do nothing, and nothing else changes. Tell us if you see a difference.

### 7.1 To a chart plotter, a GPS navigator or a map program (NMEA out)

1. Settings > Scan & more > **Cable = NMEA out**. The plotter or program: NMEA 0183 on the serial port, **115200** baud (set the plotter's port to that speed, or use a converter).
2. **NMEA talker**: *GP* if the program only reads `$GPRMC` / `$GPGGA`; otherwise *As sent*.
3. **NMEA waypoints**: *GPWPL* (any plotter), *Kenwood* (`$PKWDWPL`, with symbol, speed, course and altitude: Garmin navigators and programs that read Kenwood APRS radios) or *Off*.

What the plotter gets besides your position:

| It shows | From |
|---|---|
| APRS stations and objects as waypoints, named by their callsign | the APRS app's list (DSC ships, DMR / D-STAR / C4FM stations included) |
| 406 MHz distress beacons as waypoints `406xxxxxx` | MARINE > Distress beacons (not self-tests) |
| DSC calls (`$CDDSC`), as from a marine VHF radio | MARINE > Marine DSC |
| The destination of GO TO (`$GPRMB`): range, bearing, closing speed | GO TO on a card, a waypoint, a beacon or a DSC call |

Waypoints go out when a station is heard with a new position, and all of them again every 5 minutes. A line garbled by the GPS module is not passed on.

### 7.2 AIS from a receiver on the cable

The radio cannot receive AIS on the air, but it reads what an **AIS receiver** sends on the cable (`!AIVDM` sentences): a dAISy, the APRS LoRa+ MAPRS transponder, or a plotter's AIS output through a computer, a Raspberry Pi or an NMEA multiplexer.

1. Settings > Scan & more > **Cable = NMEA out** (the same cable takes AIS in and gives NMEA out).
2. The receiver's NMEA output at **115200** baud into the cable.
3. Settings > Scan & more > **AIS alarm**: *Off*, or the closest approach that sets off the collision alarm (CPA 0.5, 1 or 2 nm within 20 minutes).

<img src="../img/ais_collision.png" width="200" alt="AIS collision risk"> <img src="../img/ais_alert.png" width="200" alt="AIS-SART active"> <img src="../img/ais_card.png" width="200" alt="A ship's card">

- Ships appear in the **APRS list and map** by MMSI, with their name (once their static message arrives), speed and course; GO TO points the compass at them. The nearest 8 are kept.
- An active **AIS-SART, MOB or EPIRB-AIS** opens the alert window in red.
- **AIS COLLISION RISK** (orange): a ship whose closest point of approach falls under your AIS alarm within 20 minutes, from your GPS course and speed and its own. It needs a GPS fix.

## 8. Satellites

<img src="../img/sat.png" width="200" alt="Satellites"> <img src="../img/sat_pass.png" width="200" alt="A pass"> <img src="../img/sat_sky.png" width="200" alt="Sky">

Load the orbits from WaveX's [Satellites page](https://wavexradio.com/dm32/satellites). The SAT app lists the satellites by their next pass.

1. OK on a satellite: the pass (azimuth, elevation, range, range rate, RX and TX with Doppler, AOS, maximum elevation).
2. Up/Down: the **sky** page and the **pointing** page (the APRS LoRa+ dial).
3. **OK: tune the radio**. The downlink and uplink are corrected on their own.
4. `*` / `#`: trim ±5 kHz if the satellite or the radio is off frequency. `0`: the 74.4 Hz tone that arms SO-50.

Settings > Scan & more > **Pass alarm**: 5 or 10 minutes before.

## 9. Satellites with the computer or the APRS LoRa+ Rotor box (CAT)

The radio can be tuned by a program or by the APRS LoRa+ Rotor box, with **split** (receive on VFO A, transmit on VFO B), **CTCSS** and **mode**, and Doppler corrections every second or two.

**By the cable (Kenwood TS-2000 CAT)**

1. Settings > Scan & more > **Cable = CAT**.
2. In the program: rig **Kenwood TS-2000** (hamlib model 2014), 115200 baud, 8N1, no handshake.
   - APRS LoRa+ Rotor box: Radio (CAT) > protocol **Kenwood / Elecraft**, 115200 baud. On the Raspberry Pi box: Hamlib model 2014.
   - Other programs (through `rigctld -m 2014 -r /dev/ttyUSB0 -s 115200`, or straight to the port) work when they use **split**: downlink on VFO A, uplink as the split frequency (`FB` / `I`) and split on (`FR0;FT1;` / `S 1 VFOB`).
3. Choose the satellite in the program or the box: it sends the downlink to VFO A, the uplink to VFO B, split on, the mode and the uplink tone.

> **Gpredict.** Its *Duplex TRX* type switches between VFO A and VFO B (`V`) instead of using split, as for radios with two receivers; with one receiver the DM-32 would follow the uplink. Its *Simplex TRX* type moves the frequency while transmitting, which the DM-32 applies only after PTT is released. Neither has been tried: use a program that uses split, or the Rotor box.

**By the network (rigctld inside the radio)**

1. Settings > Scan & more > **Cable = Network**; the computer (or Raspberry Pi) brings up PPP over the cable: the radio is at **10.73.0.1**.
2. In the program: hamlib **NET rigctl** (model 2) at `10.73.0.1:4532`. In the Rotor box: protocol **rigctl**, host 10.73.0.1, port 4532.

**What works**

| Function | Kenwood | rigctl |
|---|---|---|
| Downlink frequency | `FA` | `F` |
| Uplink frequency | `FB` | `I` |
| Split | `FR0;FT1;` | `S 1 VFOB` |
| Mode | `MD4` FM, `MD2` USB, `MD5` AM | `M FM`, `M USB`, `M AM` |
| Uplink CTCSS | `TN01;TO1;` (01 = 67.0 Hz) | `C 670`, `U TONE 1` |
| Tone squelch | `CN..;CT1;` | `U TSQL 1` |
| PTT | `TX;` / `RX;` | `T 1` / `T 0` |

Notes: SSB is received as USB only (LSB is refused). The radio's transmit limits apply to PTT from the computer too. A frequency change that arrives while transmitting is applied when PTT is released. The frequency is saved 20 s after the last change, so the flash is not written at every Doppler step.

> The DM-32 does not control a rotor: it is the Rotor box that controls the radio.

## 10. Packet, Winlink and D-RATS

**KISS TNC (APRS programs)**: Settings > Scan & more > **Cable = KISS TNC**, KISS on = **APRS**. Program: KISS on the serial port, 115200. KISS port 0 as APRS Setup, 1 AX.25, 2 FX.25, 3 IL2P.

**Winlink (Pat, Winlink Express)**

1. Tune a FM channel or the VFO on the RMS packet gateway's frequency.
2. Settings > Scan & more > **Cable = KISS TNC** and **KISS on = Channel**.
3. In Pat or Winlink Express: Packet, KISS TNC on the serial port, 115200, 1200 baud. Use KISS port 0/1 (AX.25) or 2 (FX.25): RMS gateways do not read IL2P.
4. Connect to the gateway. Frames go out when the channel is clear, with the program's TXDELAY, P and SlotTime.

**D-RATS**

1. Tune a D-STAR channel.
2. Settings > Scan & more > **Cable = D-RATS**.
3. In D-RATS: the radio's serial port, 115200, as an ICOM radio. Data keys the radio up by itself when the channel is clear and stops 0.6 s after the last byte. About 700 bit/s net: chat, forms, short mails, small files.

## 11. Digital voice and reflectors

- **DMR roaming**: Settings > DMR & digital > Roaming = On or **Keep TG** (your talk group and slot follow you). Roam below / after set when to change. SK2 (if set) or a key: Roam now.
- **DMR texts**: Settings > DMR & digital > **Text format**: Standard, ETSI or **Motorola** (TMS, for MOTOTRBO radios and BrandMeister).
- **C4FM**: DG-ID RX filters by DG-ID (All = 00). **Each YSF channel can have its own DG-ID** (Edit channel > DG-ID, 01-99; the website's TG / ID field): selecting the channel sends with it, as a DMR channel's talk group. A DG-ID typed in Tools > Reflectors > YSF wins on that channel until you change channel; a channel with none (Radio's) sends the one set in Reflectors, or as heard. WIRES-X and DTMF commands go with DG-ID 00 on a channel with its own, as DGIdGateway (YSFClients) keeps YSFGateway on 00. The Reflectors screen shows the DG-ID sent and "(channel)" when it is the channel's.
- **Share GPS**: your position in DMR calls (GPS Info), D-STAR transmissions (D-PRS), M17 transmissions (GNSS in the LSF) and C4FM transmissions (in the DN data channel, as a Yaesu sends it: an FT5D, FTM-400 or WIRES-X shows where you are). A C4FM talker's position shows on the home screen (distance and direction), and on the compass `5` follows the last talker heard with a position (C4FM, D-STAR, DMR, M17), as the FT5DE's real-time navigation.
- **APRS frequency**: APRS app > `9` setup > AFSK 1200: the presets, or **Custom** to type any 2 m frequency in kHz (144630 = 144.630 MHz, as in India); the row shows it.
- **Audio**: lost frames are filled with the last good one, quieter each time (DMR, M17, P25, NXDN, C4FM, D-STAR); the voice is filtered to 250 Hz – 3.5 kHz and brought to an even level; after a gap in a call the radio waits a little longer before playing (Radio check shows *gaps* and the margin it learned).
- **MESSAGES** (envelope tile, a red badge with the new ones): **Inbox** (everything received as text, newest first: APRS messages and bulletins, POCSAG and FLEX pages, DMR texts, WaveX texts, D-STAR and M17 text messages; OK reads it with its date and time, # opens it in its app; the last 16 kept, also over power-off, read or not), APRS messages, Pager, Text. Back returns to MESSAGES.
- **Message and missed-call window**: a DMR text opens a window over any screen and lights it. It shows who sent it (callsign from the ID database, and the ID) and the text, and stays until a key: **OK** reads it in the Inbox, **#** calls back (the Call app), **Back** closes it. A DMR **private call to your ID** opens a "PRIVATE CALL" window. If you don't talk within 30 s after it ends, it becomes **MISSED CALL**: kept in the Inbox with its time (kind "Call"), with the count of missed calls, and # calls back. Settings > Display & sound > **Msg window**: *DMR, calls* (to start), *All* (every message in the Inbox: APRS, pages, WaveX, D-STAR, M17), *Off*, or either of the first two *silent* (no chime). The envelope on the status bar and the red badge on MESSAGES stay until the messages are read.
- **Analog receive** (experimental): Settings > Channel > **SSB filter** and **AM filter** (1.7 kHz as before, 2.5 or 3.0 kHz: fuller speech), Settings > FM > **FM narrow** (6.25 kHz for crowded or weak channels) and **RX DSP**: Off (as before), Clean (voice filter and even level; in CW a narrow 700 Hz filter), + Notch (steady whistles out), + NR (less hiss), Notch+NR. With RX DSP on the audio comes about 80 ms later.
- **M17 positions**: an M17 radio that sends its GNSS (OpenRTX) shows on the APRS list as heard by M17, with its text message as the comment.

<img src="../img/reflectors.png" width="200" alt="Reflectors">

**DV > Reflectors** on a digital channel:

| Mode | How |
|---|---|
| D-STAR | P1/P2 REF / XRF / DCS, digits the number (the lettered ones, DCSCAT, REFJPN..., after 999), OK link; unlink, info, echo. The list joins DStarGateway's and PA7LIM's (BlueDV) |
| M17 | P1/P2 M17- / URF, type, OK link; UNLINK, INFO, ECHO |
| YSF | WIRES-X rooms (DV > WIRES-X): P1 all rooms, P2 FCS rooms, OK connects; or three digits and `#` for an FCS room (290 → FCS00290, sent as DTMF), five digits and `#` a room ID, `*` off |
| P25 / NXDN | the talk group is the reflector; 9999 unlinks, 10 parrot |
| DMR | As G4KLX's DMRGateway (Pi-Star) takes them. **BrandMeister / TGIF**: *Unlink TGs* (private call 4000), *TG status* (5000), *Parrot* (9990). **DMR+**: type 4001-4999, OK links; *DMR+ status*, *DMR+ unlink*; *Gateway prefix* (DMRGateway's PCRewrite: 8 sends 84370). Talk on **TG9, TS2**. **XLX** (DMRGateway's [XLX Network], Base 64000): *XLX reflector* (type 950: a private call to 68950), then *XLX module* (A-Z: 64001-64026), *XLX status* (65000, a voice prompt), *XLX unlink* (64000). Talk on **TG 6**, on the XLX slot of the gateway (TS1 in its .ini; a simplex hotspot works on TS2) |

## 12. Distress beacons (406 MHz)

<img src="../img/b406_list.png" width="200" alt="406 MHz beacons"> <img src="../img/b406_card.png" width="200" alt="A beacon's card">

MARINE > **Distress beacons**. The radio listens on 406.031 MHz (P1/P2: 406.025 / 406.037). Alerts are red, self-tests grey. OK: the beacon's card (Hex ID, protocol, MMSI, position, distance and bearing); OK again: GO TO. `*`: **121.5 MHz homing** with a big signal bar and its peak (`0` resets the peak). A real alert also opens the alert window. Receive only.

> If you hear a real distress beacon, tell the rescue authorities (MRCC / JRCC, 112). Do not rely on this receiver for safety.

## 13. Marine DSC

<img src="../img/dsc_list.png" width="200" alt="DSC list"> <img src="../img/dsc_card.png" width="200" alt="A DSC call"> <img src="../img/dsc_alert.png" width="200" alt="DSC distress alert">

MARINE > **Marine DSC**: the radio listens on channel 70 (156.525 MHz) and lists the calls (distress red, urgency orange, safety yellow).

| Key | Does |
|---|---|
| OK | the call's card |
| `#` in the list | your MMSIs (two; OK saves, then the second) |
| `#` on a call or alert | listen on the proposed channel (16 for distress / urgency without one) |
| `*` | Auto channel On / Off |
| Back on a channel | back to channel 70 |

A call to your MMSI, or an area call covering you, opens *DSC CALL FOR YOU*. With Auto channel on, the radio goes to the proposed channel by itself for a call for you or a distress; after 5 minutes without signal it returns to channel 70.

**Receive only.** PTT does nothing on channel 70 or on the channel you listen to: the DM-32 is not a type-approved marine radio. Never use it instead of the ship's DSC radio.

## 14. Weather

<img src="../img/weather.png" width="200" alt="Weather">

WEATHER app, P1/P2 change page:

- **NOAA**: seven channels with an S-meter each, the strongest first; OK listens.
- **Alerts**: SAME headers decoded (what, when, how long, where, who).
- **APRS**: weather stations heard, nearest first (works anywhere).
- **Area**: up to four SAME county codes; with any set, only alerts for them sound.

Settings > Scan & more > **Weather alert** listens for the alert tone.

## 15. SSTV and SSDV images

**SSTV** app: Martin M1, Scottie S1, Robot 36, PD 120. Tune the frequency, open the app; the radio stays in FM while it is open.

**IMAGES > SSDV**: pictures from the APRS LoRa+ tracker or app (for example an eQSL).

<img src="../img/ssdv.png" width="200" alt="SSDV"> <img src="../../../screenshots/aprsplus-eqsl-ssdv.png" width="320" alt="eQSL by SSDV">

P1/P2: the frequency (434.000 MHz or the channel you are on). `*`: 4800 / 2400 Bd. `0`: clear the picture. The picture is drawn as packets arrive and kept in flash.

## 16. Tools

**Mode CW (A1A)**, experimental: SK1 from FM, then 3 in the Analog list, or Settings > Mode = CW. The radio receives as SSB 700 Hz below the dial, so a carrier on the dial gives a 700 Hz note; the Morse decoder reads it and the home card shows the text and the speed. **PTT is a straight key**: the carrier comes up keyed while you hold it (5 ms soft edges) and stays up 0.8 s after the last element, then the radio listens again. The Morse app (`#`), the CW beacon and the fox send A1A too. It transmits only where the IARU band plan has CW (Region 1: 144.000 – 144.400 and 432.000 – 432.400 MHz, not the beacon segments; the CW beacon and the fox are automatic, so not there either). ARTS stays FM. On the bench before the air: how much carrier is left with the key up, the spectrum of the edges, the frequency (Settings > trim). The receiver has no sideband filter: a signal 1.4 kHz away gives the same note.


<img src="../img/tools.png" width="200" alt="Tools">

| Tool | Use |
|---|---|
| Signal graph | dBm over the last 20 s |
| **Tone scan** | finds the CTCSS / DCS of a signal in 1-2 s; OK keeps it for receive and transmit; `#` DCS inverted. Down: **Pager (2 tones)**, the Yaesu two-tone CTCSS pager (EPCS): your code and the one you call (two of the 50 tones, 05 47 to start); `#` pages, `*` answers with yours; while the page is open your code heard rings (switched every quarter second or slower; how fast Yaesu radios switch is not published: not tried with one) |
| Reverse, Talkaround | on a repeater channel |
| **Morse** | type and send; **Down**: CW beacon, fox and ARTS (below). With the VFO in Mode CW, sent as A1A (the carrier keyed) |
| S-meter | needle, peak, antenna check |
| Waypoints | three places, GO TO |
| DTMF dialer | Up / Down: 10 memories (what you type in one is kept), OK sends |
| Network | the radio on the computer's network |
| GPS track | GPX over the cable |
| Freq counter | strongest transmitter nearby |
| Find channel, Reference, Flashlight, Save VFO, Clone to radio, Radio check, About | |

WIRES-X, Reflectors and DMR check are in the **DV** tile (see 11).

<img src="../img/tone.png" width="200" alt="Tone"> <img src="../img/morse_beacon.png" width="200" alt="CW beacon">

**CW beacon, fox and ARTS** (Morse app, Down): Up/Down a row, OK/P1/P2 change, `#` send now; any key stops it.

- **Beacon**: a text every 1-60 minutes with `{CALL}`, `{LOC}` (6-character locator) and `{VBAT}`; dashes at stepped power if chosen. `VVV DE <call> <locator>` is what the APRS LoRa+ tracker and Rotor box read.
- **Fox** (ARDF): MOE, MOI, MOS, MOH or MO5 in its minute of five; MO homing.
- **ARTS**: both radios on the same DCS; IN RANGE / OUT OF RANGE.

It sends a 700 Hz tone on FM, waits for a clear channel, and only on the amateur bands of your region.

**Scope** (SCOPE app): `*` `#` or the knob move the marker, OK listens there, P1/P2 jump between signals, `1` `3` width, `5` centre, `0` pause.

<img src="../img/scope.png" width="200" alt="Scope"> <img src="../img/clock.png" width="200" alt="Clock">

**Clock**: OK start / stop, `*` reset, `#` timer; Down sets the time by hand (with no GPS it can also come from APRS).

## 17. Transmit limits

### Receive and transmit ranges

The DM-32 receives far more than it can transmit. Its power amplifier only covers two bands, and inside them the radio transmits only where the install and your IARU region allow it. Both RF sections (A, FD6818, and B, FD6818B) apply exactly the same checks, always on the **transmit** frequency (with a repeater offset or split, the TX frequency is the one checked, not the one you hear).

| Frequency | Receive | Transmit |
|---|---|---|
| 16 – 136 MHz (HF, CB 27 MHz, 10 m, 6 m, air band) | yes | **no**: the radio has no transmitter there (hardware) |
| 136 – 174 MHz | yes | only the amateur band of your region (2 m) |
| 156.000 – 162.025 MHz (marine VHF) | yes | **never** in this fork: not a type-approved marine radio |
| 174 – 400 MHz | yes | **no** (hardware) |
| 400 – 470 MHz | yes | only the amateur band of your region (70 cm) |
| 406.0 – 406.1 MHz (distress beacons) | yes | **never**, in any install |
| 446.0 – 446.2 MHz (PMR446) | yes | **never** in Europe (not amateur) |
| 470 – 740 MHz (1300 with *Wide receive*) | yes | **no** (hardware) |

Amateur bands by IARU region: Region 1 144 – 146 and 430 – 440 MHz; Region 2 144 – 148 and 420 – 450 MHz; Region 3 144 – 148 and 430 – 440 MHz. The region comes from Settings > Zones & region > Region, or *Auto* (GPS, last position, time zone). Inside those bands, the IARU band plan can still refuse a mode in a segment ("Band plan: …").

### Why the radio will not transmit

PTT is refused with a message that names the cause. It stays on screen; most are two lines.

| Message | Cause | What to do |
|---|---|---|
| No transmitter below 136 MHz / TX: 136-174, 400-470 MHz | CB, HF, 6 m, air band: outside the power amplifier | Nothing: hardware limit, receive only |
| No transmitter on this frequency / TX: 136-174, 400-470 MHz | 174 – 400 MHz or above 470 MHz | Nothing: hardware limit |
| 406.0-406.1 MHz: distress beacons, never transmitted | The Cospas-Sarsat band | Nothing: never transmitted, in any install |
| Marine VHF: receive only (not a type-approved marine radio) | 156.000 – 162.025 MHz | Use the ship's own marine radio |
| PMR446: receive only (not an amateur band) | 446.0 – 446.2 MHz | Use a PMR446 radio |
| Not amateur in Region n / TX: … | Outside the amateur bands of your region (the second line lists them) | Check Settings > Zones & region > Region |
| Not an amateur band / TX: 144-148, 420-450 MHz | Region not known yet and outside both bands | Set the region, or wait for the GPS |
| Listen-only install (chosen in the installer) | The firmware was installed as listen only | Reinstall with transmit allowed |
| Receive-only channel (no TX frequency set) | The channel in the codeplug has no TX frequency | Give it a TX frequency in the CPS |
| AM is receive only / SSB is receive only | That mode has no transmitter | Change the mode |
| Band plan: … | The mode does not fit the IARU segment | Move to a segment for that mode |
| TX synthesizer did not lock / Try again | The synthesizer did not lock at key-up | Press PTT again; if it repeats, Tools > Radio check counts it |
| Radio chip not locked | The RF section did not start | Turn the radio off and on |

Automatic transmissions (beacons, digipeater, CW beacon, fox, ARTS, hotspot) also wait while the last 6 minutes hold 3 minutes on the air (50 % duty cycle); PTT and emergencies never wait.

High gives 5 W; Settings > Channel > High power > Full for the PA's top.

## 18. Troubleshooting

| Problem | Try |
|---|---|
| The program does not talk to the radio by CAT | Cable = CAT, 115200 8N1, TS-2000 (model 2014); close the PC page (it uses the same port) |
| Split does not work | send `FR0;FT1;` (Kenwood) or `S 1 VFOB` (rigctl) after setting both frequencies |
| `?;` to `MD1;` | LSB is not available; use USB (`MD2;`) |
| Winlink does not connect | KISS on = Channel; FM channel on the gateway frequency; KISS port 0/1 (not IL2P); check the band plan allows data there |
| No APRS beacon | callsign set, Beacon On, GPS fix, APRS frequency inside a data segment of your region |
| D-RATS sends nothing | D-STAR channel, Cable = D-RATS, channel clear |
| The radio is slow to follow Doppler | normal: it retunes only when the frequency changes; the program should send every 1-2 s |
| No AIS ships | Cable = NMEA out; the receiver at 115200 into the cable; sentences start with `!AIVDM` |
| The plotter shows nothing | Cable = NMEA out; the plotter's port at 115200; NMEA talker = GP for old programs; NMEA waypoints not Off for stations |
| Need logs for a bug report | Cable = Debug log, any serial terminal at 115200 |

---

[![PayPal](https://img.shields.io/badge/PayPal-donate-00457C?logo=paypal&logoColor=white)](https://paypal.me/ea7jrs) APRS+ is free; a donation to EA7JRS helps with test radios.
