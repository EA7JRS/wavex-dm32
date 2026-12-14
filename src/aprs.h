// SPDX-License-Identifier: GPL-3.0-or-later
// APRS changes: Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: APRS on 1200 baud AFSK (Bell 202). Receive: the demodulator (afsk.h) with AX.25, FX.25 and IL2P+CRC
// (ax25.h), every APRS format (aprs_fmt.h), the stations heard, messages to you (acknowledged), queries answered, a
// fill-in WIDE1-1 digipeater. Transmit: position beacons (plain, compressed or Mic-E, with course, speed, altitude and
// DAO), SmartBeaconing profiles, status beacons and messages with acks and retries, each frame as AX.25, FX.25 or IL2P.
#pragma once
#include <stdint.h>
#include "ax25.h"
#include "aprs_fmt.h"
#include "ais.h"

#define APRS_TOCALL "APZWVX"	// the experimental APZ block (no registration); aprs-deviceid lists the registered ones

// ---- the stations heard ----
#define NSTATIONS 16
enum { ST_MSG = 1, ST_OBJ = 2, ST_EMERG = 4, ST_WX = 8, ST_KILLED = 16, ST_DIGI = 32 };
typedef struct {
	char call[10];		// the call, or an object's or item's name
	char via[10];		// the digipeater it came through ("" heard direct)
	char text[28];		// the comment or status
	const char *dev;	// the sender's device, when known (0 not)
	int32_t lat_e5, lon_e5;	// 0x7FFFFFFF = no position
	int16_t alt;		// metres, -32768 none
	int16_t course, speed;	// degrees, km/h; -1 none
	int16_t wx_temp;	// 0.1 C, APRS_NOTEMP none
	int8_t wx_hum;		// %, -1 none
	int16_t wx_dir;		// wind: degrees, -1 none
	uint8_t wx_wind;	// km/h, 255 none
	int16_t wx_press;	// 0.1 hPa, 0 none (the Weather app)
	uint8_t phg_km;		// the range its PHG gives, km (0 none)
	uint8_t tl_n, tl_bits;	// telemetry: analog channels (0 none; +8 when the digital ones came too), digital channels
	uint16_t tl[5];
	char sym_t, sym_c;
	uint8_t hour, minute;	// local time heard (hour 255: the clock wasn't known then)
	uint16_t up_min;	// 1.5: minutes since power-on when heard (its age when the clock wasn't known)
	uint16_t count;
	uint8_t kind;		// RXK_*: AX.25, FX.25 or IL2P
	uint8_t flags;		// ST_*
} station_t;
#define APRS_TEAM 5
#define APRS_NPOS 11		// EA7JRS: the typed position and the memories P1..P10
#define APRS_NSTD 8		// EA7JRS: standard messages
extern station_t stations[NSTATIONS];
int aprs_heard_last(char *call, int *is_new);
const char *aprs_raw_of(const char *key, int *type);	// EA7JRS: the last frame heard from it (TNC2 text), 0 not kept (the last 6 stations)	// EA7JRS: a station heard since the last ask; the list is by the last heard
extern int nstations;
extern uint32_t aprs_frames, aprs_bad;	// frames decoded; (kept for Radio check)
int aprs_new(void);			// stations changed since the last call

// ---- messages ----
#define NMSGS 10
enum { MS_GOT, MS_SENDING, MS_ACKED, MS_FAILED, MS_REJECTED, MS_BULLETIN, MS_GROUP };	// MS_GROUP (EA7JRS): yours to a group, sent once, no ack
typedef struct {
	char call[10];		// from (MS_GOT, MS_BULLETIN) or to (ours)
	char text[68];
	char id[6];
	uint8_t state, tries, hour, minute;
	uint32_t next_ms;	// ours: the next try
} aprs_msg_t;
extern uint32_t aprs_out_seq; extern uint8_t aprs_out_kind; extern char aprs_out_call[10];	// EA7JRS: your last message delivered (1) or not (2), and to whom
// the messages and their flash record in one block (RAM is short): saved a while after they change (flash.h FLASH_APMSG)
typedef struct { uint32_t magic, seq; uint8_t n, msg_seq, spare[2]; aprs_msg_t m[NMSGS]; uint32_t check; } aprs_store_t;
extern aprs_store_t aprs_store;
#define aprs_msgs (aprs_store.m)	// oldest first
#define aprs_nmsgs (aprs_store.n)
int aprs_msg_send(const char *to, const char *text);	// queued (sent, then again until acknowledged); 0 if it can't
int aprs_msg_new(void);			// messages to you since the last call
int aprs_emerg_new(char call[10]);	// an emergency just heard (Mic-E Emergency, or EMERGENCY in the text): 1 and who
extern char aprs_digi_by[10];		// APRS+: the last digipeater heard repeating your beacon
extern uint8_t aprs_digi_h, aprs_digi_m;
extern uint16_t aprs_digi_min;		// 1.5: minutes since power-on then
uint16_t aprs_now_min(void);		// 1.5: minutes since power-on

// ---- settings (their own flash record, flash.h FLASH_APRS) ----
typedef struct {
	uint32_t magic;
	uint8_t fec;		// FEC_*: AX.25, FX.25 16 / 32 / 64, IL2P+CRC
	uint8_t fmt;		// FMT_*: plain, compressed, Mic-E
	uint8_t sym;		// 0 by SSID, else 1 + an index into aprs_syms
	uint8_t sb;		// SmartBeaconing profile
	uint8_t alt, dao;	// altitude in the beacon, DAO precision (plain format)
	uint8_t mice;		// Mic-E status (MICE_M0..M6)
	uint8_t digi;		// 0 off, 1 fill-in WIDE1-1 (and your own call)
	uint8_t status_n;	// index into aprs_status_every
	uint8_t queries;	// answer ?APRS? queries
	uint8_t alert;		// a chime for messages
	uint8_t txd;		// TX delay index (aprs_txd_ms)
	// the group watch and the emergency (as the APRS LoRa+ tracker's group watch, GM page and EAI; 1.4's spare bytes,
	// zero there: everything starts off)
	uint8_t team_out;	// index into aprs_team_out_min: OUT after so long unheard
	uint8_t team_km;	// index into aprs_team_km: also OUT beyond this (0: any distance)
	uint8_t team_poll;	// index into aprs_team_poll_min: a "ping" to whoever has been silent this long (0: none)
	uint8_t eai;		// EA7JRS: 1: "EAI <code>" in a message from a member of the group starts your emergency (1.5: a
				// spare byte, 0: off; the tracker's remote EAI is left out there)
	uint8_t eai_min;	// index into aprs_eai_min: how long a remote or a man-down emergency lasts
	uint8_t eai_local;	// the signal on the channel while your emergency is on: 0 none, 1 beeps, 2 open microphone
	uint8_t mandown;	// index into aprs_mandown_min: no key for this long starts the emergency (0: off)
	uint8_t quiet;		// 1.5 (Discord: "is there no APRS mute?"): 1 = packets kept off the speaker (Setup: Packet
				// sound Off); 0, as before (and a 1.4 record's spare byte), they are heard
	char comment[44];
	char status[44];
	char team[APRS_TEAM][10];	// 1.5: the group: callsigns ("EA7ABC-9"; with no SSID, any SSID); "" free. After 1.4's
					// layout: a 1.4 record (without it) is taken over as it is (aprs.c cfg_read)
	char eai_code[13];	// EA7JRS: 4 to 12 characters. After 1.5's layout: a 1.5 record (without it) is taken over too
	// EA7JRS: as the Yaesu FT5DE's APRS menu. After eai_code: a record without them is taken over, these set to their
	// defaults (ext 0)
	uint8_t ext;		// 1: the fields below are set
	uint8_t amb;		// position ambiguity: 0 off, 1..4 digits blanked
	uint8_t no_spdcse;	// 1: no speed and course in the beacon
	uint8_t pos_src;	// my position: 0 GPS, 1 typed, 2..11 the memories P1..P10
	uint8_t stat_sel;	// the status text sent: 0 the first (status), 1..4 stat2[0..3]
	uint8_t sbc[7];		// SmartBeaconing Custom: low km/h, high km/h, slow rate min, fast rate s, turn angle deg, turn slope, turn time s
	uint16_t pop_on;	// the heard notice by kind (APK_*), bits
	uint16_t ring_on;	// a sound by kind (APK_*), bits
	uint16_t list_on;	// what goes into the station list by kind (APK_MICE..APK_OTHER), bits
	uint8_t spare[2];
	int32_t pos[APRS_NPOS][2];	// the typed position (0) and P1..P10: 1e-5 degrees; lat 0x7FFFFFFF none
	char stdmsg[APRS_NSTD][17];	// standard messages, picked when writing one
	char stat2[4][44];		// status texts 2..5
	char grp[5][10];		// message groups G1..G5 (a message to one is shown); "" none
	char bln[3][10];		// bulletins B1..B3 ("BLN": every BLNx)
	char path[4][32];		// your own digipeater paths ("WIDE1-1,WIDE2-2"), P1..P4
	// EA7JRS: the FT5DE's two-tone CTCSS pager and DTMF memories (kept in this record too)
	uint8_t pager[4];		// your code (RX) and the one you call (TX): two CTCSS tones each, 1..50 (05 47 to start)
	char dtmf[10][17];		// DTMF memories 1..10
	uint32_t seq, check;
} aprs_cfg_t;
// EA7JRS: kinds of packet for the notice, the sound and the station list (aprs_cfg.pop_on, ring_on, list_on)
enum { APK_MICE, APK_POS, APK_WX, APK_OBJ, APK_ITEM, APK_STATUS, APK_OTHER, APK_MSG, APK_GRP, APK_BLN, APK_ACK, APK_TXBCN, APK_TXMSG, N_APK };
extern const char *const aprs_kind_names[N_APK];
int aprs_has_pos(void);			// EA7JRS: a position to send: a GPS fix, or a typed one / a memory chosen
void aprs_my_pos(int32_t *lat, int32_t *lon);	// EA7JRS: the position the beacons send
int aprs_kind_of(int type, int wx);	// EA7JRS: AP_* -> APK_*
int aprs_heard_kind(void);		// EA7JRS: the kind of the last station heard (APK_*)
int aprs_ring_new(void);		// EA7JRS: a sound wanted for a kind (APK_* + 1), 0 none
void aprs_sbc_step(int i, int dir);	// EA7JRS: SmartBeaconing Custom value i up / down
int aprs_is_group(const char *to);	// EA7JRS: a group or bulletin (sent once, no ack)
extern aprs_cfg_t aprs_cfg;
#define NSYMS 14
extern const char aprs_syms[NSYMS][3];	// "/>" ...
extern const char *const aprs_sb_names[];
extern const uint8_t aprs_status_every[];
extern const uint16_t aprs_txd_ms[];
#define N_SB 6		// (EA7JRS: 5 Custom, aprs_cfg.sbc)
#define N_STATUS_EVERY 4
#define N_TXD 4
void aprs_cfg_dirty(void);		// saved a moment later

// ---- the radio's side ----
void aprs_init(void);
void aprs_samples(const int16_t *s, int n);	// 8 kHz receive audio
void aprs_inject(const char *tnc2, int kind);	// the simulators: a frame in TNC2 text as if heard (kind: RXK_*)
void aprs_heard_c4fm(const char *call, int32_t lat_e5, int32_t lon_e5, const char *radio);
void aprs_heard_m17(const char *call, int32_t lat_e5, int32_t lon_e5, int type, int course, int speed_kmh, int alt_m, const char *text);	// EA7JRS: M17's GNSS META
void aprs_heard_at(const char *call, int32_t lat_e5, int32_t lon_e5, int kind, const char *text, char sym_c);	// EA7JRS: a position heard outside APRS
void aprs_heard_ais(const ais_msg_t *m);	// EA7JRS: a ship from an AIS receiver on the cable (Cable = NMEA out)
uint32_t aprs_ais_new(void);		// EA7JRS: the MMSI of a ship with a new position (0: none), for the alerts
void aprs_heard_tnc2(const char *tnc2, int kind);	// EA7JRS: an APRS packet heard outside APRS RF (D-PRS): listed, not digipeated nor answered
int aprs_dprs_line(char *out, int max);	// EA7JRS: our position as a D-PRS line for D-STAR; 0 without a fix	// EA7JRS: a Yaesu radio's GPS in C4FM (radio: its model, 0 not known)
void aprs_tick(uint32_t ms);		// from radio_tick: beacons, messages, acks, the digipeater, saving the settings
int aprs_beacon_frame(uint8_t *out, int max);	// the position frame as it would go out now (no FCS); 0 none
int aprs_beacon_now(void);		// the position frame out (the transmitter is already keyed on the APRS frequency)
int aprs_beacon_send_frame(uint8_t *out, int max);	// EA7JRS: the beacon frame, counted as sent (FSK 4800 sends it)
int aprs_tx_lead_ms(void);			// EA7JRS: the TX delay (KISS's, else Setup's)
void aprs_fsk_frame(const uint8_t *f, int len, int kind, int fixed, void *ctx);	// EA7JRS: a frame heard on FSK 4800
const char *aprs_beacon_hold(uint32_t *next_s);	// 1.5: what holds the timed beacons (0 nothing) and the seconds to the next (0xFFFFFFFF none)
int aprs_send_raw(const uint8_t *frame, int len);	// a frame (no FCS) as tones, in the FEC set (its C bits set
							// in place, the AX.25 2.0 way); the caller keys
int aprs_tx_fec(void);			// EA7JRS: the FEC of the frame going out now (a KISS port's, or the APRS app's)
void aprs_kiss_in(int cmd, const uint8_t *d, int n);	// EA7JRS: a KISS frame from the computer: its command byte, the rest
int aprs_kiss_waiting(void);		// EA7JRS: KISS frames queued to send
uint8_t *aprs_kiss_mem(unsigned *n);	// EA7JRS: the KISS queue's memory, for D-RATS (KISS off then)
void aprs_kiss_clear(void);		// EA7JRS: the KISS queue emptied (the cable's mode changed)
extern uint32_t aprs_kiss_drops;	// EA7JRS: KISS frames dropped (queue full, or waiting over 30 s)
void aprs_set_path(int sel);		// 1.2: 0 WIDE1-1,WIDE2-1  1 WIDE2-1  2 WIDE2-2  3 WIDE1-1  4 none
void aprs_my_call(char *out);		// "EA7JRS-9" (from Settings)
const char *aprs_fec_name(int fec);
// ---- the group (ARTS-like watch by APRS, as the tracker's) and the emergency by message (EAI) ----
enum { TEAM_UNKNOWN, TEAM_IN, TEAM_OUT };
typedef struct { uint32_t heard_s; uint8_t state, ever; } aprs_team_t;	// heard_s: seconds since it was last heard
extern aprs_team_t aprs_team[APRS_TEAM];
extern const uint8_t aprs_team_out_min[], aprs_team_km[], aprs_team_poll_min[], aprs_eai_min[], aprs_mandown_min[];
#define N_TEAM_OUT 5
#define N_TEAM_KM 6
#define N_TEAM_POLL 4
#define N_EAI_MIN 7
#define N_MANDOWN 5
int aprs_team_slot(const char *call);		// which member a call is (-1 none)
int aprs_team_toggle(const char *call);		// add or remove: the members now, or -1 when full
int aprs_team_event(char call[10]);		// a member just came in range (TEAM_IN) or left (TEAM_OUT); 0 none
int aprs_team_ping(int slot);			// a "ping" to a member (-1: every member); how many sent
int aprs_team_say(const char *text);		// a text to every member in range; how many
void aprs_emergency_for(int minutes, const char *by);	// your emergency for so long (EAI, man down); by: who asked ("" you)
uint32_t aprs_emergency_left_s(void);		// 0: not timed
extern char aprs_eai_by[10];			// who started it by message
void aprs_emergency(int on);		// your own emergency: Mic-E Emergency beacons every minute until turned off (not kept over power off)
int aprs_emergency_on(void);
