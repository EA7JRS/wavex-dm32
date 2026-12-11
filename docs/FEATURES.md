# WaveX DM-32 features (0.6.1)

[x] works on the radio  [b] built and checked in the simulator, not yet on the radio  [ ] to do


## APRS+ (EA7JRS fork, on 1.2)
- [b] FX.25 (16, 32 or 64 Reed-Solomon check bytes) and IL2P+CRC on 1200 baud AFSK, sent and received; plain AX.25 still the default. Every frame is read as AX.25, FX.25 or IL2P at once; FX.25 stays readable by AX.25-only radios
- [b] Receive: a second slicer for audio with the 2200 Hz tone louder (little de-emphasis); a frame from both is taken once
- [b] Formats read: plain, compressed (course/speed or altitude), time-stamped and ambiguous positions (the time-stamped ones were lost), Mic-E (status, speed, course, altitude, Kenwood/Yaesu device), $GPRMC/$GPGGA, /A= altitude, DAO, objects and items, status, weather, telemetry, third-party, bulletins
- [b] Beacons: plain (CSE/SPD, /A=, DAO), compressed or Mic-E; symbol by SSID or chosen; comment; status beacon every 1, 3 or 6; SmartBeaconing profiles (standard, walking, cycling, driving, sailing) with corner pegging; a beacon at the first fix; tocall APZWVX (experimental block)
- [b] Messages: send and receive, acks (every copy), retries at 30/60/120/240 s, reply-acks (APRS 1.1), rejects, bulletins; a banner and chime
- [b] Queries answered: ?APRS? (random delay), ?APRSP, ?APRSS, ?APRSD, ?APRST / ?PING?
- [b] Fill-in WIDE1-1 digipeater (traced, New-N paradigm) and your own call; 30 s duplicate check; "Digi ... at" when your beacon is repeated
- [b] APRS app: a card per station (distance and bearing, speed, altitude, weather, path, AX.25/FX.25/IL2P, radio), messages, Setup (its own flash record); km with a 24-hour clock
- [b] APRS symbols (the aprs.fi set, 24 x 24, with overlay characters) in the list, on the station card and on the map
- [b] Emergency alert: a red banner and chimes when a station sends Mic-E Emergency or EMERGENCY in its text
- [b] PHG / RNG range on the card, wind on weather stations, base-91 telemetry taken out of comments
- [b] Your symbol picked from a grid of pictures; APRS messages kept over power off (their own flash record)
- [b] Your own emergency (Setup > Emergency, OK twice): Mic-E Emergency beacons every minute until turned off
- [b] Telemetry (T# reports and base-91 in comments) on the station card: analog values and the digital bits
- [b] GPS: GSA read (2D / 3D, HDOP / PDOP, satellites in the fix), GGA quality; the fix expires after 5 s without it (it stayed for ever); satellites kept one by one (the list froze with a module that sends no GPGSV); altitude only from a 3D fix; under 1.5 km/h no speed and the course of the last movement; the last position with its age
- [b] GPS screen: sky view and signal bars in constellation colours (solid: in the fix), fix type, HDOP, course, 8-character locator; OK: metric / nautical / imperial (also APRS distances and wind); #: degrees or degrees and minutes
- [b] APRS: automatic beacons wait for a fix with HDOP 5 or better (manual and emergency ones go anyway)
- [b] Compass (GPS app, Up / Down): the APRS LoRa+ dial (ticks every 5, numbers every 30, blue needle, amber destination), course up or north up (#), true or magnetic north (0), figures in the four corners
- [b] GO TO: # on an APRS station's card (followed as it moves) or on a waypoint; distance, bearing, turn, time left and closing speed, "You have arrived" within 30 m; *: end
- [b] Formulas of the APRS LoRa+ project (geo.c): great-circle distance and bearing, Maidenhead locator, WMM2025 declination; same reference values as the app's core
- [b] Home S-meter as APRS LoRa+: 9 S segments and 6 above S9 (+10 to +60 dB), its colours, scale numbers
- [b] Group watch (ARTS-like, by APRS): five callsigns (* on a station's card), IN / OUT by time unheard (5 to 60 min) and by distance (5 to 100 km), a banner and chimes on the change; poll: "ping" to the silent ones; "ping" answered "pong, 73!" (as the tracker)
- [b] Group page (5 in the list; after Yaesu's GM): members with distance, bearing and age; # radar (the map with the group only); OK the card (GO TO, message); * ping, 0 ping all, 1 a quick text to all IN
- [b] EAI by message: "EAI <code>" from a member starts your emergency for 1 to 50 min, "EAI STOP <code>" ends it; answers "EAI ON nmin" / "EAI OFF"; no answer to a wrong code or sender; off by default
- [b] Emergency signal on the channel: half-second beeps every 2.5 s, or the microphone open 50 s of every 60; "SOS DE call" in Morse at the start and every 10 min
- [b] Man down: no key for 5 to 30 min starts the emergency, with a warning 30 s before
- [b] ARTS as Yaesu's: with the channel's or the VFO's DCS code, a poll of about a second every 25 s (15 / 30), IN RANGE / OUT OF RANGE (four polls unheard) with a banner and chimes, callsign in Morse every 10 min (Morse app > CW beacon > Mode: ARTS); not tried against a Yaesu
- [b] Clock: set by the GPS, it runs by itself afterwards (it froze when the GPS was turned off); a 1980 date from a module with no time yet is not taken
- [b] Time with no GPS: from the UTC stamps of APRS stations (two packets within two minutes of each other; no date), or typed as local time and date (Clock, Down)
- [b] Clock app: seconds, day of the week, UTC beside local time, the source of the time and its age
- [b] Tone app: CTCSS (50 tones, a Goertzel bank over one second) and DCS (104 codes, Golay 23,12) found from the flat discriminator audio; every inverted code is given by its name the right way up; #: the audio the other way up (to be settled on a radio); nothing is heard while it listens
- [b] VFO tone for both ways, transmit only, or its own receive tone (P1 P2 and Up Down in the Tone app); both tones go to the memory
- [b] CW beacon (Morse app, Down): a text every 1 to 60 min with {CALL}, {LOC} and {VBAT} as the APRS LoRa+ tracker, five texts or the one typed, one-second dashes at high / mid / low power after it; waits for a quiet channel, any key stops it
- [b] Fox (ARDF): MOE, MOI, MOS, MOH or MO5 in its minute of every five by the clock, ended with the callsign; MO homing beacon
- [b] Scan: moves on from a digital channel 3 s after the call ends (it never did: upstream issue 37)
- [b] Pager: POCSAG 512 / 1200 / 2400 from the flat discriminator audio, BCH with two bits corrected (upstream pull request 32, 14FRS1718)
- [ ] 9600 baud G3RUH: not possible on the DM-32 (8 kHz receive audio filtered for voice, AFSK from the tone generator)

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
