# WaveX DM-32 features

[x] works on the radio  [b] built and checked in the simulator, not yet on the radio  [ ] to do


## 1.5
- [x] DMR with Baofeng's own firmware and other makes (#75): private call requests, radio checks (ETSI and Motorola forms) and call alerts answered; confirmed data acknowledged; Motorola TMS texts read and acknowledged; texts with their own header read. Settings > DMR & digital > DMR replies (On: answers only this radio's ID) and Text format (Standard, ETSI, Motorola); WaveX texts as in 1.4
- [x] Radio check and call alert sent as the standard CSBKs; a request's copies shown once
- [x] P25 receiver: integrate-and-dump C4FM, soft-decision Golay (Chase), syndrome table, NID flywheel; Radio check shows P25's DSP by part (EA7JRS, #85)
- [x] P25: the scan passes encrypted calls; encrypted voice muted
- [x] DMR roaming from Settings: Roaming On / Keep TG, Roam below, Roam after, Roam now (SK2 key); the card back on the channel's talk group after a call; DTMF lead-in (EA7JRS, #77, #66)
- [x] dPMR receive: the caller's and the called ID from CCHs with a good CRC (#83)
- [x] SSTV transmit: Robot 36/72, Martin M1/M2, Scottie S1/S2 with the VIS code, the start-up picture (whole or filling the frame) or a test card, the callsign in a bar and in Morse; FM, ham bands, not the satellite sub-bands; PC loopback test through the receiver
- [x] SSTV receive starts on the VIS code in its mode; a Morse ID is no line sync; SSTV keeps the radio in FM while open (EA7JRS, #90, #88)
- [x] FLEX pager 1600 bps 2-level (P2000), capcode filter, Pager mode and Page alert rows (remko janse, #60)
- [x] FM radio presets: 10, # saves, * lists (remko janse, #65); RDS name piece by piece, PI from corrected blocks, 2B radio text
- [x] Weather: SAME alerts for up to four counties, an alerts page, the NOAA channels with S-meters, APRS weather (EA7JRS, #56)
- [x] Satellites: sorted by the next pass, pass to the second, sky and pointing pages, Doppler on both links, SO-50's 74.4 Hz (EA7JRS, #48)
- [x] APRS by satellite (145.825, ARISS path), Japan 1200, South Korea (EA7JRS, #52); APRS QSY (#70); APRS+ themes (#58)
- [x] APRS group watch: in / out of range, radar, ping and poll (answered only with Answer queries on), man down, emergency signal (EA7JRS, #71); My beacon page; Packet sound
- [x] Scope: frequency scale, marker, S units, peak hold, noise floor, a waterfall scaled to it, pause (EA7JRS, #53)
- [x] Hunt: a list of the six strongest signals found (1-6 listens, * clears); attenuator (0)
- [x] VOR: the nearest VORs (OurAirports), tune, ident check, the radial from the GPS (EA7JRS, #54)
- [x] SSDV images in FSK, 4800 / 2400 Bd, kept in flash (EA7JRS, #68)
- [x] Tone finder: CTCSS and DCS from the flat audio (EA7JRS, #45)
- [x] Morse app: CW beacon, fox and ARTS (EA7JRS, #44, #72), all Off until set
- [x] Repeaters with their mode (48-byte records), tools/repeaters.html (EA7JRS, #69)
- [x] IARU region (Auto from the GPS, or set) for what the radio sends by itself (EA7JRS, #50)
- [x] Audio: Mic TX for FM and for the digital modes, FM RX gain, digital RX AGC and RX gain (EA7JRS, #78, #76); Roger Off / On / Long / Low / Melody and Roger level
- [b] Mic meter while transmitting in the digital modes
- [x] Transmit: High power Full (default, as stock) or 5 W; never 406.0-406.1 MHz; factory range to 470 MHz; 50 % duty over 6 min for automatic sends (EA7JRS, #86); Freq trim in 0.1 ppm (#67)
- [x] Encryption refused on the ham bands of Region 1 only when the region is known
- [x] Outdoor theme (#75), LED patterns (EA7JRS, #57), screens drawn without clearing first (EA7JRS, #80, #74), Settings rows in one size, the Apps screen ring (Eric, #93)
- [x] Waypoints with an arrow, N E S W, distance and bearing; the compass asks to move for a heading; Time zone: # opens the UTC offset; the clock keeps counting when the GPS drops (EA7JRS, #46)
- [x] Call app keeps P1, P2, Back and OK while transmitting; hands-free talk ends after 3 min with no TX limit; Key lock on a held key unlocks too; GPS app * turns the GPS on and off
- [x] Signal path built at -O2 with queue barriers (EA7JRS, #81)
- [x] make demo: the browser emulator served locally (Eric, #51)
- [ ] VOX: taken out of 1.5 while it is rebuilt on the mic level the factory firmware reads (ADC channel 1); a level kept from 1.4 is cleared

### 1.5 in detail: DMR roaming (EA7JRS, #77; issue #66)
- [x] Roaming now works from Settings: it used to start only after Trunking had been used, and on DMR it judged the repeater by the last FM reading (so a look began only after a wake-up wasn't answered)
- [x] Settings > DMR > Roaming: Off / On / Keep TG: with Keep TG the talk group, slot and call type you were on go with you from repeater to repeater (the card says "TALKGROUP (roaming)"); a channel picked by hand ends it
- [x] Roam below (-90 to -115 dBm) and Roam after (5 s to 2 min); a change only for a repeater 6 dB better (or when this one isn't heard); at most 32 repeaters looked at (the Repeaters zone is nearest first)
- [x] A repeater that didn't answer a wake-up is left out for 5 minutes and the next best is taken
- [x] SK2 key: Roam now
- [x] The card goes back to the channel's talk group when a call ends with no destination (it showed TG 0)
- [x] Settings > FM > DTMF lead-in: 0.3 to 2 s of carrier before the dialer's first digit (repeaters, EchoLink)
- tests/roam_test.sh (needs build/sim): 10 checks

### 1.5 in detail: audio settings that say RX or TX (EA7JRS, #78; issue #76)
- [x] Settings > FM > "Mic TX" (it was "Mic"): the microphone gain, for FM and, unless set apart, the digital modes
- [x] Settings > DMR & digital > "Mic TX": the digital modes' own microphone gain (As FM, or 0-7), set when you key up in a digital mode
- [x] Settings > DMR & digital > "RX AGC" (it was "Digital level"), and "RX gain": the decoded voice's fixed gain when the AGC is off (-6 to +12 dB)
- [b] Transmitting FM, the home meter shows the microphone (the FD6818's mic amplitude, 6 dB a segment) in the S-meter's colours instead of the power level in red

## 1.4
- [x] P25 receive: damaged voice frames repeated or muted (TIA-102.BABA), no squawks; receive audio collected by a timer interrupt, no drop-outs while the screen updates; same repeat and mute on NXDN, YSF, dPMR
- [x] Digital transmit (P25, NXDN, YSF, M17, D-STAR) keeps up when the main loop is slow; P25 voice unit built in the slot interrupt when the queue runs low; PTT again while an over ends starts a new one
- [x] NXDN: a call needs a VCALL with a good CRC (or a whole SACCH superframe), 4800 and 9600; no false calls on noise
- [x] YSF: standard wide deviation and a lead-in preamble (hotspots and repeaters decode it) (W4PFI, #63)
- [x] Tools > Reflectors: D-STAR / M17 / P25 / NXDN / YSF / DMR gateway commands; D-STAR Route: Gateway header for MMDVMHost (EA7JRS, #59)
- [x] Air band always AM; HUNT finds the mode from decoded frames; a channel made from the VFO keeps the mode
- [b] Settings > Decoders no longer stops P25 / NXDN / YSF / M17 / D-STAR / dPMR receive; the APRS app listens in FM on the APRS frequency
- [x] DMR unchanged from 1.3

## 1.2
- [b] FM receive plays with Text alerts on (it was silent unless dual watch, scan or an app was open)
- [b] Squelch: only the noise reading opens it; the signal level only holds it open, from the radio's own quiet reading; SQ 4 for new installs; P1/P2 squelch kept after power-off
- [b] DMR: a call ends 1 s after its last voice (empty slots no longer count); 1.1.2's timing after transmitting
- [b] VOX listens to the mic; PTT takes over; 60 s limit; VOX TX on the home screen
- [b] YSF, NXDN, P25, M17, D-STAR: the carrier drops when PTT is released
- [b] Dual watch: side B shows only while heard; PTT doesn't turn it off. Battery saver listens between naps
- [b] SK1 cycles every mode again; YSF and D-STAR channels show their own mode
- [b] Per channel: squelch, power, AM / SSB receive, DMR receive talk group list (16 lists of 12 groups)
- [b] Zones: delete (* twice), copy an old radio zone (5), the zone in use kept when zones are added or deleted; Repeaters zone up to 250
- [b] Settings > Zones & region: hide WaveX's or the old zones, 27 time zones, APRS frequency and path, CB regions
- [b] Channel number entry on the home screen; LED setting (with a standby blink); Green theme; Radio ID in About
- [b] APRS map; APRS and Pager put your channel back; Pager: DAPNET 439.9875 and your own frequency
- [b] Installer: "No keys" (beta) through the radio's boot ROM with RadioFoundry's universal loader (checked against its radio simulator); the DM-32's bootloader ID checked first, only 0xC000 up written, each sector checked by CRC; update mode's first answer skips the cable's leftover bytes
- [b] Installer and builder: a red "still being worked on" box to tick before installing
- [b] Website: voice codec from every Baofeng build (01.032 to 01.050); backup Restore and Radio ID; more CSV layouts and zone splitting; own contacts in the ID database

## 1.1.1
- [x] DM-32s with firmware 01.050 (FD6818B radio chip, section B): detected at start-up; squelch closes on an empty channel and the signal meter reads right (checked on a 01.050 radio)
- [b] Cable port: set up only while the line is quiet, divisor from the real clock; Radio check shows bytes heard on the cable and clock / divisor

## 1.1
- [b] Your own zones stored on the radio: up to 128 zones and 4,000 channels (FM, DMR, NXDN, P25, YSF, M17, D-STAR); edit, add, delete and move on the radio; a new zone with # in Zones; the website's editor (CHIRP/CSV import) at wavexradio.com/dm32/zones
- [b] Find any channel by name across every zone (Tools, or 1 in a channel list); priority channel (7); scan all zones
- [b] Settings > Keys: SK1 short, and SK1 / SK2 / P1 / P2 held, set to an app or action
- [b] Any repeater offset: +-600k, 1.6M, 3M, 5M, 7.6M, 12M, or a custom one you type; any DMR talk group (Settings > Talkgroup = Custom, or type it in the Call app and press Group)
- [b] GPS track logger with GPX export on the website; NOAA 1050 Hz weather alert watch; satellite pass alarm; sleep timer
- [b] Talker alias send (your call sign); battery saver; watchdog (off by default) and crash log in Radio check
- [b] Freq counter (experimental), VOR ident (Morse ID; the bearing needs audio this radio can't sample), antenna check in the S-meter

## Radio
- [x] Boots, screen, keys (incl. SK1, SK2, PTT), GPS, battery, clock, time zones with daylight saving
- [b] FM receive on both RF sections (A classic, B newer); squelch, signal meter, air band AM
- [b] FM transmit with your radio's factory calibration (page at 0xA7000): Low ~1 W, Mid ~5 W, High full; ramps; no PA unless the PLL locks
- [b] CTCSS (51 tones) and DCS (104 codes, N/I) both ways; offsets; 1750 Hz burst (SK1 while transmitting); roger beep; DCS tail; TX limit; busy lock
- [b] Broadcast FM (SK2), NOAA weather, scan, dual watch, band scope
- [b] DMR Tier II receive and transmit: talkgroups, private calls, caller ID, color code, timeslot, codeplug TX contacts, your DMR ID (voice codec from your own Baofeng file, added by the installer)
- [ ] DMR through a repeater: TX timing aligned to the repeater (receive works; TX uses its own slot timing)
- [ ] NXDN 4800 receive (demodulator and frame decoder written, not yet in the menus), then transmit
- [ ] P25 Phase 1 receive and transmit, then trunking (needs the IMBE voice codec, written from scratch)
- [ ] DTMF, MDC-1200, VOX, DMR texts, hotspot, web channel editor
- P25 Phase 2: not planned (the HR_C7000 can't, and local Phase 2 systems are on 700/800 MHz, outside the DM-32)

## Channels
- [b] Your codeplug's zones and channels; WaveX zone (calling, NOAA, GMRS, MURS, marine, air guard); Memories (Tools > Save VFO); repeaters for your area loaded from wavexradio.com, nearest first from GPS (or your last GPS position)
- [b] Settings saved across power-off (one 4 KB sector at 0xFFF000; nothing else in the data flash is written)

## Apps
- [b] APRS (decode, distances, beacons, callsign), Pager (POCSAG), Satellites (own SGP4, passes, Doppler tuning), Recent, Contacts, Tools (key test, radio check, save VFO)
- [b] Satellites, the list: sorted by the next pass (the ones up first), a countdown under 100 min, passes under 10 degrees dimmed; a warning when the orbit data is over 14 days old
- [b] Satellites, the pass: rise and set to 2 s and the peak to 30 s (it was 2-minute steps), azimuth at the rise, the peak and the set, the length, the two passes after it, the age of the orbit data; the GPS altitude in the look angles
- [b] Satellites, pages (Up / Down): figures; sky (north up, rings at 30 and 60 degrees, the path from green to red, the satellite in amber); pointing (the APRS LoRa+ dial, course up while moving, "47 right", an elevation bar with the peak marked)
- [b] Satellites, Doppler: either link 400 Hz off tunes the radio again (it looked at the downlink only), on every page; the shift beside RX and TX; * # trim the downlink in 500 Hz steps to +-5 kHz; 0: the 74.4 Hz tone (arms SO-50)

## Compared with stock DM32_NRF_049 (FD6818)
- Receive set-up on section A matches stock, including the 0x09 table
- 0x07 "no tone" now 0x046F as stock
- Stock's 53/4B/27/29 sets, its transmit gain set (0x300E6E4 with 1), the tone blocks at 0x300EA48 / 0x300EFD0 (3B/3C/3D/41, 70/72/58-5C) and the 0x43 values 205C/2028 are not called anywhere in that build (checked: direct calls at every halfword, calls from its RAM code, and their addresses as data). Stock only uses 0x43 = 4048 and 3028, as WaveX does. On this radio transmitted tones come from the HR_C7000, not the FD6818
- Section B values can't come from the NRF file (it's the classic-section build); WaveX keeps the set-up known to work on B
- HR_C7000 FM transmit and mic: comparison with stock still open (stock writes the modem through helper functions; being traced)
