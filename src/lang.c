// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX+ DM-32: Static ROM translation table
// Order: EN, ES, CA, PT, FR, IT, DE.
#include <string.h>
#include "lang.h"

static uint8_t cur_lang = LANG_EN;

void lang_set(int id) { cur_lang = (uint8_t)((id >= 0 && id < NLANG) ? id : LANG_EN); }
int  lang_get(void)   { return cur_lang; }

typedef struct { const char *s[NLANG]; } tr_ent_t;

// All strings live in flash (.rodata). Keep concise to fit 220px DM-32UV lists cleanly.
static const tr_ent_t TR_TBL[] = {
	// Main titles & groups
	{{ "Settings",            "Ajustes",             "Ajustos",             "Definições",          "Paramètres",         "Impostazioni",       "Einstellungen" }},
	{{ "Tools",               "Herramientas",        "Eines",               "Ferramentas",         "Outils",             "Strumenti",          "Werkzeuge" }},
	{{ "Images",              "Imágenes",            "Imatges",             "Imagens",             "Images",             "Immagini",           "Bilder" }},
	{{ "Marine",              "Náutica",             "Nàutica",             "Náutica",             "Marine",             "Nautica",            "Seefunk" }},
	{{ "Digital voice",       "Voz digital",         "Veu digital",         "Voz digital",         "Voix numérique",     "Voce digitale",      "Digitalfunk" }},
	{{ "Analog mode",         "Modo analógico",      "Mode analògic",       "Modo analógico",      "Mode analogique",    "Modo analogico",     "Analogmodus" }},
	{{ "DV mode",             "Modo digital (DV)",   "Mode digital (DV)",   "Modo digital (DV)",   "Mode numérique (DV)","Modo digitale (DV)", "Digitalmodus (DV)" }},
	{{ "Messages",            "Mensajes",            "Missatges",           "Mensagens",           "Messages",           "Messaggi",           "Nachrichten" }},
	{{ "Channel",             "Canal",               "Canal",               "Canal",               "Canal",              "Canale",             "Kanal" }},
	{{ "DMR & digital",       "DMR y digital",       "DMR i digital",       "DMR e digital",       "DMR et numérique",   "DMR e digitale",     "DMR & Digital" }},
	{{ "Display & sound",     "Pantalla y sonido",   "Pantalla i so",       "Ecrã e som",          "Écran et son",       "Schermo e audio",    "Anzeige & Ton" }},
	{{ "Lock & power",        "Bloqueo y energía",   "Bloqueig i energia",  "Bloqueio e energia",  "Verrou et énergie",  "Blocco ed energia",  "Sperre & Strom" }},
	{{ "Scan & more",         "Escáner y más",       "Escàner i més",       "Pesquisa e mais",     "Scan et plus",       "Scansione e altro",  "Scan & mehr" }},
	{{ "Keys",                "Teclas",              "Tecles",              "Teclas",              "Touches",            "Tasti",              "Tasten" }},
	{{ "Zones & region",      "Zonas y región",      "Zones i regió",       "Zonas e região",      "Zones et région",    "Zone e regione",     "Zonen & Region" }},
	{{ "About",               "Acerca de",           "Quant a",             "Acerca de",           "À propos",           "Informazioni",       "Über" }},
	{{ "About WaveX",         "Acerca de WaveX+",    "Quant a WaveX+",      "Acerca do WaveX+",    "À propos WaveX+",    "Info WaveX+",        "Über WaveX+" }},

	// Settings rows
	{{ "Language",            "Idioma",              "Idioma",              "Idioma",              "Langue",             "Lingua",             "Sprache" }},
	{{ "Mode",                "Modo",                "Mode",                "Modo",                "Mode",               "Modo",               "Modus" }},
	{{ "Squelch",             "Squelch",             "Squelch",             "Squelch",             "Squelch",            "Squelch",            "Rauschsperre" }},
	{{ "Step",                "Paso",                "Pas",                 "Passo",               "Pas",                "Passo",              "Schritt" }},
	{{ "SSB step",            "Paso SSB",            "Pas SSB",             "Passo SSB",           "Pas SSB",            "Passo SSB",          "SSB-Schritt" }},
	{{ "SSB filter",          "Filtro SSB",          "Filtre SSB",          "Filtro SSB",          "Filtre SSB",         "Filtro SSB",         "SSB-Filter" }},
	{{ "CW keyer",            "Manipulador CW",      "Manipulador CW",      "Manipulador CW",      "Manipulateur CW",    "Tasto CW",           "CW-Keyer" }},
	{{ "CW speed",            "Velocidad CW",        "Velocitat CW",        "Velocidade CW",       "Vitesse CW",         "Velocità CW",        "CW-Tempo" }},
	{{ "CW paddles",          "Palas CW",            "Pales CW",            "Pás CW",              "Palettes CW",        "Palette CW",         "CW-Paddles" }},
	{{ "CW break-in",         "Retardo CW",          "Retard CW",           "Atraso CW",           "Délai CW",           "Ritardo CW",         "CW-Haltezeit" }},
	{{ "CW sidetone",         "Tono lateral CW",     "To lateral CW",       "Tom lateral CW",      "Écoute locale CW",   "Tono laterale CW",   "CW-Mithörton" }},
	{{ "CW practice",         "Práctica CW",         "Pràctica CW",         "Prática CW",          "Exercice CW",        "Esercizio CW",       "CW-Übung" }},
	{{ "Straight",            "Vertical (PTT)",      "Vertical (PTT)",      "Vertical (PTT)",      "Droit (PTT)",        "Verticale (PTT)",    "Gerade (PTT)" }},
	{{ "Iambic A",            "Yámbico A",           "Iàmbic A",            "Iâmbico A",           "Iambique A",         "Giambico A",         "Iambisch A" }},
	{{ "Iambic B",            "Yámbico B",           "Iàmbic B",            "Iâmbico B",           "Iambique B",         "Giambico B",         "Iambisch B" }},
	{{ "AM filter",           "Filtro AM",           "Filtre AM",           "Filtro AM",           "Filtre AM",          "Filtro AM",          "AM-Filter" }},
	{{ "FM narrow",           "FM estrecha",         "FM estreta",          "FM estreita",         "FM étroite",         "FM stretta",         "FM schmal" }},
	{{ "Width",               "Ancho banda",         "Amplada banda",       "Largura banda",       "Largeur bande",      "Larghezza banda",    "Bandbreite" }},
	{{ "Offset",              "Desplazamiento",      "Desplaçament",        "Deslocamento",        "Décalage",           "Shift",              "Ablage" }},
	{{ "Auto offset",         "Desplaz. auto",       "Desplaç. auto",       "Desloc. auto",        "Décalage auto",      "Shift auto",         "Auto-Ablage" }},
	{{ "Power",               "Potencia",            "Potència",            "Potência",            "Puissance",          "Potenza",            "Leistung" }},
	{{ "High power",          "Potencia alta",       "Potència alta",       "Potência alta",       "Haute puissance",    "Alta potenza",       "Hohe Leistung" }},
	{{ "TX timeout",          "Tiempo máx. TX",      "Temps màx. TX",       "Tempo máx. TX",       "Limite TX",          "Timeout TX",         "TX-Zeitlimit" }},
	{{ "Busy lock",           "Bloqueo ocupado",     "Bloqueig ocupat",     "Bloqueio ocupado",    "Blocage occupé",     "Blocco occupato",    "Belegtsperre" }},
	{{ "Mic gain",            "Ganancia mic.",       "Guany mic.",          "Ganho mic.",          "Gain micro",         "Guadagno mic.",      "Mikro-Pegel" }},
	{{ "Roger beep",          "Tono roger",          "To roger",            "Tom roger",           "Bip roger",          "Tono roger",         "Roger-Piep" }},
	{{ "Beep level",          "Nivel pitido",        "Nivell xiulet",       "Nível sinal",         "Niveau bip",         "Livello bip",        "Piepton-Pegel" }},
	{{ "Theme",               "Tema",                "Tema",                "Tema",                "Thème",              "Tema",               "Design" }},
	{{ "Brightness",          "Brillo",              "Brillantor",          "Brilho",              "Luminosité",         "Luminosità",         "Helligkeit" }},
	{{ "Backlight",           "Retroiluminación",    "Retroil·luminació",   "Retroiluminação",     "Rétroéclairage",     "Retroilluminaz.",    "Beleuchtung" }},
	{{ "Dim after",           "Atenuar tras",        "Atenuar després",     "Atenuar após",        "Atténuer après",     "Attenua dopo",       "Dimmen nach" }},
	{{ "Time zone",           "Zona horaria",        "Zona horària",        "Fuso horário",        "Fuseau horaire",     "Fuso orario",        "Zeitzone" }},
	{{ "Clock",               "Reloj",               "Rellotge",            "Relógio",             "Horloge",            "Orologio",           "Uhr" }},
	{{ "Region",              "Región",              "Regió",               "Região",              "Région",             "Regione",            "Region" }},
	{{ "Auto lock",           "Bloqueo auto",        "Bloqueig auto",       "Bloqueio auto",       "Verrou auto",        "Blocco auto",        "Auto-Sperre" }},
	{{ "Auto off",            "Apagado auto",        "Apagat auto",         "Desligar auto",       "Arrêt auto",         "Spegnim. auto",      "Auto-Aus" }},
	{{ "Power saver",         "Ahorro batería",      "Estalvi bateria",     "Poupança bateria",    "Éco batterie",       "Risparmio batt.",    "Stromsparmodus" }},
	{{ "Sleep timer",         "Temporizador",        "Temporitzador",       "Temporizador",        "Minuterie",          "Timer spegnim.",     "Schlaftimer" }},
	{{ "Dual hold",           "Espera dual",         "Espera dual",         "Espera dual",         "Maintien dual",      "Attesa dual",        "Dual-Haltezeit" }},
	{{ "Dual TX",             "TX dual",             "TX dual",             "TX dual",             "TX dual",            "TX dual",            "Dual-TX" }},
	{{ "Msg window",          "Ventana msg",         "Finestra msg",        "Janela msg",          "Fenêtre msg",        "Finestra msg",       "Msg-Fenster" }},
	{{ "GPS systems",         "Sistemas GPS",        "Sistemes GPS",        "Sistemas GPS",        "Systèmes GPS",       "Sistemi GPS",        "GPS-Systeme" }},
	{{ "GPS motion",          "Dinámica GPS",        "Dinàmica GPS",        "Dinâmica GPS",        "Dynamique GPS",      "Dinamica GPS",       "GPS-Dynamik" }},
	{{ "APRS heard",          "APRS recibidos",      "APRS rebuts",         "APRS recebidos",      "APRS reçus",         "APRS ricevuti",      "APRS empfangen" }},
	{{ "Wide RX",             "RX ampliada",         "RX ampliada",         "RX alargada",         "RX étendue",         "RX estesa",          "Breitband-RX" }},
	{{ "SK1 key",             "Tecla SK1",           "Tecla SK1",           "Tecla SK1",           "Touche SK1",         "Tasto SK1",          "SK1-Taste" }},
	{{ "SK2 key",             "Tecla SK2",           "Tecla SK2",           "Tecla SK2",           "Touche SK2",         "Tasto SK2",          "SK2-Taste" }},
	{{ "SK1 hold",            "Mantener SK1",        "Mantenir SK1",        "Manter SK1",          "Maintien SK1",       "Pressione SK1",      "SK1 halten" }},
	{{ "SK2 hold",            "Mantener SK2",        "Mantenir SK2",        "Manter SK2",          "Maintien SK2",       "Pressione SK2",      "SK2 halten" }},
	{{ "P1 hold",             "Mantener P1",         "Mantenir P1",         "Manter P1",           "Maintien P1",        "Pressione P1",       "P1 halten" }},
	{{ "P2 hold",             "Mantener P2",         "Mantenir P2",         "Manter P2",           "Maintien P2",        "Pressione P2",       "P2 halten" }},

	// Common setting values
	{{ "Off",                 "No",                  "No",                  "Não",                 "Non",                "No",                 "Aus" }},
	{{ "On",                  "Sí",                  "Sí",                  "Sim",                 "Oui",                "Sì",                 "Ein" }},
	{{ "Narrow",              "Estrecha",            "Estreta",             "Estreita",            "Étroite",            "Stretta",            "Schmal" }},
	{{ "Wide",                "Ancha",               "Ampla",               "Larga",               "Large",              "Larga",              "Breit" }},
	{{ "Low",                 "Baja",                "Baixa",               "Baixa",               "Basse",              "Bassa",              "Niedrig" }},
	{{ "Medium",              "Media",               "Mitjana",             "Média",               "Moyenne",            "Media",              "Mittel" }},
	{{ "High",                "Alta",                "Alta",                "Alta",                "Haute",              "Alta",               "Hoch" }},
	{{ "Default",             "Por defecto",         "Per defecte",         "Padrão",              "Par défaut",         "Predefinito",        "Standard" }},
	{{ "Auto: Day",           "Auto: Día",           "Auto: Dia",           "Auto: Dia",           "Auto: Jour",         "Auto: Giorno",       "Auto: Tag" }},
	{{ "Auto: Night",         "Auto: Noche",         "Auto: Nit",           "Auto: Noite",         "Auto: Nuit",         "Auto: Notte",        "Auto: Nacht" }},
	{{ "APRS+ Day",           "APRS+ Día",           "APRS+ Dia",           "APRS+ Dia",           "APRS+ Jour",         "APRS+ Giorno",       "APRS+ Tag" }},
	{{ "APRS+ Night",         "APRS+ Noche",         "APRS+ Nit",           "APRS+ Noite",         "APRS+ Nuit",         "APRS+ Notte",        "APRS+ Nacht" }},

	// Tools & Apps
	{{ "Signal graph",        "Gráfico señal",       "Gràfic senyal",       "Gráfico sinal",       "Graphe signal",      "Grafico segnale",    "Signalgraph" }},
	{{ "Tone scan",           "Escáner tonos",       "Escàner tons",        "Pesquisa tons",       "Scan tonalités",     "Scansione toni",     "Ton-Scan" }},
	{{ "Reverse",             "Inversa",             "Inversa",             "Inversa",             "Inversion",          "Inversione",         "Umkehr" }},
	{{ "Talkaround",          "Directo",             "Directe",             "Direto",              "Direct",             "Diretto",            "Direkt" }},
	{{ "Waypoints",           "Puntos GPS",          "Punts GPS",           "Pontos GPS",          "Points GPS",         "Punti GPS",          "Wegpunkte" }},
	{{ "DTMF dialer",         "Marcador DTMF",       "Marcador DTMF",       "Marcador DTMF",       "Clavier DTMF",       "Tastiera DTMF",      "DTMF-Wähler" }},
	{{ "Network",             "Red",                 "Xarxa",               "Rede",                "Réseau",             "Rete",               "Netzwerk" }},
	{{ "GPS track",           "Ruta GPS",            "Ruta GPS",            "Rota GPS",            "Trace GPS",          "Traccia GPS",        "GPS-Spur" }},
	{{ "Freq counter",        "Frecuencímetro",      "Freqüencímetre",      "Frequencímetro",      "Fréquencemètre",     "Frequenzimetro",     "Frequenzzähler" }},
	{{ "Find channel",        "Buscar canal",        "Cercar canal",        "Procurar canal",      "Chercher canal",     "Cerca canale",       "Kanal suchen" }},
	{{ "Reference",           "Referencia",          "Referència",          "Referência",          "Référence",          "Riferimento",        "Referenz" }},
	{{ "Flashlight",          "Linterna",            "Llanterna",           "Lanterna",            "Lampe torche",       "Torcia",             "Taschenlampe" }},
	{{ "Save VFO",            "Guardar VFO",         "Desar VFO",           "Guardar VFO",         "Sauver VFO",         "Salva VFO",          "VFO speichern" }},
	{{ "Clone to radio",      "Clonar a radio",      "Clonar a ràdio",      "Clonar rádio",        "Cloner radio",       "Clona su radio",     "Auf Funk klonen" }},
	{{ "Radio check",         "Comprobar radio",     "Comprovar ràdio",     "Testar rádio",        "Test radio",         "Test radio",         "Funktest" }},
	{{ "Inbox",               "Bandeja entrada",     "Safata entrada",      "Caixa entrada",       "Boîte réception",    "Posta in arrivo",    "Posteingang" }},
	{{ "APRS messages",       "Mensajes APRS",       "Missatges APRS",      "Mensagens APRS",      "Messages APRS",      "Messaggi APRS",      "APRS-Nachricht." }},
	{{ "Text",                "Texto",               "Text",                "Texto",               "Texte",              "Testo",              "Text" }},
	{{ "Marine DSC",          "DSC Náutico",         "DSC Nàutic",          "DSC Náutico",         "DSC Marine",         "DSC Nautico",        "Seefunk-DSC" }},
	{{ "Distress beacons",    "Balizas socorro",     "Balises socors",      "Balizas socorro",     "Balises détresse",   "Boe soccorso",       "Notfunkbaken" }},
	{{ "AIS ships",           "Barcos AIS",          "Vaixells AIS",        "Navios AIS",          "Navires AIS",        "Navi AIS",           "AIS-Schiffe" }},
	{{ "Marine channels",     "Canales náuticos",    "Canals nàutics",      "Canais náuticos",     "Canaux marins",      "Canali nautici",     "Seefunkkanäle" }},
	{{ "Reflectors",          "Reflectores",         "Reflectors",          "Refletores",          "Réflecteurs",        "Riflettori",         "Reflektoren" }},
	{{ "Weather",             "Clima",               "Temps",               "Tempo",               "Météo",              "Meteo",              "Wetter" }},
	{{ "Bands",               "Bandas",              "Bandes",              "Bandas",              "Bandes",             "Bande",              "Bänder" }},
	{{ "Scan",                "Escáner",             "Escàner",             "Pesquisa",            "Scan",               "Scansione",          "Scan" }},
	{{ "Monitor",             "Monitor",             "Monitor",             "Monitor",             "Moniteur",           "Monitor",            "Monitor" }},
	{{ "Key lock",            "Bloqueo teclas",      "Bloqueig tecles",     "Bloqueio teclas",     "Verrou touches",     "Blocco tasti",       "Tastensperre" }},
	{{ "Dual watch",          "Doble escucha",       "Doble escolta",       "Dupla escuta",        "Double veille",      "Doppio ascolto",     "Zweikanalwache" }},
	{{ "Next zone",           "Siguiente zona",      "Següent zona",        "Próxima zona",        "Zone suivante",      "Zona successiva",    "Nächste Zone" }},
	{{ "TX power",            "Potencia TX",         "Potència TX",         "Potência TX",         "Puissance TX",       "Potenza TX",         "TX-Leistung" }},

	// Toasts & prompts
	{{ "Keys locked",         "Teclas bloqueadas",   "Tecles bloquejades",  "Teclas bloqueadas",   "Touches bloquées",   "Tasti bloccati",     "Tasten gesperrt" }},
	{{ "Keys unlocked",       "Teclas libres",       "Tecles lliures",      "Teclas livres",       "Touches libres",     "Tasti sbloccati",    "Tasten frei" }},
	{{ "Hold Back to unlock", "Mantén Back p/ abrir","Mantén Back p/ obrir","Mantenha Back",       "Maintenir Back",     "Tieni Back",         "Back halten" }},
	{{ "Hold it to unlock",   "Mantén p/ desbloquear","Mantén p/ desbloquejar","Mantenha p/ abrir","Maintenir p/ ouvrir","Tieni p/ sbloccare", "Zum Öffnen halten" }},
	{{ "Monitor on",          "Monitor activado",    "Monitor activat",     "Monitor ligado",      "Moniteur actif",     "Monitor attivo",     "Monitor ein" }},
	{{ "Monitor off",         "Monitor desactivado", "Monitor desactivat",  "Monitor desligado",   "Moniteur coupé",     "Monitor spento",     "Monitor aus" }},
	{{ "This sets the VFO.",  "Esto ajusta el VFO.", "Això ajusta el VFO.", "Isto ajusta o VFO.",  "Règle le VFO.",      "Imposta il VFO.",    "Stellt den VFO ein." }},
	{{ "A channel keeps its own tone or code.",
	                          "El canal guarda su tono.", "El canal desa el seu to.", "O canal mantém o tom.",
	                          "Le canal garde son ton.",  "Il canale tiene il tono.", "Kanal behält Ton." }},

	// Contact QR & ICE card
	{{ "CONTACT QR (MECARD)", "QR CONTACTO (MECARD)","QR CONTACTE (MECARD)","QR CONTACTO (MECARD)","QR CONTACT (MECARD)", "QR CONTATTO",        "KONTAKT-QR (MECARD)" }},
	{{ "ICE EMERGENCY CARD",  "TARJETA EMERGENCIA",  "TARGETA EMERGÈNCIA",  "CARTÃO EMERGÊNCIA",   "CARTE URGENCE ICE",  "SCHEDA EMERGENZA",   "NOTFALLKARTE (ICE)" }},
	{{ "ICE CARD (LOCKED)",   "TARJETA ICE (BLOQ.)", "TARGETA ICE (BLOQ.)", "CARTÃO ICE (BLOQ.)",  "CARTE ICE (BLOQ.)",  "SCHEDA ICE (BLOC.)", "ICE-KARTE (GESP.)" }},
	{{ "EMERGENCY CONTACT",   "CONTACTO EMERGENCIA", "CONTACTE EMERGÈNCIA", "CONTACTO EMERGÊNCIA", "CONTACT URGENCE",    "CONTATTO EMERGENZA", "NOTFALLKONTAKT" }},
	{{ "PHONE",               "TELÉFONO",            "TELÈFON",             "TELEFONE",            "TÉLÉPHONE",          "TELEFONO",           "TELEFON" }},
	{{ "BLOOD / MEDICAL",     "SANGRE / MÉDICO",     "SANG / MÈDIC",        "SANGUE / MÉDICO",     "SANG / MÉDICAL",     "SANGUE / MEDICO",    "BLUT / MEDIZIN" }},
	{{ "OWNER:",              "TITULAR:",            "TITULAR:",            "TITULAR:",            "TITULAIRE:",         "TITOLARE:",          "BESITZER:" }},
	{{ "NAME / CALL",         "NOMBRE / INDICATIVO", "NOM / INDICATIU",     "NOME / INDICATIVO",   "NOM / INDICATIF",    "NOME / NOMINATIVO",  "NAME / RUFZEICHEN" }},
	{{ "EMAIL / QTH",         "CORREO / QTH",        "CORREU / QTH",        "EMAIL / QTH",         "EMAIL / QTH",        "EMAIL / QTH",        "E-MAIL / QTH" }},
	{{ "(Not set)",           "(Sin definir)",       "(Sense definir)",     "(Não definido)",      "(Non défini)",       "(Non impostato)",    "(Nicht gesetzt)" }},
	{{ "OK:Details  P1/P2:Tab  Back:Exit",
	                          "OK:Datos  P1/P2:Pest  Back:Salir", "OK:Dades  P1/P2:Pest  Back:Sortir", "OK:Dados  P1/P2:Aba  Back:Sair",
	                          "OK:Détails P1/P2:Ong Back:Quit",   "OK:Dett. P1/P2:Tab Back:Esci",      "OK:Daten P1/P2:Tab Back:Aus" }},
	{{ "OK:QR  P1/P2:Tab  Back:Exit",
	                          "OK:QR  P1/P2:Pest  Back:Salir",    "OK:QR  P1/P2:Pest  Back:Sortir",    "OK:QR  P1/P2:Aba  Back:Sair",
	                          "OK:QR  P1/P2:Ong  Back:Quitter",   "OK:QR  P1/P2:Tab  Back:Esci",       "OK:QR  P1/P2:Tab  Back:Aus" }},
	{{ "OK:QR  Back:Lock",    "OK:QR  Back:Bloquear","OK:QR  Back:Bloquejar","OK:QR  Back:Bloquear","OK:QR  Back:Verrou","OK:QR  Back:Blocca",  "OK:QR  Back:Sperre" }},
};

const char *tr(const char *s)
{
	if (!s || !s[0] || cur_lang == LANG_EN) return s;
	int n = (int)(sizeof TR_TBL / sizeof TR_TBL[0]);
	for (int i = 0; i < n; i++) {
		if (strcmp(TR_TBL[i].s[0], s) == 0)
			return TR_TBL[i].s[cur_lang];
	}
	return s;
}
