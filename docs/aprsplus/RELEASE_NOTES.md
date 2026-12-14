# WAVE-X+ 2.0.0 · release notes · notas de la versión

*WaveX 1.5 + APRS+ for the Baofeng DM-32. Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

Files · Ficheros: `wavexplus-dm32-2.0.0.bin` and its installer `wavexplus-dm32-2.0.0-installer.html` (open it in Chrome or Edge · ábrelo en Chrome o Edge).

> Built and checked on the PC (tests and simulator); most of it not yet tried on a radio. · Compilado y comprobado en el PC (pruebas y simulador); la mayor parte aún sin probar en una radio.

## English

- **WAVE-X+ 2.0.0**: the fork's own name and version (WaveX 1.5 underneath). New start-up screen: the WAVE-X+ logo, *Radio · APRS+ · Data network* and *by EA7JRS*. About: version, and the donation QR code (paypal.me/ea7jrs).
- **APRS FSK 4800** with the APRS LoRa+ trackers and iGates (2FSK 4800 bit/s, 1.2 kHz, G3RUH scrambler; AX.25, FX.25, IL2P). Its frequency follows the IARU 70 cm band plan: 432.500 MHz in Regions 1 and 3, 433.025 MHz in Region 2. The trackers and iGates must use the same frequency, at 4.8 kbps, 1.2 kHz, BT 0.5.
- **Every APRS setting in the APRS app** (`9`): the modem (AFSK 1200, FSK 4800 or Off), both frequencies, the path and the heard notice are there now, not in Settings.
- **From the Yaesu FT5DE**: my position (GPS, typed, memories P1-P10), position ambiguity, speed/course on or off, notice, sound and station list by kind of packet, SmartBeaconing Custom, own digipeater paths, 5 status texts, 8 standard messages, message groups and bulletins, units and DMS coordinates; your GPS in C4FM as a Yaesu sends it, the C4FM talker's distance and direction, the compass following the last digital talker; the two-tone CTCSS pager; 10 DTMF memories.
- **D-STAR reflectors**: DStarGateway's list and PA7LIM's BlueDV lists (DPlus, DExtra, DCS): 295 REF, 612 XRF, 548 DCS, the lettered ones too.
- Also since the last build: GPS heading, averaging and error; standard APRS symbols, the list by the last heard, the heard notice, a station's last packet, the list filter; YSF DG-ID per channel; DMR reflectors and XLX as DMRGateway takes them.

Not tried with a Yaesu radio: the GPS in C4FM and the pager (Yaesu does not publish how fast its radios switch the two tones).

## Español

- **WAVE-X+ 2.0.0**: nombre y versión propios del fork (WaveX 1.5 por debajo). Nueva pantalla de arranque: el logo de WAVE-X+, *Radio · APRS+ · Data network* y *by EA7JRS*. Acerca de: la versión y el QR de donativo (paypal.me/ea7jrs).
- **APRS FSK 4800** con los trackers e iGates APRS LoRa+ (2FSK 4800 bit/s, 1,2 kHz, aleatorizador G3RUH; AX.25, FX.25, IL2P). Su frecuencia sigue el plan de bandas de 70 cm de la IARU: 432,500 MHz en las regiones 1 y 3, 433,025 MHz en la región 2. Los trackers e iGates deben usar la misma frecuencia, a 4,8 kbps, 1,2 kHz, BT 0,5.
- **Todos los ajustes de APRS en la app APRS** (`9`): el módem (AFSK 1200, FSK 4800 u Off), las dos frecuencias, la ruta y el aviso de estación oída están ahí, ya no en Ajustes.
- **Del Yaesu FT5DE**: mi posición (GPS, tecleada, memorias P1-P10), ambigüedad de posición, velocidad/rumbo sí o no, aviso, sonido y lista de estaciones por tipo de paquete, SmartBeaconing a medida, rutas de digipetidor propias, 5 textos de estado, 8 mensajes estándar, grupos de mensajes y boletines, unidades y coordenadas en grados, minutos y segundos; tu GPS en C4FM como lo envía un Yaesu, distancia y dirección de quien habla en C4FM, la brújula siguiendo al último que habló en digital; el buscapersonas de dos tonos CTCSS; 10 memorias DTMF.
- **Reflectores D-STAR**: la lista de DStarGateway y las de BlueDV de PA7LIM (DPlus, DExtra, DCS): 295 REF, 612 XRF, 548 DCS, también los de letras.
- Además, desde la última compilación: rumbo, promediado y error del GPS; símbolos APRS estándar, lista por la última oída, aviso de estación oída, último paquete de una estación, filtro de la lista; DG-ID de YSF por canal; reflectores DMR y XLX como los toma DMRGateway.

Sin probar con una radio Yaesu: el GPS en C4FM y el buscapersonas (Yaesu no publica a qué ritmo alternan sus radios los dos tonos).

[![PayPal](https://img.shields.io/badge/PayPal-donate%20·%20donar-00457C?logo=paypal&logoColor=white)](https://paypal.me/ea7jrs)
