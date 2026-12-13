# WaveX DM-32 features (0.6.1)

[x] works on the radio  [b] built and checked in the simulator, not yet on the radio  [ ] to do


## APRS group watch, Group page and EAI (EA7JRS, on 1.4)
- [b] Group watch (ARTS-like, by APRS): five callsigns (* on a station's card), IN / OUT by time unheard (5 to 60 min) and by distance (5 to 100 km), a banner and chimes on the change; poll: "ping" to the silent ones; "ping" answered "pong, 73!" (as the tracker)
- [b] Group page (5 in the list; after Yaesu's GM): members with distance, bearing and age; # radar (the map with the group only); OK the card (GO TO, message); * ping, 0 ping all, 1 a quick text to all IN
- [b] EAI by message: "EAI <code>" from a member starts your emergency for 1 to 50 min, "EAI STOP <code>" ends it; answers "EAI ON nmin" / "EAI OFF"; no answer to a wrong code or sender; off by default
- [b] Emergency signal on the channel: half-second beeps every 2.5 s, or the microphone open 50 s of every 60; "SOS DE call" in Morse at the start and every 10 min
- [b] Man down: no key for 5 to 30 min starts the emergency, with a warning 30 s before
- [b] IARU region for what sends by itself (CW beacon, fox, ARTS): Region 1 144-146 / 430-440 MHz, Region 2 144-148 / 222-225 / 420-450, Region 3 144-148 / 430-440; Auto by GPS, last position or time zone, or by hand; the narrower plan where the border is not a line
- [b] APRS by satellite: 145.825 MHz with the path ARISS,WIDE2-1; 144.660 (Japan, 1200 baud) and 144.620 (South Korea) in the list
- [b] Scope: the width on the label (+/-250 kHz, it showed the 12.5k step); frequency scale; a marker (* #, knob) with frequency and S level, OK listens there; P1 P2 signal to signal; S units in the S-meter colours, peak hold, noise floor; waterfall scaled to the noise; widths +/-100 kHz to +/-2 MHz with +/-1 MHz added (1 3), 5 centres on the marker, 0 pauses
- [b] VOR: the 20 nearest of 3651 (OurAirports, public domain, 40 kB, no names) with distance, bearing and radio horizon; OK tunes (AM) with the Morse decoder; the ident heard against the one expected (dots and dashes); radial (magnetic, WMM) and bearing from the GPS, not measured; Up/Down next VOR, # GO TO
- [b] Weather: SAME decoded (520.83 baud AFSK, 2 of 3 or majority) on the NOAA channels and during the background look (kept listening up to 20 s); the alert screen with event, originator, time, duration, areas, sender; county codes (up to 4, in their own flash sector): others kept dimmed and their 1050 Hz tone ignored; tests kept silent; pages NOAA (S-meters), alerts, APRS weather (nearest first, pressure), area; no NOAA heard: the radio stays and the APRS page opens
- [b] LED "All" (led.c): TX red; emergency (yours, received until a key, weather alert) red 0.25 s on/off as the tracker's alarm; RX green; muted by tone or code orange; unread APRS message / text / page orange 1 s every 5 s as the tracker's message LED; scanning a green blink a second; screen dim: low battery red blink every 5 s, idle green blink
- [b] Themes APRS+ auto / light / dark / amber / red / green / blue (gfx.c, the palettes of the S.A.T.-APRS+, Navtex and Wefax web pages): auto by the sun's altitude at the GPS or last position (geo_sun_alt; no position: 8-20 h); light maps the fixed colours to the page's darker ones; night maps every colour to its scale (accent, warning, danger, the rest by brightness)
- [b] ARTS as Yaesu's: with the channel's or the VFO's DCS code, a poll of about a second every 25 s (15 / 30), IN RANGE / OUT OF RANGE (four polls unheard) with a banner and chimes, callsign in Morse every 10 min (Morse app > CW beacon > Mode: ARTS); not tried against a Yaesu
- [b] Time with no GPS: from the UTC stamps of APRS stations (two packets within two minutes of each other; no date), or typed as local time and date (Clock, Down)
- [b] SSDV images (Tools > SSDV images; ssdv.c, rs8.c): the APRS LoRa+ tracker's FSK (4800 Bd +/-1.2 kHz or 2400 Bd, sync 2D D4, the packet without its 0x55, either polarity), Reed-Solomon and CRC-32, decoded straight to pixels an MCU at a time, drawn 220 x 165 as packets come, the last image in flash (112 packets); tests in tests/ssdv_test.c

## Repeaters with their mode (EA7JRS, on 1.4)
- [b] The Repeaters zone takes 48-byte records too: a channel record as your own channels' (mode FM / DMR / NXDN / P25 / YSF / M17 / D-STAR, receive and transmit tones, DMR color code, slot and talk group) and the position; the 32-byte list still works
- [b] tools/repeaters.html: your own RepeaterBook export (CSV or JSON), or a CHIRP or Anytone CSV, read in the browser, nearest first from a position, sent over the cable (PC link, 'Q'); tools/test_repeaters.mjs checks it (node)
- [b] The channel list says which digital mode (DMR, DS, YSF, P25, NXDN, M17) where it showed "D"

## APRS QSY (EA7JRS, on 1.4)
- [b] A station's or object's card shows the voice frequency it announces (APRS 1.2 FREQSPEC: "146.940MHz T100 -060 R25k", or an object named "146.94-R"): frequency, offset (the band's usual one when not said), tone (T to send, C both ways, D a DCS code, lower case narrow, Toff), range; 0 tunes the VFO there in FM with those as Settings rows (as the APRS LoRa+ tracker's QSY)

## DMR roaming (EA7JRS, on 1.4; issue #66)
- [b] Roaming now works from Settings: it used to start only after Trunking had been used, and on DMR it judged the repeater by the last FM reading (so a look began only after a wake-up wasn't answered)
- [b] Settings > DMR > Roaming: Off / On / Keep TG: with Keep TG the talk group, slot and call type you were on go with you from repeater to repeater (the card says "TALKGROUP (roaming)"); a channel picked by hand ends it
- [b] Roam below (-90 to -115 dBm) and Roam after (5 s to 2 min); a change only for a repeater 6 dB better (or when this one isn't heard); at most 32 repeaters looked at (the Repeaters zone is nearest first)
- [b] A repeater that didn't answer a wake-up is left out for 5 minutes and the next best is taken
- [b] SK2 key: Roam now
- [b] The card goes back to the channel's talk group when a call ends with no destination (it showed TG 0)
- [b] Settings > FM > DTMF lead-in: 0.3 to 2 s of carrier before the dialer's first digit (repeaters, EchoLink)
- tests/roam_test.sh (needs build/sim): 10 checks

## Audio settings that say RX or TX (EA7JRS, on 1.4; issue #76)
- [b] Settings > FM > "Mic TX" (it was "Mic"): the microphone gain, for FM and, unless set apart, the digital modes
- [b] Settings > DMR & digital > "Mic TX": the digital modes' own microphone gain (As FM, or 0-7), set when you key up in a digital mode
- [b] Settings > DMR & digital > "RX AGC" (it was "Digital level"), and "RX gain": the decoded voice's fixed gain when the AGC is off (-6 to +12 dB)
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
