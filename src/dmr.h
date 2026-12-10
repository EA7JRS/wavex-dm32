// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: DMR Tier II voice (dmr.c)
#pragma once
#include <stdint.h>
typedef struct { uint32_t src, dst; uint8_t group, active, ts, cc, emergency; uint32_t seq; char alias[32]; uint8_t filtered; } dmr_call_t;	// filtered (1.1.3): a group not in the channel's receive list: not played
typedef struct { uint32_t bursts, lost, bad_frames, lcs, terms, restarts, tx_bursts, bad_data, unusable; } dmr_stats_t;
extern dmr_call_t dmr_call;		// the call heard now (or last)
extern dmr_stats_t dmr_stats;
extern uint32_t dmr_rftx_n;
extern int dmr_emergency;		// send emergency calls
void dmr_start(uint32_t rx_hz, int cc, int ts);
void dmr_rx_groups(const uint32_t *tg, int n);	// 1.1.3: only these talk groups play (n 0: every group)	// DMR receive on rx_hz; ts 1/2 (0 = either)
void dmr_stop(void);			// back to FM (the caller retunes)
int dmr_active(void);
int dmr_tx(int on, uint32_t tx_hz, int power, uint32_t dst, int group, uint32_t src);	// PTT; 0 = refused / ended
int dmr_transmitting(void);
void dmr_poll(void);			// main loop: codec work, receiver upkeep
void dmr_set_repeater(int on);		// a repeater channel: aligned transmit, wake-up when not heard
int dmr_tx_failed(void);			// the repeater didn't answer the wake-up
void dmr_tx_cleanup(void);
#define DMR_NMSG 32
typedef struct { uint32_t src, dst; uint8_t group, mine; char text[64]; } dmr_msg_t;
extern dmr_msg_t dmr_msgs[DMR_NMSG];	// the last texts heard (and sent), oldest first
extern int dmr_nmsg;
extern uint32_t dmr_msg_seq;
typedef struct { uint32_t src, dst, seq; char kind; } dmr_sig_t;
extern dmr_sig_t dmr_sig;
extern char dmr_offer[64]; extern uint32_t dmr_offer_from, dmr_offer_seq;	// a channel shared to us ("#WXH ...")		// the last call signal heard (seq counts them)
int dmr_send_sig(uint32_t tx_hz, int power, uint32_t dst, uint32_t src, char kind);	// the Call app: R ring, A answer, D decline, E end
// Positions heard (GPS Info in the embedded LC, or an LRRP location report on UDP 4001), the last few by ID
#define DMR_NPOS 8
typedef struct { uint32_t id; int32_t lat_e5, lon_e5; } dmr_pos_t;
extern dmr_pos_t dmr_pos[DMR_NPOS];
extern uint32_t dmr_pos_seq;
const dmr_pos_t *dmr_pos_of(uint32_t id);	// 0 if none heard
int dmr_send_text(uint32_t tx_hz, int power, uint32_t dst, int group, uint32_t src, const char *text);	// ETSI IP text
int dmr_send_position(uint32_t tx_hz, int power, uint32_t gateway, uint32_t src, int32_t lat_e5, int32_t lon_e5);	// APRS over DMR (LRRP)
// the hotspot: every burst heard (kind: data type, or 0x100 | voice burst 1-6 = A-F, d its 12 / 27 bytes), and raw
// bursts to send in direct-mode timing (type: data type with its 10 / 12 / 18 / 24 bytes, or 0x80 | voice index 0-5)
extern void (*dmr_raw_rx)(int kind, const volatile uint8_t *d, int crc_ok, int slot);
int dmr_raw_space(void);
int dmr_raw_push(int type, const uint8_t *d, int len);
int dmr_raw_begin(uint32_t tx_hz, int power);
void dmr_raw_end(int now);
void dmr_set_alias(const char *t);		// talker alias to send (1.1): "" none
