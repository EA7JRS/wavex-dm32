# WAVE-X+ 2.0.0 para la Baofeng DM-32: funciones en detalle

*Firmware WAVE-X+ 2.0.0 (WaveX 1.5 + APRS+). Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

[English](../en/FUNCTIONS.md) · [Especificaciones](ESPECIFICACIONES.md) · [Manual de usuario](MANUAL_USUARIO.md) · [Índice](../README.md)

Este documento recoge lo que APRS+ añade a WaveX (ahora sobre la 1.5), función a función: qué hace, dónde está, cómo funciona por dentro y en qué archivo fuente está. Las funciones de base de WaveX (canales, zonas, VFO, llamadas DMR, apps Call y Text...) están en la [guía](../../GUIDE.md) y las [funciones](../../FEATURES.md) de WaveX (en inglés).

Cada función indica si ya está **en WaveX 1.5** (empezó aquí y WaveX la incorporó a su manera), si se **envió a WaveX** en una pull request aún abierta, o si está **solo en este fork**.

---

## 1. APRS

### 1.1 La app APRS (WaveX 1.3, rehecha a partir de APRS LoRa+)

Estaciones oídas (se guardan 16) con distancia y rumbo, tus propias balizas, mensajes, mapa y *Setup*. Emite en *APRS setup (`9`) > **AFSK 1200*** (144,390, 144,800, 145,175, 144,575, 144,640, 144,930, 145,570, 145,525, 145,825 ISS, 144,660 Japón, 144,620 Corea del Sur, o **Custom**: cualquier frecuencia de 144-148 MHz tecleada en kHz, como la 144,630 de la India; la fila la muestra) con la ruta de ***APRS path*** (WIDE1,2 / WIDE2-1 / WIDE2-2 / WIDE1-1 / ninguna; 145,825 siempre sale con `ARISS,WIDE2-1`).

- Decodificación: Mic-E, posiciones comprimidas y sin comprimir, objetos, ítems, mensajes con ack, estado, telemetría, meteorología; FX.25 e IL2P además de AX.25.
- Demodulador: tres decisores en paralelo (plano; cada tono frente a su propio nivel, como Dire Wolf; el audio con paso alto a 1 kHz, idea de la segunda vía de RadioFoundry). En la pista 2 del CD de WA8LMF (con deénfasis), antes 520 tramas, ahora 918. `src/afsk.c`, `src/ax25.c`, `src/fx25.c`, `src/il2p.c`.
- *Setup*: baliza sí/no, perfil de baliza inteligente, formato (sin comprimir / comprimido / Mic-E), FEC (AX.25, FX.25, IL2P), símbolo elegido en una rejilla, emergencia (Mic-E Emergency cada minuto, OK dos veces).
- Mapa con las estaciones y las radiobalizas de 406 MHz oídas (la línea de costa se quitó de este fork por la flash).
- Mensajes guardados en flash, textos rápidos (P1/P2), borrado, destinatario elegido entre las estaciones que admiten mensajes.

### 1.2 Vigilancia de grupo, GM y EAI — en WaveX 1.5 (EAI por mensaje: solo en este fork)

Hasta cinco indicativos vigilados como **IN** o **OUT** de alcance por sus balizas APRS (como el monitor de grupo del tracker APRS LoRa+). Aviso cuando uno cambia; `ping` opcional (contestado con `pong, 73!`). **Página del grupo** (`5` en la lista APRS): cada miembro con distancia, rumbo y antigüedad; `#` radar; `*` ping a uno, `0` ping a todos; GO TO; texto rápido a todos los que están en alcance.

**EAI** (Emergency Automatic Information): `EAI <código>` en un mensaje de un miembro del grupo inicia tu emergencia a distancia; mientras dura, la radio emite pitidos o abre el micrófono en el canal, además de las balizas APRS; **hombre caído** tras un número de minutos sin pulsar ninguna tecla. Las emergencias nunca se retienen por el ciclo de trabajo ni por el plan de bandas.

### 1.3 APRS QSY — en WaveX 1.5

Una estación u objeto que anuncia su frecuencia de voz (`146.940MHz T100 -060 R25k`, o un objeto llamado `146.94-R`) la muestra en su ficha; `0` lleva el VFO allí con desplazamiento y tonos, como hace el tracker APRS LoRa+.

### 1.4 Hora desde APRS

Sin hora del GPS, el reloj se pone con la hora UTC de dos estaciones APRS que coincidan.

### 1.5 Posiciones de los modos digitales

| Origen | Se muestra como |
|---|---|
| GPS Info de DMR (embebido) y LRRP | estación oída por DMR, indicativo de la lista de DMR ID, talker alias o ID |
| D-PRS de D-STAR (GPS-A) o NMEA en los datos lentos | estación oída por D-STAR (`src/dprs.c`) |
| Radios Yaesu C4FM con GPS (FT-2D, FT-3D, FT5D, FTM-400, FTM-300, FT-991A…) | estación oída por C4FM, con el modelo de la radio |
| LSD marina con posición | un barco (su MMSI) |
| Radios M17 con GNSS en el META de la LSF (OpenRTX: MD-UV380, Module17...) | estación oída por M17: casa, coche o persona según su tipo, rumbo, velocidad, altitud y su texto META |

Todas tienen distancia, rumbo, GO TO y cuentan para el grupo. Con *Settings > DMR & digital > **Share GPS*** activado, tu posición va como GPS Info en tus llamadas DMR (una de cada cuatro supertramas, nunca con privacidad activada) y como D-PRS en tus emisiones D-STAR (tocall `APZWVX`, ruta `DSTAR*`), y como META GNSS en la LSF de tus emisiones M17 (como lo envía OpenRTX).

### 1.6 Ventana de alerta — solo en este fork

Como la app, el plotter y la Display de APRS LoRa+: una estación APRS en emergencia, una radiobaliza de 406 MHz o una llamada LSD de socorro o urgencia (o una llamada a tu MMSI) abre una ventana sobre cualquier pantalla: quién, distancia y dirección, posición, hora. OK: GO TO; `*`: su ficha; Back: cerrar. Vuelve a sonar cada 10 s durante un minuto; la misma, una vez cerrada, calla 10 minutos; varias esperan su turno («1 of 2»). `src/alert.inc`.

### 1.7 Lista por la última oída, aviso de estación oída y símbolos estándar — solo en este fork

`src/aprs.c` `st_get`: una estación oída otra vez sube arriba (`aprs_ui_moved` mantiene la fila elegida y la ficha abierta en su estación); `aprs_heard_last` da la última oída (posiciones, objetos, estado; no mensajes) y si es nueva. `src/aprs_ui.inc` `aprs_heard_banner`: el aviso con la app APRS cerrada (APRS setup > Heard: fila 101 de Ajustes, byte 22 de xplus). Símbolos: `tools/gen_aprs_syms.py` convierte los PNG de 24 x 24 de aprs.fi (`tools/aprs-symbols`, github.com/hessu/aprs-symbols en f2286a9, OH7LZB; origen de cada símbolo en su COPYRIGHT.md, dos con CC BY-SA 2.0: /= y \\L) en `src/aprs_syms.h`: 192 dibujos, cada uno con 16 colores y alfa, 4 bits por píxel (unos 64 KB); el carácter superpuesto es una tercera tabla mezclada sobre el símbolo alternativo. Nombres del índice de símbolos APRS (github.com/hessu/aprs-symbol-index, CC BY-SA 4.0) en `src/aprs_symnames.h`. Fuera: /M, /Z, \\K (logotipos de marcas) y los códigos que el índice no tiene.

### 1.8 Último paquete de una estación, filtro de la lista y guías de aprs.world — solo en este fork

Como la ficha y las listas de la app APRS LoRa+. `src/aprs.c` `raw_keep` / `aprs_raw_of`: la última trama de las 6 últimas estaciones como texto TNC2 (110 caracteres cada una); `src/aprs_ui.inc` `aprs_pkt_draw` (ficha, `2`): LAST PACKET, DECODED (tipo y modo, nombre y código del símbolo, significado del SSID, radio) y HOW IT GOT HERE (quien la envió, cada estación con `*` de la ruta con el alias WIDEn que va detrás, la última = a quién se la oíste). Filtro de la lista (`3`): todas, en movimiento (velocidad > 0), meteorológicas (ST_WX), digipetidores e iGates (símbolos `#`, `&`, `r`), objetos; el cursor sigue en su estación aunque la lista se mueva. De las guías de aprs.world (aprs.world/guides): `aprs_group_addr` (BLNn, BLNnGRUPO, NWS, SKY, CWA, ALL, QST, CQ) se muestran como boletines y nunca se confirman; un mensaje a un grupo sale una vez, sin número (MS_GROUP); reintentos a los 30 s, 1, 2, 5 min y 15 min más antes de «not delivered» (la hora de facto de la guía, acortada como en la app APRS LoRa+ para no cargar el canal); a una estación -12 (baliza de un solo sentido) no se le ofrecen mensajes; símbolos por SSID: -2 digipetidor (`/#`), -10 pasarela a internet (`I&`). Ya estaba como dicen las guías: destinatario de 9 caracteres, como mucho 67 caracteres sin `|`, `~`, `{`, los duplicados se vuelven a confirmar, no se confirma una confirmación, digipetidor de relleno WIDE1-1 que traza, las rutas (WIDE1-1,WIDE2-1 de serie), los superpuestos comprimidos a-j, las frecuencias de cada país.

### 1.9 APRS FSK 4800 con los trackers APRS LoRa+ — solo en este fork

`src/fsk48.c`: 2FSK a 4800 bit/s sobre la capa física de los modos digitales (el HR_C7000 a 4800 símbolos/s, un bit por símbolo a ±1,2 kHz, como el GMSK de D-STAR). Envío: `ax25_tx_kind` elige AX.25, FX.25 o IL2P según el FEC de APRS setup; HDLC, NRZI desde el nivel 0 y el aleatorizador x^17 + x^12 + 1 como `ax25_g3ruh.cpp` de los trackers (IL2P sin NRZI ni aleatorizador, como el suyo), así que la línea es la suya bit a bit; preámbulo de banderas, cola, símbolos a la cola compartida (`fsk48_chunk`, 144 por bloque de 30 ms). Recepción: el discriminador plano a 24 kHz (tap 15, 5 muestras por bit): seguidor de continua, reloj por cruces por cero interpolados (un dieciseisavo por cruce, nunca pasando el final de un bit), suma de las muestras centrales, desaleatorizador, `ax25_rx_bit2` (el HDLC con el bit de línea para IL2P); tres banderas a 8 bits marcan el canal ocupado. `src/radio.c` `radio_set_aprs_fsk` (APRS setup > Modem: fila 102 de Ajustes, byte 23 de xplus, 2 = Off con `radio_set_aprs_off`; la frecuencia en el registro LPS4 de xplus, `XP_FSKHZ`), la baliza y `radio_aprs_raw` por `phy_tx_begin`; solo se oye donde está sintonizada la radio. `tests/fsk48_test.c` (en `make test`): FSK gaussiano BT 0,5 y FSK simple a 24 kHz con nivel, continua, ±150 ppm, fase, inversión y ruido; el codificador de los trackers en el nuestro y el nuestro en su decodificador; 973 comprobaciones. Tramas leídas de 50 (AX.25 / FX.25 32 / IL2P) según Eb/N0: 14 dB 50/50/50, 12 dB 47/50/49, 10 dB 22/50/41, 8 dB 0/12/7.

---

### 1.10 Las funciones del Yaesu FT5DE — solo en este fork

De los manuales APRS, GM y avanzado del FT5DE. `src/aprs.c` / `aprs.h`: el registro APRS crece (tras `eai_code`; uno anterior se aprovecha, los campos nuevos con `ext_defaults`): ambigüedad (`aprs_fmt.c`: el normal deja en blanco las cifras de minutos, Mic-E pone Z / L en el destino, el comprimido sale normal), sin velocidad/rumbo, mi posición (GPS, tecleada, P1-P10: `aprs_my_pos`, `aprs_has_pos`, balizas y distancias sin GPS), aviso, sonido (`aprs_ring_new`) y lista por tipo (`APK_*`), SmartBeaconing Custom (`sb_now`), rutas propias (`frame`, hasta 8 digipetidores), cinco textos de estado, 8 mensajes estándar, grupos G1-G5 y boletines B1-B3 (`grp_match`: un mensaje a un grupo se muestra y se envía una vez sin número), los códigos del buscapersonas y 10 memorias DTMF. `src/aprs_ui.inc`: las filas de setup y sus páginas (`AV_SUB`); `src/wx11.inc`: entrada de latitud y longitud. C4FM: `src/ysftx.c` mete nuestra posición (`ysf_gps_encode`) en el DCH de las tramas 6 y 7 con Share GPS (`tests/dig_air_test.c` la vuelve a leer con el receptor); la pantalla principal muestra distancia y dirección de quien habla en C4FM; el `5` de la brújula sigue al último que habló en digital. `src/tonefind.c`: dos tonos CTCSS alternados (`pair_a`, `pair_b`, `pair_n`; `tests/tonefind_test.c`: alternados de 250 ms a 1 s, 10 de 10; un tono solo nunca es un par), `radio_pager_call` (`rf_tx_ctcss`), la página Pager de la app Tone; `src/extras.inc`: memorias DTMF. La búsqueda de DCS ya estaba (Tone scan). `tests/aprs_core_test.c`: ambigüedad, posición tecleada, ruta propia, grupos.

## 2. Navegación

### 2.1 GPS y brújula con GO TO

App GPS, página 2 (Up/Down): rosa con el rumbo arriba (`#`: norte arriba; `0`: verdadero o magnético), COG, velocidad, altitud, el error probable (ERR, del HDOP), locator, declinación magnética y cuánto fiarse del rumbo (2.5). Con un destino (GO TO en una ficha APRS, un waypoint, una radiobaliza o una llamada LSD) una flecha lo señala, con distancia, demora, cuánto girar y el tiempo que falta. La radio no tiene magnetómetro: el rumbo es el del GPS, o por debajo de 10 km/h la dirección recorrida (2.5). Fórmulas de círculo máximo del proyecto APRS LoRa+. `src/nav.inc`, `src/geo.c`.

### 2.2 VOR — quitado de este fork

*Tools > VOR ident* (WaveX 1.5) no está en este fork: su lista mundial de VOR ocupaba 43 KB de flash para una herramienta ajena a la radioafición. La banda aérea se sigue recibiendo en AM, y el decodificador Morse sigue leyendo el indicativo de un VOR en cualquier frecuencia sintonizada.

### 2.3 Waypoints

Tres lugares (*Tools > Waypoints*); `#` GO TO.

### 2.4 Lectura del GPS según NMEA 4.11 — solo en este fork

`src/gps.c` lee RMC, GGA, GSA, GSV, **GNS** y **ZDA** de cualquier talker. El **indicador de modo** de RMC (NMEA 2.3) decide si hay posición: E (a estima), M (manual), S (simulador) y N no lo son; la V del campo 13 (4.10: «sin estado de navegación») es lo que mandan los módulos con una posición buena y no se tiene en cuenta. La calidad 6-8 de GGA (estimada, manual, simulador) no da altitud. GNS (el fix multiconstelación que algunos módulos mandan en lugar de GGA) da satélites, HDOP y altitud; ZDA pone el reloj igual que RMC. Los IDs de sistema 1-6 de NMEA 4.11 (6 = NavIC) y los talkers GI / GQ cuentan como «otros» sistemas. `tests/gps_test.c`.

### 2.5 Rumbo, promedio, saltos y ajuste del módulo — solo en este fork

`src/gps.c` (`fix_kept`): **rumbo**: desde 10 km/h el rumbo de RMC (suavizado circular, peso 5/8; `hdg_conf` 2); más despacio, la demora de cada 15 m o más recorridos desde un punto de anclaje (peso 4/8; `hdg_conf` 1); parado se conserva (`hdg_live` 0). La brújula, la línea de rumbo del mapa, la página de satélites y la baliza APRS usan `gps.hdg10`. **Promedio**: parado se suman las posiciones (600 como mucho, luego se suelta la mitad más antigua); a 50 m vuelve a empezar; `gps_best()` lo da tras 10 posiciones (pantalla GPS, waypoint «aquí», baliza APRS). **Error**: `gps_error_m()` = HDOP x 5 m, entre 2 tras 40 posiciones promediadas y entre 3 tras 90. **Saltos**: una posición más lejos del doble de lo que permite la velocidad (al menos 50 km/h) en el tiempo desde la anterior, + 100 m, se descarta (`gps.jumps`); tres seguidas se aceptan; tras un minuto sin posición vale cualquiera. **Ajuste del módulo**: `gps_setup()` envía `$PCAS04,7` (GPS+BeiDou+GLONASS) y `$PCAS11,2/3/4` (a pie, coche, mar) por `gps_send()` (`src/board.c`, UART1) con la primera sentencia tras encenderlo; no se sabe si la RX del módulo está conectada (experimental). El primer `$GPTXT` del módulo (que no sea el de la antena) se guarda en `gps.txt`. Distancias en tierra plana y un atan en enteros (0,1 grados), sin coma flotante. `tests/gps_test.c` (recorrido a pie con rumbo que baila, en coche, parado, un salto de 3 km, las sentencias de ajuste y sus sumas).

---

## 3. Satélites — en WaveX 1.5

App SAT, como la pestaña SAT de APRS LoRa+:

- Lista ordenada por el próximo pase con cuenta atrás; los pases bajos, atenuados.
- Pase calculado al segundo (SGP4), por dónde sale, culmina y se pone, los dos pases siguientes, la antigüedad de las órbitas.
- Página del **cielo** con la trayectoria del pase; página de **apuntado** con la esfera de APRS LoRa+ (rumbo arriba al caminar).
- **Doppler** en cada enlace por separado (el de 70 cm se mueve tres veces más que el de 2 m), con el desplazamiento a la vista, un ajuste de ±5 kHz (`*` `#`) y el tono de 74,4 Hz que activa el SO-50 (`0`).
- Alarma de pase 5 o 10 minutos antes (*Settings > Scan & more > Pass alarm*).

`src/sat_ui.inc`, `src/sats.c`, `src/sgp4.c`.

---

## 4. Control desde el ordenador

### 4.1 CAT para satélites y la caja del APRS LoRa+ Rotor — enviado a WaveX (PR #110)

*Settings > Scan & more > Cable = **CAT*** (Kenwood TS-2000, modelo 2014 de hamlib), y **rigctld** en el puerto 4532 con *Cable = **Network***. Los dos comparten el mismo estado (`src/cat.inc`):

- **VFO A y B con split**: recibe por A y emite por B. Kenwood `FR`/`FT`/`FA`/`FB`; hamlib `S`, `I`, `V`. Antes `FB` sintonizaba la radio como `FA` y el split se ignoraba.
- **CTCSS** de emisión (`TN`/`TO`; hamlib `C`, `U TONE`) y de recepción (`CN`/`CT`; hamlib `U TSQL`).
- **Modo**: `MD4` FM, `MD2` USB, `MD5` AM; hamlib `M FM / USB / AM`. LSB se rechaza (el receptor de BLU es USB).
- **Estado**: `IF` con VFO, split, tono y desplazamiento; `OS`/`OF` desplazamiento; `DA0`.
- **Doppler sin desgastar la flash**: `radio_cat_tune()` solo resintoniza si hay un cambio, espera al final de una emisión y guarda la frecuencia 20 s después del último cambio.

Comprobado con los motores Kenwood y rigctl de la propia caja del APRS LoRa+ Rotor (por el cable, o rigctl a 10.73.0.1:4532), que llevan el Doppler de subida y bajada, el split, el modo y el tono de subida. Los programas que cambian de VFO en vez de usar split (el *Duplex TRX* de Gpredict) no sirven con un solo receptor; un cambio que llega emitiendo se aplica al soltar el PTT.

> La DM-32 no gobierna un rotor: es la caja del rotor la que gobierna la radio.

### 4.2 KISS TNC con cola — enviado a WaveX

Las tramas del ordenador esperan en una cola de 800 bytes y salen con persistencia p (se usan TXDELAY, P, SlotTime y FullDuplex). Puerto KISS: 0 según el *Setup* de APRS, 1 AX.25, 2 FX.25, 3 IL2P.

### 4.3 Winlink por KISS — enviado a WaveX (PR #107)

*Settings > Scan & more > **KISS on = Channel***: KISS trabaja donde está sintonizada la radio (canal FM o VFO) en vez de en la frecuencia APRS; las tramas salen por la frecuencia de TX del canal cuando está libre, dentro de los segmentos de datos del plan de bandas. Las tramas S y U de AX.25 (15 bytes: SABM, UA, RR, DISC) ahora se aceptan en los dos sentidos. Con Pat o Winlink Express (Packet, KISS TNC) es Winlink a una pasarela RMS de packet en VHF/UHF a 1200 baudios; vale cualquier programa de AX.25 en modo conectado. Usa el puerto KISS 0/1 (AX.25) o 2 (FX.25): las pasarelas RMS no leen IL2P.

### 4.4 D-RATS — enviado a WaveX (PR #108, necesita la #102)

*Settings > Scan & more > Cable = **D-RATS***. Ver [Especificaciones §5.5](ESPECIFICACIONES.md#55-d-rats). Chat, formularios, correos cortos y archivos pequeños con radios ICOM y otras DM-32.

### 4.5 Salida NMEA a un plotter o navegador — solo en este fork

*Settings > Scan & more > Cable = **NMEA out***:

- Las líneas del GPS salen solo enteras, con la suma de control correcta y con 82 caracteres como máximo. ***NMEA talker = GP*** reescribe RMC, GGA, GLL, VTG y ZDA como `GP` para programas antiguos.
- ***NMEA waypoints*** = *GPWPL* o *Kenwood* (`$PKWDWPL`, como los dan el TH-D74 / TM-D710 a un Garmin o a un plotter): las estaciones y objetos APRS con posición (incluidos los barcos LSD y las estaciones DMR / D-STAR / C4FM) y las radiobalizas de 406 MHz en alerta, al oírlas con una posición nueva, y todas otra vez cada 5 minutos.
- Cada **llamada LSD** oída como `$CDDSC`, igual que una VHF marina la da al plotter.
- El **destino de GO TO** como `$GPRMB` cada 2 s: distancia, demora, velocidad de aproximación, llegada.

Formatos: [Especificaciones §5.7](ESPECIFICACIONES.md#57-nmea-out). `src/nmea_gen.c`, `src/nmeaout.inc`, `tests/nmea_gen_test.c`, `tests/nmeaout_test.sh`.

### 4.6 Registro de depuración — solo en este fork

*Settings > Scan & more > Cable = **Debug log***. Texto a 115200 8N1; los últimos 2 KB en `http://10.73.0.1/log` con *Cable = Network*.

---

## 5. Voz digital

### 5.1 Decisión blanda — P25 en WaveX 1.5; el resto enviado a WaveX

| Modo | Qué es blando |
|---|---|
| P25 | símbolos por integración y descarga (TIA-102.BAAA), Golay de IMBE por Chase, NID con ruido tolerado durante una llamada |
| M17 | Viterbi ponderado por la confianza del decisor; LICH por Chase |
| NXDN 4800 / 9600 | Viterbi ponderado; NXDN 9600 con su propio filtro RRC (roll-off 0,2); Golay de AMBE+2 por Chase (4800) |
| YSF | FICH e indicativos por Viterbi blando; voz DN por mayoría ponderada de sus tres copias; voz VW por Golay blando |
| D-STAR | duro (lo blando no ganaba nada: sus pérdidas son sincronías perdidas) |

`src/golay_soft.c`, `src/fsk4.c`, `src/p25.c`, `src/m17.c`, `src/nxdn.c`, `src/ysf.c`.

### 5.2 D-STAR mantiene el enganche — enviado a WaveX (PR #102)

El demodulador tomaba la polaridad de la sincronía de donde empezaba la trama anterior (datos, porque D-STAR solo tiene sincronía cada tres tramas); ahora conserva la polaridad de la última sincronía hallada. Antes, con algunos indicativos, se perdía el enganche de 15 a 18 veces por emisión. `src/fsk4.c`, `tests/dstar_lock_test.c`.

### 5.2.1 D-STAR aguanta sincronías perdidas — solo en este fork

D-STAR solo tiene sincronía de datos una vez por supertrama (cada 21 tramas, 0,42 s). El demodulador la buscaba en cada tercio de supertrama y soltaba el enganche tras tres fallos, así que una sola sincronía perdida hacía perder la supertrama y el enganche. Ahora solo la busca donde tiene que estar, allí le basta una coincidencia más débil, y mantiene el enganche hasta tres supertramas perdidas (1,7 s). El primer enganche sigue pidiendo dos sincronías completas, así que el ruido no arranca nada. Medido con `tests/dstar_air_test.c` (GMSK, ruido blanco, los filtros de la radio): tramas de voz correctas a C/N 7 dB del 63 % al 98 %, a 5 dB del 36 % al 79 %. También se probó la decisión blanda en las palabras Golay de la voz y no dio nada medible (+0,5 %), así que no está. `src/fsk4.c` (`sync_every`), `src/dstar.c`.

### 5.2.1b El principio de cada emisión D-STAR y M17 — solo en este fork

D-STAR: al encontrar la primera sincronía de datos se leen hacia atrás los 747 símbolos anteriores (sincronía de trama, la cabecera de radio de 660 bits y la primera trama de voz) y se decodifica la cabecera (Viterbi blando). Con el FCS correcto, los indicativos salen al momento y el enganche queda probado, así que la voz suena desde la primera trama (antes se perdía la primera supertrama, unos 0,4 s, esperando una segunda sincronía). Si se entra a mitad de la emisión, el FCS falla y todo funciona como antes. M17: la trama LSF anterior a la primera trama de flujo se lee igual (indicativos y META al momento, no 240 ms después por el LICH), y una «sincronía» con el preámbulo justo antes (la de la LSF, que es la del flujo invertida, o una coincidencia dentro de la LSF) se descarta, así que el enganche llega en la primera trama y suena toda la voz (142 → 164 tramas de Codec 2 en `tests/m17_loop.c`). `src/fsk4.c` (`fsk4_pre`), `src/dstar.c`, `src/m17.c`.

### 5.2.3 APRS: corrección de uno o dos bits — solo en este fork

Una trama de 1200 bd cuyo FCS falla por un bit erróneo, o dos seguidos (una muestra de tono errónea invierte dos bits por el NRZI), se corrige como hace FIX_BITS de Dire Wolf, y solo se acepta si después parece una trama APRS (direcciones válidas, UI, PID F0, texto). CD de prueba TNC de WA8LMF a 8 kHz: pista 1 949 → 976, pista 2 918 → 935 (Dire Wolf 927), pista 4 90 → 100; AX.25 con el ruido de `tests/aprs_test.c` 27 → 37 y 11 → 25 de 40. `src/ax25.c` (`fix_bits`).

### 5.2.2 GNSS y texto de M17 (META de la LSF) — solo en este fork

El campo META de la LSF, sin cifrado, como lo envían OpenRTX y la especificación M17 2.x: subtipo 1 una posición GNSS (latitud y longitud de 24 bits, altitud, velocidad, rumbo, tipo de estación), subtipo 0 un texto de hasta cuatro bloques de 13 caracteres. Una posición pone la estación en la lista APRS como oída por M17 (y en los waypoints NMEA, el mapa, GO TO y el grupo), con su texto META como comentario. Con Share GPS activado, tus emisiones llevan tu posición GNSS en la LSF (OpenRTX la muestra). `src/m17meta.c`, `src/m17.c`, `tests/m17meta_test.c`.

### 5.3 C4FM como en un Yaesu — enviado a WaveX

*Settings > DMR & digital > **DG-ID RX***: solo se oyen las emisiones con ese DG-ID (*All* = el 00 de Yaesu). **DG-ID por canal** (error 46): el campo de grupo de un canal YSF (byte 30 del registro, 1-99) es su DG-ID; `radio_dgid_sent()` elige el DG-ID escrito en Reflectors en este canal, luego el del canal, luego el de Reflectors (x[40]), luego el oído; `radio_dgid_cmd()`: las órdenes WIRES-X y DTMF salen con 00 en un canal con DG-ID propio (DGIdGateway: «DGId=0 for Wires-X»). *Edit channel* muestra la fila como DG-ID (*Radio's* = 0). `tests/dgid_test.sh`. Se leen las posiciones de las radios Yaesu con GPS (ver 1.5).

### 5.4 DMR

- **Roaming** (en WaveX 1.5; *Settings > DMR & digital > Roaming*: Off / On / Keep TG; *Roam below* −115…−90 dBm; *Roam after* 5 s…5 min; margen de 6 dB; un repetidor que no contesta se salta 5 min; SK2 o una tecla: *Roam now*). Enviado a WaveX.
- **Formato de texto** (*Text format* de WaveX 1.5: Standard, ETSI o TMS de Motorola, con sus respuestas y acuses): este fork manda el TMS de Motorola tras 16 CSBK de preámbulo, porque el servicio de SMS de BrandMeister solo contesta a esos.
- **Reflectores DMR+** en *DV > Reflectors* (PR #105): enlace 4001-4999, estado 5000, desenlace 4000, prefijo de DMRGateway (9 → 94370 para `PCRewrite=2,94000,2,4000,1001`); recordatorio: DMR+ en TG9, TS2.

### 5.5 Reflectores — en WaveX (DMR+: enviado, PR #105)

*DV > **Reflectors*** en un canal digital: enlazar, desenlazar, estado y eco para D-STAR (REF/XRF/DCS), M17 (M17-/URF), YSF (salas WIRES-X, DG-ID), P25 y NXDN (el grupo de conversación es el reflector, 9999 desenlaza, 10 loro), DMR como lo espera DMRGateway de G4KLX: 4000 / 5000 sin prefijo para BrandMeister y TGIF (PassAllPC, TGDynRewrite), 9990 loro, DMR+ (4001-4999, 5000, 4000, con el prefijo de PCRewrite), XLX (el control de usuario de DMRGateway.cpp con Base 64000: Base+4000+nnn enlaza XLXnnn, Base+1..26 el módulo A..Z, Base desenlaza, Base+1000 estado; se habla en TG 6). `src/gw.inc`, `tests/dmrplus_test.sh`. Lista de D-STAR (`src/dstar_refl.h`, `tools/gen_dstar_refl.py`): DStar_Hosts.json de DStarGateway junto con los nombres REF / XRF / DCS de las listas de BlueDV de PA7LIM (`tools/dstar_refl_pa7lim.txt`, leídas el 2026-12-14): 295 REF, 612 XRF, 548 DCS, primero los numerados y luego los de letras (DCSCAT, REFJPN...); `tests/dstar_refl_test.sh`.

**Salas WIRES-X y FCS** — en este fork (*DV > WIRES-X*, canal YSF, a través de un nodo con YSFGateway):

- **P1: todas las salas** del nodo y **P2: salas FCS** (una búsqueda WIRES-X de «FCS»), de 20 en 20 con el total; Arriba/Abajo y OK conecta a la elegida; P1/P2 en la lista: las 20 anteriores / siguientes. La respuesta del nodo (cerca de 1 KB en hasta cuatro bloques) se lee según llega, con su suma de control, en la memoria de la cascada del analizador de espectro, así que no gasta RAM.
- **Una sala FCS por su número**: tres cifras y `#` (290 → FCS00290). La radio envía las teclas DTMF `A290` dentro de su voz C4FM, como un equipo Yaesu, y YSFGateway enlaza esa sala FCS. Cinco cifras y `#` conectan una sala por su ID como antes; `*` desenlaza.
- Las teclas DTMF son las tramas de tono AMBE+2 que busca YSFGateway, bit a bit (`tests/wiresx_test.c` les aplica las propias reglas DTMF de YSFGateway); las peticiones y las respuestas largas se comprueban allí también contra el código WIRES-X de YSFGateway. `src/extras.inc`, `src/ysftx.c`, `src/ysf.c`.

### 5.6 Repetidores con su modo — en WaveX 1.5

*Zone > Repeaters*: los repetidores DMR, D-STAR, C4FM, P25, NXDN y M17 se abren en su modo con tonos en cada sentido, código de color, slot y grupo. Se cargan con `tools/repeaters.html` desde tu exportación de RepeaterBook (o un CSV de CHIRP / Anytone), el más cercano primero, sin subir nada a internet.

---

## 6. Receptores de seguridad y meteorología

### 6.1 Radiobalizas de 406 MHz — solo en este fork

*MARINE > **Distress beacons***: EPIRB / ELT / PLB de primera generación de Cospas-Sarsat en 406,031 MHz (P1/P2: 406,025 / 406,037). Se comprueban los dos códigos BCH y se corrigen dos bits dudosos en cada uno. Lista (alerta en rojo, autoprueba en gris; se guardan 6 balizas, una por Hex ID), ficha (Hex ID, protocolo, MMSI o número de serie, posición con distancia y demora, GO TO), `*`: **radiogoniometría en 121,5 MHz** (AM) con una barra de señal grande y su pico. Solo recepción; la radio nunca emite en 406,0-406,1 MHz. `src/b406.c`, `src/sar.inc`.

### 6.2 LSD (DSC) marina — enviado a WaveX (PR #106)

*MARINE > **Marine DSC***: UIT-R M.493 en el canal 70 de VHF (156,525 MHz), solo recepción.

- Receptor: 1200 baudios, 1300 Hz = 1, 2100 Hz = 0, cada tono correlado frente a su propio nivel (el preénfasis de FM no influye), puesta en fase, copias DX/RX combinadas (blando), ECC comprobado. Se guardan 8 llamadas; una repetición en 10 minutos se cuenta, no es nueva.
- Lista: socorro en rojo, urgencia en naranja, seguridad en amarillo. Ficha: quién llama, de quién se trata, naturaleza del peligro, posición con distancia y demora, hora, canal propuesto, GO TO. Las llamadas con posición van a la lista APRS como barco.
- **Tus MMSI** (hasta dos, `#`): una llamada a uno de ellos, o una llamada de zona sobre donde estás, abre la ventana de alerta como *DSC CALL FOR YOU*.
- **Escucha en el canal**: `#` sobre una llamada o en su alerta sintoniza el canal que propone (el 16 para socorro y urgencia sin canal). **Auto channel** (`*`) va solo allí con una llamada para ti o un socorro, como haría una radio marina. Back, o 5 minutos sin señal, vuelve al canal 70.
- El PTT no hace nada en la app, en el canal 70 ni en el canal escuchado: la DM-32 no es una radio marina homologada, y nunca se envía acuse de recibo.

`src/dsc.c`, `src/dscapp.inc`.

### 6.3 AIS de un receptor en el cable — solo en este fork

La radio no puede oír AIS (el GMSK a 9600 en 161,975 / 162,025 MHz necesita un discriminador plano de ±10 kHz; el FD6818 da audio de voz de 8 kHz). Con *Cable = **NMEA out***, un receptor AIS en el cable (dAISy, el transpondedor APRS LoRa+ MAPRS, la salida AIS de un plotter a través de un multiplexor...) le da sentencias `!AIVDM`: se leen los mensajes 1-3, 5, 14, 18, 19, 21 y 24 (`src/ais.c`). Los barcos entran en la lista APRS por su MMSI con su nombre, velocidad y rumbo (los 8 más cercanos; un SART activo siempre), con GO TO. Un **AIS-SART, MOB o EPIRB-AIS** activo abre la ventana de alerta en rojo; *Settings > Scan & more > **AIS alarm*** (CPA 0,5 / 1 / 2 mn en menos de 20 minutos) la abre en naranja por **riesgo de abordaje**, con tu rumbo y velocidad del GPS (`src/aisin.inc`). Formatos: [Especificaciones §5.8](ESPECIFICACIONES.md#58-entrada-ais-cable--nmea-out).

### 6.4 Meteorología — en WaveX 1.5

App Weather, cuatro páginas (P1/P2): **NOAA** (siete canales con un S-metro cada uno, el más fuerte primero), **Alerts** (cabeceras SAME decodificadas: qué, emitida, cuánto dura, dónde, quién), **APRS** (estaciones meteorológicas oídas, la más cercana primero, en cualquier parte del mundo), **Area** (hasta cuatro códigos de condado SAME; con alguno puesto, solo suenan sus avisos). `src/weather.inc`, `src/same.c`.

### 6.5 SSTV y SSDV

- **SSTV** (app): Martin M1, Scottie S1, Robot 36, PD 120. La radio se queda en FM mientras está abierta.
- **SSDV images** (*Tools*) — en WaveX 1.5: imágenes enviadas en FSK por el tracker y la app APRS LoRa+ (4800 bd ±1,2 kHz o 2400 bd), dibujadas según llegan los paquetes y guardadas en flash; en 434,000 MHz o en el canal en que estés. Por ejemplo, una eQSL desde la app APRS LoRa+.

---

## 7. Ayudas para operar

| Función | Dónde | Detalle |
|---|---|---|
| **Buscador de tonos** — en la 1.5 | *Tools > Tone scan* | el CTCSS o DCS de una señal en 1-2 s desde el audio plano del discriminador; OK lo guarda para RX y TX; `#` DCS invertido |
| **Baliza CW y zorro** — en la 1.5 | app Morse, Down | un texto cada 1-60 min con `{CALL}`, `{LOC}`, `{VBAT}`; rayas a potencia escalonada; zorro ARDF MOE…MO5 en su minuto de cada cinco, MO de búsqueda final; tono de 700 Hz en FM; espera a que el canal esté libre; cualquier tecla la detiene |
| **ARTS como el de Yaesu** — en la 1.5 | app Morse, Down, *Mode ARTS* | las dos radios con el mismo DCS; un sondeo de 1 s cada 15/25/30 s; IN RANGE / OUT OF RANGE tras cuatro sondeos; indicativo en Morse cada 10 min |
| **Reloj** — en la 1.5 (hora desde APRS: este fork) | app Clock | sigue en marcha sin hora del GPS; hora desde APRS o a mano (Down); segundos, día de la semana, UTC junto a la local, origen de la hora |
| **Analizador de espectro** — en la 1.5 | app SCOPE | ancho real, escala de frecuencias, marcador (`*` `#` mando) con frecuencia y nivel S, OK escucha allí, P1/P2 de señal en señal, retención de picos, ruido de fondo, cascada, ±1 MHz, centrar (`5`), pausa (`0`) |
| **ARS por región** — este fork (la 1.5: *Auto offset*, un solo plan) | *Settings > Channel > ARS* | el desplazamiento habitual del plan de tu región IARU para una frecuencia escrita en el VFO, también al moverse con Up/Down |
| **Región IARU** — en la 1.5 | *Settings > Zones & region > Region* | *Auto* (GPS, última posición o zona horaria) o R1/R2/R3 |
| **Plan de bandas IARU** | automático | en este fork bloquea; WaveX quiere una versión que solo avise para después de la 1.5 |
| **Solo bandas de aficionado** | automático | solo en este fork |
| **Barra de estado** — enviado | en todas partes | sobre de no leídos, batería en colores (verde ≥50 %, amarillo 30-50, naranja 15-30, rojo), barras de señal con los colores del S-metro, barras rojas de TX según la potencia |
| **LED All** — en la 1.5 | *Settings > Display & sound > LED* | emergencias en rojo intermitente, señal silenciada en naranja, no leídos dos destellos naranjas, barrido un destello corto, batería baja en rojo |
| **Temas APRS+** — en la 1.5 | *Settings > Display & sound > Theme* | APRS+ automático (sol en tu posición), claro, oscuro y nocturno en ámbar, rojo, verde o azul |
| **Audio RX/TX** — en la 1.5 | *Settings > FM / DMR & digital* | *Mic TX* para FM y otro para digital, *RX AGC*, *RX gain*, medidor del micrófono al emitir en FM |
| **Iconos IMAGES / MARINE** — este fork | inicio | IMAGES: SSTV, SSDV; MARINE: LSD, radiobalizas, barcos AIS (lista APRS). SSTV, SSDV y el receptor de 406 MHz comparten un búfer de 2 KB (`src/imgmem.h`, cada uno lo toma y empieza limpio): ~2,9 KB de RAM recuperados |
| **Icono DV y paso DV** — este fork | inicio; SK1 | Icono DV (donde estaba P25): *P25 trunking*, *Reflectors*, *WIRES-X*, *DMR check*; *Back* vuelve a DV. SK1: canal → FM → lista analógica (AM, SSB, CW) → lista DV (DMR, D-STAR, C4FM, P25, NXDN 4800 / 9600, M17); en cada una el último elegido resaltado, OK o su cifra; *Back* deja el modo; SK1 otra vez → la siguiente (analógica → DV → canales); desde un modo digital SK1 va a los canales. El decodificador Codec 2 de M17, el codificador MBE de D-STAR y los bits de trama de P25 funcionan de uno en uno (radio.c elige uno) y comparten un bloque de 11,6 KB (`src/dvmem.h`, cada uno lo toma y empieza limpio): ~8,2 KB de RAM recuperados |
| **Audio de voz digital** — este fork | todos los modos digitales | Repetición de tramas también en **DMR** (las reglas TIA-102.BABA que ya usan NXDN y C4FM) y **M17** (una trama perdida por ruido o que no llegó: la última buena otra vez, a 3/4, 1/2 y 1/4; una trama cuyo número no sigue es ruido que pasó el Viterbi: no se reproduce ni corta la llamada; D-STAR ya lo hacía). Filtro de voz de 250 Hz a 3,5 kHz (fuera zumbido y siseo). **Igualación de nivel**: modos y corresponsales llevados a un mismo volumen, despacio, dentro de ±6 dB (con el AGC apagado, antes de tu ganancia fija). La ganancia se desliza a lo largo de cada trama y un limitador suave redondea los picos. **Margen de arranque** de 40 ms, +20 ms tras cada corte dentro de una llamada (hasta 120 ms; −10 ms tras una llamada sin cortes); tras un corte se rellena antes de seguir (una pausa, no un tartamudeo). *Radio check*: *gaps N/M ms*. Los pitidos no se tocan. `tests/voice_test.c` |
| **Modo CW (A1A)** — este fork, experimental | SK1, lista analógica; *Settings > Mode* | Recepción: SSB 700 Hz por debajo del dial, el texto y las WPM del decodificador Morse en la tarjeta de inicio. Emisión: la portadora manipulada (flancos de coseno alzado de 5 ms en la excitación del PA, PA apagado con el manipulador arriba), el PTT como manipulador vertical con semi break-in de 0,8 s; la app *Morse*, la baliza CW y el zorro emiten A1A en este modo. Tipo CW en el plan de banda: Región 1 144,000 – 144,400 y 432,000 – 432,400 (tramos de balizas 144,400 – 144,490 y 432,400 – 432,490 separados), Regiones 2 y 3 en sus tramos de señal débil; solo con operador. CAT MD3. `tests/cw_test.sh`, `tests/rf_test.c`, `tests/bandplan_test.c` |
| **Recepción analógica: filtros y RX DSP** — este fork, experimental | *Settings > Channel > SSB filter, AM filter*; *Settings > FM > FM narrow, RX DSP* | El FD6818 es un BK4819 (ID 0x4819): su filtro 0x43 por modo. SSB y AM llevaban el más estrecho, 1,7 kHz (voz apagada): ahora 1,7 / 2,5 / 3,0 kHz (CW sigue en 1,7); FM estrecha puede recibir a 6,25 kHz. Control de ganancia de SSB / AM: mantiene 1,5 s en SSB y sube unos 30 dB/s (sin bombeo entre palabras). **RX DSP** (apagado de serie): el audio de recepción pasa por el procesador (lo toma el HR_C7000 y lo reproduce el camino de la voz digital): *Clean* (filtro de voz, igualación de nivel, limitador suave; en CW un paso banda de 700 Hz de unos 225 Hz), *+ Notch* (realce adaptativo de línea: un silbido fijo −45 dB, la voz intacta), *+ NR* (la predicción del mismo filtro con 1,25 ms de retardo: una nota en ruido de banda limitada, unos +5 dB de SNR), *Notch+NR*. Unos 80 ms más de retardo. Filas 91-94 de Settings en el sector propio del fork. `src/adsp.c`, `tests/adsp_test.c`, `tests/rf_test.c` |
| **MESSAGES y la bandeja** — este fork | inicio (icono de sobre) | Icono de grupo: *Inbox*, *APRS messages*, *Pager*, *Text* (*Back* vuelve a él); un círculo rojo con los no leídos. La bandeja (`src/inbox.c`) guarda una copia de cada texto cuando su origen lo recibe: APRS (mensajes y boletines), POCSAG, FLEX (capcode), DMR (ID del remitente), textos WaveX, D-STAR (MY y el mensaje de 20 caracteres, ya completo), M17 (origen y texto META). Se guardan 16, lo más nuevo arriba, con la hora; el mismo remitente y texto en 10 minutos cuenta una vez (D-STAR y M17 repiten el suyo). OK lo lee (luego atenuado), # lo abre en su app. Unos 1,2 KB de RAM. `tests/inbox_test.c` |
| **RDS de la radio FM** — este fork | radio FM (SK2) | tipo de programa (RDS / RBDS según la región), TP / TA (aviso al empezar el tráfico; el de otra red por EON, con su frecuencia), RT+ artista - título, hora CT (el reloj cuando no hay hora del GPS), AF: con señal débil 4 s prueba cada AF 60 ms y cambia si es 8 más fuerte y con el mismo PI, como mucho cada 20 s; deénfasis de 50 µs fuera de América. Los bloques C y D no traen marcas de error en el RDA5807: cada uno cuenta cuando llega dos veces igual. `src/rds.c` |
| **Paso de BLU** | *Settings > Channel* | 10 Hz, 100 Hz o 1 kHz al sintonizar BLU (los canales de llamada de 10/8/6/4 m, la compensación del preamplificador HF/6 m, la app CB y el paso automático a AM en 27 MHz: quitados de este fork) |
| **High power** | *Settings > Channel > High power* | la fila de la 1.5 (Full / 5 W); este fork empieza en 5 W, lo que dicen las dos homologaciones |
| **Pantalla de arranque** | al encender | la antena de WaveX y sus ondas sobre *WaveX+* (una imagen cargada desde la página de PC de WaveX la sustituye) |

---

## 8. Rendimiento y robustez

- **Ajustes guardados igual que en WaveX 1.5** (saved.x con la misma disposición), para que el CPS y el Channel Manager de WaveX los lean igual. Las filas propias del fork van después de las de la 1.5 (x[169..175]); el *Auto channel* de LSD y el prefijo DMR+ comparten x[177]; los dos MMSI y los saltos 41..56 de la zona WaveX van en un registro de flash propio del fork (`src/xplus.c`), guardado en dos sectores por turnos: un corte de corriente mientras se guarda deja la copia anterior.
- **Vigilancia de la pila**: cada 5 s la radio mira cuánta pila no se ha usado nunca; si alguna vez baja de 256 bytes, el mínimo se conserva tras un reinicio, un aviso lo dice una vez y Herramientas > Radio check muestra «Stack low N B» en rojo, un aviso antes de un fallo.

- La cadena de señal se compila con `-O2` (en WaveX 1.5) (demoduladores, FEC, vocoders, dibujo) y el resto para tamaño. *Settings > About* muestra la CPU, DSP/FPU y sus palabras de identificación.
- Sin parpadeo (issue #74; en WaveX 1.5): las pantallas que se actualizan solas se dibujan de una pasada.
- La voz M17 ya no desborda la pila (las tablas de Codec 2 usan el estado ocioso de AMBE).
- 2 KB más de RAM: los nombres DCS son una tabla en flash.
- SSTV, SSDV, *Distress beacons* y LSD mantienen la radio en FM mientras están abiertas (issue #88).

---

[![PayPal](https://img.shields.io/badge/PayPal-donar-00457C?logo=paypal&logoColor=white)](https://paypal.me/ea7jrs) APRS+ es gratuito; un donativo a EA7JRS ayuda a comprar radios de prueba.
