# WAVE-X+ 2.0.0 para la Baofeng DM-32: especificaciones

*Firmware WAVE-X+ 2.0.0 (WaveX 1.5 + APRS+) (rama `aprs-plus` de [EA7JRS/wavex-dm32](https://github.com/EA7JRS/wavex-dm32)). Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later. La base WaveX es de uv32-wavex, GPL-3.0.*

[English](../en/SPECIFICATIONS.md) · [Funciones](FUNCIONES.md) · [Manual de usuario](MANUAL_USUARIO.md) · [Índice](../README.md)

> **Estado.** Todo lo de este documento está compilado y comprobado en el PC (pruebas unitarias y simulador, `make test`). La mayor parte **aún no se ha probado en una radio ni en el aire**. Donde hay una cifra medida, se dice cómo se midió.

En la radio los menús y textos están en inglés; aquí se citan tal cual aparecen (*Settings*, *Tools*...).

---

## 1. La radio

| Elemento | Valor |
|---|---|
| Radio | Baofeng DM-32 (DM-32UV), portátil DMR Tier I/II |
| Homologaciones | FCC 2AJGM-DM32UV; examen de tipo UE B2507035 (RED) |
| CPU | C-SKY CK803S a 168 MHz (instrucciones DSP y FPU comprobadas al arrancar, *Settings > About*) |
| Transceptor de RF | FD6818 (receptor y módem FM; BLU y AM por su salida de banda base) |
| Banda base DMR | HR C7000 (módem DMR, vocoder AMBE+2) |
| Pantalla | TFT de 240 × 320, RGB565, sin memoria de imagen |
| GPS | módulo GNSS ATGM336H en placa (GPS, GLONASS, BeiDou, Galileo; QZSS y NavIC como «otros»), NMEA 0183 |
| Cable de programación | UART0, 115200 8N1 (conector K1) |
| Flash de programa | 0xDC000 = 901 120 bytes para el firmware |
| Tamaño del firmware | 806 148 bytes (`firmware/wavexplus-dm32-2.0.0.bin`), unos 95 KB libres (WaveX 1.5 sola: unos 690 KB) |
| RAM para la pila | 14 680 bytes libres; la cadena de llamadas más profunda más la interrupción más profunda, 3 968 bytes; margen de 10 712 bytes (`tools/stack_depth.sh`) |

## 2. Frecuencias y potencia

### 2.1 Recepción

| Margen | Modos |
|---|---|
| 16 MHz – 740 MHz | FM (ancha 25 kHz / estrecha 12,5 kHz), modos digitales en VHF/UHF |
| hasta 1300 MHz | con *Settings > Scan & more > Wide receive* activado (experimental) |
| 108 – 136 MHz | solo AM (banda aérea, VOR) |
| BLU | USB (por debajo de 10 MHz se rotula LSB por ser la banda habitual; no es un filtro de banda lateral), solo recepción, paso de 10 Hz / 100 Hz / 1 kHz |

### 2.2 Transmisión

| Regla | Valor |
|---|---|
| Límites de hardware aplicados | 136 – 174 MHz y 400 – 470 MHz, también con la radio desbloqueada (el amplificador llega a 480 MHz; nunca se ha probado por encima de 470) |
| Bandas de aficionado de tu región IARU | Región 1: 144 – 146 y 430 – 440 MHz. Región 2: 144 – 148, 222 – 225 y 420 – 450 MHz. Región 3: 144 – 148 y 430 – 440 MHz. Fuera de ellas: «Not amateur in Region n», con las bandas de la región en una segunda línea. Con la región desconocida, los márgenes de EE. UU. como antes |
| Plan de bandas IARU (2 m, 70 cm) | cada emisión debe caber en su segmento: Región 1 según el VHF Handbook 10.03 (febrero de 2026), Región 2 según su plan de 2016, Región 3 según R3-004 rev. 2 (2019). El PTT fuera del segmento se bloquea y se dice el motivo («Band plan: …») |
| Potencia | Low ~1 W, Mid ~5 W, High empieza en 5 W (lo que dicen las dos homologaciones); *Settings > Channel > High power > Full* devuelve el máximo del amplificador (~8 W UHF, 9 W VHF), como empieza WaveX 1.5 |
| Ciclo de trabajo | lo que la radio emite sola (balizas APRS, digirrepetidor, tramas del PC, baliza CW, zorro, ARTS, hotspot) espera mientras los últimos 6 minutos sumen 3 minutos en el aire (el 50 % de la homologación); el PTT y las emergencias (EAI) nunca esperan |
| Nunca se emite | 406,0 – 406,1 MHz (radiobalizas); VHF marina 156,000 – 162,025 MHz (no es una radio marina homologada); PMR446 446,0 – 446,2 MHz |
| Mensajes de rechazo | cada PTT rechazado dice su causa: margen del hardware (por debajo de 136, 174 – 400, por encima de 470 MHz), 406 MHz, VHF marina, PMR446, región y sus bandas, instalación solo de escucha, canal solo de recepción, plan de bandas, sintetizador sin enganchar (`rf_tx_why()` en `src/rf.c`; tabla en el Manual de usuario, 17). Las mismas comprobaciones en las secciones de RF A (FD6818) y B (FD6818B), sobre la frecuencia de emisión |
| Temporizador de emisión | *Settings > Channel > TX limit*: Off, 30 s, 1, 2, 3, 5 min |

## 3. Modos

| Modo | Recepción | Emisión | Notas |
|---|---|---|---|
| FM | sí | sí | CTCSS (50 tonos) y DCS (104 códigos, normal e invertido), tono de RX y TX separados |
| AM | sí | no | banda aérea y VFO |
| BLU | sí (USB) | no | banda base del FD6818; filtro de 1,7 / 2,5 / 3,0 kHz (*Settings > Channel > SSB filter*) |
| CW (A1A) | sí (BLU, nota de 700 Hz, decodificador Morse) | sí, experimental | portadora manipulada, flancos de coseno alzado de 5 ms, semi break-in de 0,8 s; solo en los tramos CW del plan de banda |
| DMR Tier II | sí | sí | código de color 0-15, TS 1/2, llamadas de grupo y privadas, talker alias, textos (*Text format* de la 1.5: Standard, ETSI o TMS de Motorola; aquí el TMS con 16 CSBK de preámbulo), respuesta a comprobaciones y avisos de llamada, GPS Info / LRRP, roaming, reflectores DMR+ |
| P25 fase 1 | sí | sí | C4FM con integración y descarga, Golay con decisión blanda (Chase), seguimiento de trunking |
| NXDN 4800 / 9600 | sí | sí | Viterbi con decisión blanda, Golay blando en AMBE+2 (4800) |
| YSF (C4FM) | sí | sí | DN y VW; filtro DG-ID; posiciones de las radios Yaesu; WIRES-X |
| M17 | sí | sí | Codec 2 3200; Viterbi blando, Chase en el LICH; la trama LSF leída al empezar; lee el META de la LSF (posición GNSS, texto) y envía la GNSS con Share GPS |
| D-STAR | sí | sí | AMBE; la cabecera de radio leída al empezar (Viterbi blando); datos lentos: D-PRS, GPS-A / NMEA, datos de D-RATS; el enganche aguanta hasta tres sincronías de supertrama perdidas |
| dPMR | no | no | quitado de este fork (no es de radioaficionado), como GMRS, MURS y PMR446 |
| APRS AFSK 1200 bd | sí | sí | AX.25, FX.25, IL2P; tres decisores |
| APRS FSK 4800 bit/s (EA7JRS) | sí | sí | AX.25, FX.25, IL2P; aleatorizador G3RUH; con el perfil FSK de los trackers APRS LoRa+ a 4,8 kbps, 1,2 kHz, BT 0,5; 420–450 MHz |
| POCSAG | sí | no | app del buscapersonas |
| SAME (NOAA) | sí | no | avisos meteorológicos |
| SSTV | sí | no | Martin M1, Scottie S1, Robot 36, PD 120 |
| SSDV FSK | sí | no | 4800 bd ±1,2 kHz o 2400 bd, sincronía 2D D4, Reed-Solomon |
| Cospas-Sarsat 406 MHz | sí | no | primera generación, 400 bit/s biphase-L |
| LSD (DSC) marina | sí | no | UIT-R M.493, canal 70 de VHF, FSK 1200 bd |
| AIS | solo por el cable | no | `!AIVDM` / `!AIVDO` de un receptor AIS externo; la radio no puede oír AIS (el GMSK a 9600 necesita un discriminador plano de ±10 kHz, el FD6818 da audio de voz de 8 kHz) |
| MCW (CW como tono de 700 Hz en FM) | sí (decodificador) | sí | baliza CW, zorro, identificación ARTS |

## 4. Rendimiento medido (en el PC)

| Prueba | Resultado |
|---|---|
| APRS, CD de prueba TNC de WA8LMF a 8 kHz (`make tnccd`) | pista 1: 976 tramas; pista 2 (con deénfasis): 935; pista 3: 100; pista 4: 100 (949, 918, 100, 90 sin corregir bits; Dire Wolf 1.8 con los mismos archivos: 978, 927, 100, 99) |
| APRS AX.25 con ruido (`tests/aprs_test.c`) | de 40 con ruido 0,5 / 0,6: 37 / 25 (27 / 11 sin corregir bits) |
| Voz P25 reproducida (`tests/p25_air_test.c`) | C/N 9 dB: 79 → 96 %; 8 dB: 57 → 87 %; 6 dB: 38 → 75 % (integración y descarga) |
| M17 a C/N 3 dB (`tests/dig_air_test.c`) | 67 % → 74-80 % de las tramas |
| NXDN 96 a 6 dB | 73 % → 90 % |
| Tramas YSF con FICH correcto a 5 dB | 70 % → 89 % |
| LSD (`tests/dsc_test.c`) | todas las llamadas oídas hasta un ruido σ de 0,15; 4/10 a 0,2; nada falso en 40 s de ruido |
| 406 MHz (`tests/b406_test.c`) | 37 de 40 ráfagas a C/N 10 dB con el reloj de la baliza desviado un 1 % |
| Tramas de voz D-STAR correctas (`tests/dstar_air_test.c`) | C/N 7 dB: 63 % → 99 %; 5 dB: 36 % → 79 % (ya no se pierde el enganche por una sincronía perdida); señal limpia: 98,6 % → 100 % (la cabecera de radio leída al empezar); solo ruido: nada |
| M17 desde el principio (`tests/m17_loop.c`, `tests/dig_air_test.c`) | la trama LSF leída al empezar: suenan todas las tramas de voz (142 → 164 tramas de Codec 2); C/N 5 dB 97,0 → 98,5 %, 8 dB 97,0 → 99,7 % |
| META de M17 (`tests/m17meta_test.c`, `tests/m17_loop.c`) | 21 comprobaciones: GNSS y texto como los genera OpenRTX se leen bien; los nuestros se releen; a través del LICH |
| Datos lentos de D-STAR (`tests/dvdata_test.c`) | 545 bytes, todos los valores posibles, salen iguales; unos 700 bit/s netos |
| NMEA (`tests/gps_test.c`, `tests/nmea_gen_test.c`, `tests/nmeaout_test.sh`) | 47 + 14 + 8 comprobaciones: modo de RMC, calidad de GGA, GNS, ZDA, NavIC; sentencias frente a sumas de control calculadas aparte |
| AIS (`tests/ais_test.c`, `tests/aisin_test.sh`) | 25 + 6 comprobaciones: los ejemplos de gpsd de los tipos 1, 5, 18 y 24 dan los valores que documenta; 14, 19 y 21 de un codificador aparte; CPA; SART; se quedan los ocho barcos más cercanos |
| CAT (`tests/cat_test.c`) | 41 comprobaciones; los motores Kenwood y rigctl de la caja del APRS LoRa+ Rotor conectados en bucle: 17/17 y 15/15 |

## 5. El cable de programación

*Settings > Scan & more > **Cable*** elige qué hace el cable. Todos los modos van a 115200 8N1.

| Cable | Qué es |
|---|---|
| PC link | las páginas de PC de WaveX (canales, ajustes, firmware, pantalla, APRS, SSTV, buscapersonas) |
| Hotspot | módem MMDVM para MMDVMHost / Pi-Star (DMR símplex, TS2) |
| KISS TNC | KISS para programas de APRS y packet (ver 5.2) |
| CAT | órdenes de Kenwood TS-2000 (ver 5.3) |
| NMEA out | las sentencias del GPS (comprobadas, talker GP opcional) y las de la radio: waypoints, llamadas LSD, GO TO; de entrada, AIS de un receptor (ver 5.7, 5.8) |
| Network | PPP: la radio en 10.73.0.1, página de estado en el puerto 80, rigctld en el puerto 4532 (ver 5.4), el registro de depuración en `http://10.73.0.1/log` |
| Debug log | líneas de texto con lo que hace la radio; los últimos 2 KB se guardan en RAM |
| D-RATS | el cable como puerto de datos D-STAR, como el de una radio ICOM (ver 5.5) |

### 5.1 Trama del enlace con el PC

`AB CD orden long(2, LE) datos suma8(orden .. datos)`; la respuesta lleva `orden | 0x80`. Las tramas del enlace con el PC también se aceptan en los modos KISS y Debug log.

### 5.2 KISS TNC

| Elemento | Valor |
|---|---|
| Tramas | FEND `C0`, FESC `DB` (`DC` / `DD`) |
| Órdenes | 0 datos, 1 TXDELAY, 2 P, 3 SlotTime, 5 FullDuplex |
| Puerto KISS | 0: según el FEC de *Setup* de APRS; 1: AX.25; 2: FX.25 (16 bytes de control); 3: IL2P |
| Longitud de trama | desde 15 bytes (tramas S/U de AX.25: SABM, UA, RR, DISC) hasta el máximo de AX.25 |
| Cola del ordenador | 800 bytes; salen con persistencia p cuando el canal está libre |
| Dónde trabaja | *Settings > Scan & more > **KISS on***: *APRS* (la frecuencia APRS, de serie) o *Channel* (donde esté sintonizada la radio: canal FM o VFO, en su frecuencia de TX, dentro de los segmentos de datos del plan de bandas) |

### 5.3 CAT (Kenwood TS-2000, modelo 2014 de hamlib)

Las órdenes terminan en `;`, y las respuestas también; se aceptan minúsculas; los espacios y CR/LF se ignoran. Una orden que la radio no tiene responde `?;`.

| Orden | Fijar | Respuesta a la lectura | Significado |
|---|---|---|---|
| `FA` | `FA00145500000;` | `FA00145500000;` | VFO A (11 cifras, Hz) |
| `FB` | `FB00145850000;` | `FBnnnnnnnnnnn;` | VFO B: la frecuencia de emisión con split |
| `FR` | `FR0;` / `FR1;` | `FR0;` | VFO por el que se recibe (0 A, 1 B) |
| `FT` | `FT0;` / `FT1;` | `FT1;` | VFO por el que se emite: split cuando es distinto de FR |
| `IF` | – | 38 caracteres | estado (ver abajo) |
| `MD` | `MD4;` FM, `MD2;` USB, `MD5;` AM | `MD4;` | modo; `MD1;` (LSB) y los demás: `?;`; los modos digitales se leen como 9 |
| `TN` | `TN01;` … `TN41;` | `TN13;` | tono CTCSS de emisión, número del TS-2000 (01 = 67,0 Hz … 41 = 250,3 Hz) |
| `TO` | `TO1;` / `TO0;` | `TO1;` | tono de emisión encendido / apagado |
| `CN` | `CN08;` | `CN08;` | tono CTCSS de recepción |
| `CT` | `CT1;` / `CT0;` | `CT0;` | silenciador por tono encendido / apagado |
| `OS` | – | `OS0;` / `OS1;` / `OS2;` | desplazamiento: ninguno, +, − |
| `OF` | – | `OF000600000;` | desplazamiento en Hz (9 cifras) |
| `SM` | – | `SM00015;` | S-metro 0-30 |
| `SQ` | – | `SQ0nnn;` | silenciador 0-255 |
| `TX` / `RX` | `TX;` / `RX;` | – | PTT (pasa por todas las comprobaciones de emisión; si se rechaza: `?;`) |
| `ID` | – | `ID019;` | TS-2000 |
| `PS`, `AI`, `DA`, `SP`, `RM` | – | `PS1;`, `AI0;`, `DA0;`, `SP0;`, `RM10000;` | encendida, sin información automática, sin modo datos, sin split por SP, medidor |

Respuesta de `IF`, tal como la leen hamlib y la caja del rotor (posiciones desde 0, contando `IF`):

| Posición | Ancho | Contenido |
|---|---|---|
| 0 | 2 | `IF` |
| 2 | 11 | frecuencia de recepción, Hz |
| 13 | 15 | `0000+0000000000` (paso, RIT/XIT, memoria) |
| 28 | 1 | TX (1) o RX (0) |
| 29 | 1 | modo (como MD) |
| 30 | 1 | VFO de recepción (0 A, 1 B) |
| 31 | 1 | barrido (0) |
| 32 | 1 | split (1) |
| 33 | 1 | tono: 0 apagado, 1 TONE, 2 CTCSS |
| 34 | 2 | número del tono |
| 36 | 1 | desplazamiento: 0, 1 +, 2 − |
| 37 | 1 | `;` |

**Doppler.** Las frecuencias fijadas por CAT o rigctld van al VFO con `radio_cat_tune()`: solo un cambio resintoniza y redibuja; un cambio durante una emisión espera a que termine; la frecuencia se guarda en los ajustes 20 s después del último cambio, no en cada paso.

### 5.4 rigctld (puerto 4532, Cable = Network)

Protocolo de red de hamlib, con los nombres cortos y largos de las órdenes. Comparte el estado del CAT (VFO A/B, split, tonos).

| Corto | Largo | Significado |
|---|---|---|
| `f` / `F hz` | `\get_freq` / `\set_freq` | frecuencia de recepción (emitiendo, `f` da la de TX) |
| `i` / `I hz` | `\get_split_freq` / `\set_split_freq` | frecuencia de emisión con split (VFO B) |
| `s` / `S 1 VFOB` | `\get_split_vfo` / `\set_split_vfo` | split encendido / apagado |
| `v` / `V VFOA` | `\get_vfo` / `\set_vfo` | VFO de recepción |
| `m` / `M FM 0` | `\get_mode` / `\set_mode` | FM, USB, AM (también PKTFM, PKTUSB); LSB: `RPRT -1` |
| `x` / `X` | `\get_split_mode` / `\set_split_mode` | como `m` / `M` (un mismo modo para los dos VFO) |
| `c` / `C 670` | `\get_ctcss_tone` / `\set_ctcss_tone` | tono de emisión en 0,1 Hz (60,0 – 260,0 Hz); `C 0` lo apaga |
| `u` / `U TONE 1`, `U TSQL 1` | `\get_func` / `\set_func` | tono de emisión / silenciador por tono; `u ?` / `U ?` responden `TONE TSQL` |
| `t` / `T 1` | `\get_ptt` / `\set_ptt` | PTT |
| `l STRENGTH` | `\get_level` | dB sobre S9; `l ?` responde `STRENGTH` |
| `\dump_state`, `\chk_vfo`, `\get_powerstat`, `q` | | como espera hamlib |

### 5.5 D-RATS

El cable es un puerto de datos D-STAR a 115200 8N1. En un canal D-STAR, los bytes del ordenador abren una emisión por sí solos cuando el canal está libre (voz en silencio, sin micrófono), viajan en los bloques de tipo 3 de los datos lentos por delante del GPS y la cabecera, y la emisión termina 0,6 s después del último byte. Los bloques de datos oídos van al ordenador. Unos 950 bit/s de datos lentos en bruto, unos 700 bit/s contando cabecera y final.

### 5.6 Registro de depuración

Líneas de texto: sintonía, emisión con su potencia, señales y su nivel, quién llama y, una vez por segundo, los contadores del decodificador del modo (tramas, voz, lo que corrigió o rechazó la corrección de errores, sincronías 4FSK halladas y perdidas), APRS, buscapersonas, 406 MHz y SSTV. Se escribe solo a la velocidad que admite la UART.

### 5.7 NMEA out

Las líneas propias del módulo GPS (NMEA 0183 4.10/4.11 del ATGM336H) salen **solo enteras, con la suma de control correcta y con 82 caracteres como máximo** (IEC 61162-1); una línea estropeada en la UART del módulo no sale. *Settings > Scan & more > **NMEA talker = GP*** reescribe RMC, GGA, GLL, VTG y ZDA de `GN`/`GL`/`GB`/`GA` a `GP` (y recalcula la suma) para los programas que solo leen `$GPRMC` / `$GPGGA`; GSA y GSV conservan el suyo.

Entre las líneas del GPS la radio escribe las suyas, como mucho una cada 200 ms:

| Sentencia | Cuándo | Campos |
|---|---|---|
| `$GPWPL` | *NMEA waypoints = GPWPL*: cada estación u objeto APRS con posición (incluidos barcos LSD y estaciones DMR / D-STAR / C4FM) y cada radiobaliza de 406 MHz en alerta con posición, al oírla con una posición nueva; todas otra vez cada 5 min y al poner el cable en *NMEA out* | `ddmm.mmmm,N,dddmm.mmmm,W,NOMBRE` |
| `$PKWDWPL` | *NMEA waypoints = Kenwood* (como las mandan el TH-D74 / TM-D710; formato según `waypoint.c` de Dire Wolf) | `hhmmss,V,lat,N,lon,W,velocidad kn,rumbo,ddmmaa,altitud m,NOMBRE,tabla+símbolo` |
| `$CDDSC` | cada llamada LSD oída, también sus repeticiones | formato, MMSI que llama (10 cifras), categoría, naturaleza o 1.er telecomando, comunicación o 2.º telecomando, posición (cuadrante ggmm gggmm), hora hhmm, barco en peligro y naturaleza (retransmisiones), `R` / `B` / `S` |
| `$GPRMB` | con un destino de GO TO y posición GPS, cada 2 s | `A,0.00,L,,NOMBRE,lat,N,lon,W,distancia mn,demora V,velocidad de aproximación kn,A/V llegado,A` |

Nombres: hasta 9 caracteres, `,` → `|`, `*` → `~`, los demás caracteres reservados → `_`. Las radiobalizas de 406 MHz se llaman `406` + seis caracteres del Hex ID; las autopruebas no se envían. El formato de `$CDDSC` es el de la app APRS LoRa+ (no se ha leído IEC 61162-1): hay que comprobarlo con la salida de una radio marina. El canal de trabajo de una llamada LSD no va en la sentencia.

### 5.8 Entrada AIS (Cable = NMEA out)

Lo que entra por el cable en *NMEA out* también se lee: líneas `!AIVDM` / `!AIVDO` (suma de control correcta, 82 caracteres como máximo; se acepta LF solo), con los mensajes en varias partes unidos (uno cada vez, como los mandan los receptores).

| Mensaje | Se lee |
|---|---|
| 1, 2, 3 (posición clase A) | MMSI, estado de navegación, posición, SOG, COG, rumbo de proa |
| 18 (posición clase B), 19 (clase B ampliado) | posición, SOG, COG, rumbo de proa; el 19 también nombre y tipo de barco |
| 5 (estático y de viaje), 24 (estático clase B) | nombre, indicativo, tipo de barco |
| 21 (ayuda a la navegación) | nombre, tipo, posición |
| 14 (texto de seguridad) | el texto («SART ACTIVE», «MOB TEST») |

Los barcos entran en la lista APRS por su MMSI, con el nombre como comentario y el tipo «AIS». Como mucho 8 barcos, los más cercanos (un puerto con mucho tráfico no echa de la lista a las estaciones APRS); un AIS-SART activo entra siempre. Alertas: un AIS-SART (MMSI 970), MOB (972) o EPIRB-AIS (974) activo — estado de navegación 14, o distinto de 15 — abre la ventana de alerta en rojo; con *Settings > Scan & more > **AIS alarm*** = CPA 0,5 / 1 / 2 mn, un barco cuyo punto de máxima aproximación queda por debajo en menos de 20 minutos (con tu rumbo y velocidad del GPS) la abre en naranja. Los barcos AIS no se vuelven a mandar como waypoints (el plotter ya los tiene). La línea y la carga útil de los mensajes en partes usan la memoria de entrada de KISS (KISS está apagado en este modo).

## 6. Formatos y protocolos

| Función | Norma / fuente |
|---|---|
| APRS | APRS 1.0.1 / 1.1 / 1.2; tocall `APZWVX` (bloque experimental); Mic-E, objetos, ítems, mensajes con ack, telemetría, meteorología |
| FX.25 | FX.25 de Stensat (RS 16 / 32 / 64) |
| IL2P | IL2P 0.6 |
| LSD (DSC) | UIT-R M.493: símbolos de 10 bits (7 bits de información, el menos significativo primero, más la cuenta de ceros), diversidad temporal DX/RX, formatos 102/112/114/116/120/123, categorías 100/108/110/112, ECC = XOR de los símbolos |
| Canales marinos | Apéndice 18 del RR de la UIT: TX del barco 156,000 + 0,05 n (canales 1-28), 156,025 + 0,05 (n − 60) (canales 60-88); los dúplex se oyen a +4,6 MHz |
| 406 MHz | C/S T.001 primera generación: BCH-1 (21 bits) y BCH-2 (12 bits) comprobados, dos bits dudosos corregidos en cada uno |
| SSDV | SSDV de UKHAS, paquetes de 256 bytes, Reed-Solomon (como lo emite el tracker APRS LoRa+) |
| SAME | cabeceras SAME del NWS |
| D-PRS | GPS-A de ICOM y NMEA en los datos lentos |
| GPS en DMR | GPS Info de ETSI (señalización embebida) y LRRP; TMS de Motorola (UDP 4007) |
| GPS en C4FM | la posición de Yaesu dentro de la voz (como la lee YSFGateway, una posición Mic-E) |
| Reflectores | ircDDBGateway / DStarGateway, M17Gateway, P25Gateway, NXDNGateway, YSFGateway / DGIdGateway, DMRGateway (DMR+: 4001-4999, estado 5000, desenlace 4000, prefijo `PCRewrite`) |
| CAT | control por PC del Kenwood TS-2000; protocolo 0 de rigctld de hamlib |
| NMEA | NMEA 0183 4.11 (lectura: indicador de modo de RMC, calidad de GGA, GNS, ZDA, IDs de sistema 1-6); salida: WPL, PKWDWPL de Kenwood, DSC, RMB |
| AIS | mensajes 1-3, 5, 14, 18, 19, 21 y 24 de UIT-R M.1371-5 en `!AIVDM` / `!AIVDO` (IEC 61162-1); disposición de bits según la documentación AIVDM de gpsd |
| KISS | KISS (Chepponis / Karn) |

## 7. Mapa de memoria de los ajustes de APRS+

Las filas de *Settings* (91 filas, `NSET <= 91`) se guardan en `saved` igual que en WaveX 1.5 (su CPS y su Channel Manager las leen igual): la fila *i* < 19 en `saved.v[i]`; 19-27 en `x[32+i]`; 28-39 en `x[160+i]`; 40-64 en `x[165+i]`; desde 65 en `x[86+i]`. Las filas de la 1.5 llegan hasta *Text format* (`x[168]`); las del fork van después. Otros bytes:

| Bytes | Contenido |
|---|---|
| `x[41..44]`, `x[46..50]` | bits empaquetados de WaveX 1.5: baliza CW, zorro y ARTS (41-42), la última fecha conocida (43-44), las décimas del ajuste de frecuencia (50)... |
| `x[45]` | buscador de tonos: DCS leído invertido |
| `x[101]` | modo del cable |
| `x[164]` | High power (la fila de la 1.5: 0 Full, 1 5 W; el fork empieza en 5 W) |
| `x[168]` | Text format (1.5: Standard, ETSI, Motorola) |
| `x[169]` | paso de BLU |
| `x[170]` | (era el preamplificador HF/6 m; se conserva, sin uso) |
| `x[171]` | DG-ID RX |
| `x[172]` | KISS on |
| `x[173]` | NMEA talker |
| `x[174]` | NMEA waypoints |
| `x[175]` | AIS alarm |
| `x[176]` | (la fila *About*: nunca se escribe) |
| `x[177]` | bit 0: *Auto channel* de LSD; bits 4-7: el prefijo de pasarela DMR+ |
| `x[178..187]` | WaveX 1.5: los códigos de condado SAME (cuatro de 20 bits) |
| flash `FLASH_XPLUS` / `FLASH_XPLUS2` (0xFBC000 / 0xFBD000) | el registro propio del fork (`src/xplus.c`), «LPS3» + contador, 48 bytes, en dos sectores por turnos; se lee el más nuevo correcto (el registro anterior de 16 bytes, «LPS2», y el de un sector, «PLUS», se adoptan): los dos MMSI (u32 LE, bytes 0-7), la frecuencia APRS personalizada (12-15), las filas 91-94 de *Settings* (bytes 8-11): *SSB filter*, *AM filter*, *FM narrow*, *RX DSP*; las filas 95-102 (bytes 16-23): *Dual hold*, *Dual TX*, *Msg window*, *Beep level*; bytes 24-47: las filas propias del otro lado (modo, silenciador, paso, paso BLU, ancho, desplazamiento, ARS, CTCSS y DCS de emisión y recepción, código de color, ranura, grupo, potencia), su desplazamiento y grupo tecleados, y 0xB2 cuando ya se ha guardado. Un cambio de lado se guarda 3 s después del último (una escritura para una serie de cambios) |
| flash `FLASH_INBOX` / `FLASH_INBOX2` (0xFBE000 / 0xFBF000) | *MESSAGES > Inbox* conservada al apagar (`src/inbox.c`): «INX1», contador, las 16 entradas (tipo, fecha y hora, leída o no, remitente, texto), suma FNV-1a; dos sectores por turnos, escritos un minuto después de un cambio y al apagar |
| registro de fallos `stack_low` | la menor pila sobrante por debajo de 256 bytes (0xFFFF ninguna), se conserva tras un reinicio (`main.c` stack_watch) |
| flash `FLASH_APRS` | el registro APRS: la disposición de la 1.5, `eai` en su byte libre y `eai_code` tras el grupo (un registro de la 1.5 se aprovecha) |

## 8. Compilar y probar

```
export PATH=$HOME/tc/csky-elf/bin:$PATH
make -j2              # build/wavex-dm32.bin
make sim              # build/sim, la radio en el PC
sh wasm/build.sh      # el simulador para la página web
make test             # todas las pruebas (unos 15 minutos)
python3 tools/make_flasher.py "WAVE-X+ 2.0.0"   # el instalador web
```

`tests/` tiene una prueba por función (por ejemplo `cat_test.c`, `dsc_test.c`, `b406_test.c`, `dvdata_test.c`, `aprs_core_test.c`, `tnc_cd_test.c`). `tools/stack_depth.sh` suma la cadena de llamadas más profunda a partir de los grafos de llamadas de GCC.

---

[![PayPal](https://img.shields.io/badge/PayPal-donar-00457C?logo=paypal&logoColor=white)](https://paypal.me/ea7jrs) APRS+ es gratuito; un donativo a EA7JRS ayuda a comprar radios de prueba.
