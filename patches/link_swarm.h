/* Shared interface between custom_seq.c and link_swarm.c when built with -DWITH_LINK_SWARM. */
#ifndef LINK_SWARM_H
#define LINK_SWARM_H
#include <stdint.h>

/* ---- Link/Swarm RX Modes (Mode 4 Steps 1..8, stored in fw_ls_rx 0..7) ---- */
enum {
    LS_RX_OFF         = 0,  /* Step 1: Stock MIDI (+ CC 102-109 always listened) */
    LS_RX_HARM_TRIAD  = 1,  /* Step 2: Harmony Triad/Chord follower (Root/3rd/5th/7th/Arp) */
    LS_RX_HARM_BASS   = 2,  /* Step 3: Harmony Bass follower (-2/-1 oct, Root or Root/5th) */
    LS_RX_PAT_RELAY   = 3,  /* Step 4: Live SysEx Pattern Relay receiver (+ arrival mutation) */
    LS_RX_CROSS_MOD   = 4,  /* Step 5: Incoming notes/telemetry modulate custom_seq Mod 1 & 2 */
    LS_RX_STEP_POKE   = 5,  /* Step 6: Incoming notes nudge step / flip bounce / ratchet */
    LS_RX_NOTE_INJECT = 6,  /* Step 7: Incoming notes inject into live step / Turing reg */
    LS_RX_HOCKET      = 7,  /* Step 8: Call & Response when upstream drops a step */
};

/* ---- Link/Swarm TX & Routing Flags (Mode 4 Steps 9..16, stored in fw_ls_tx) ---- */
#define LS_TX_HARMONY    (1u << 0)  /* Step  9: TX Harmony Conductor (Scale/Tonic/Progression) */
#define LS_TX_PAT_RELAY  (1u << 1)  /* Step 10: TX Pattern Relay auto-send (16/32/64/128 steps) */
#define LS_TX_BAKE_MUT   (1u << 2)  /* Step 11: TX Bake evolved engine notes into Relay */
#define LS_TX_TELEM      (1u << 3)  /* Step 12: TX Pitch -> Mod telemetry */
#define LS_TX_HOCKET     (1u << 4)  /* Step 13: TX Hocket notification on dropped step */
#define LS_TX_PAT_SYNC   (1u << 5)  /* Step 14: TX Pattern / Chain slot sync */
#define LS_TX_SOFT_THRU  (1u << 6)  /* Step 15: Ring-safe Soft Thru (origin + TTL guard) */
#define LS_TX_BAR_QUANT  (1u << 7)  /* Step 16: Bar-quantized Relay pattern swap */

/* ---- Custom SysEx Protocol: F0 7D 56 <cmd> <src> <dst> <ttl> ... F7 ---- */
#define LS_SYX_ID        0x7Du      /* Educational / Experimental MIDI Manufacturer ID */
#define LS_SYX_MAGIC     0x56u      /* 'V' for Volca Modular */
#define LS_CMD_HARMONY   0x01u
#define LS_CMD_PATTERN   0x02u
#define LS_CMD_CTRL      0x03u

#define LS_SUB_TELEM     0x01u
#define LS_SUB_HOCKET    0x02u
#define LS_SUB_PAT_SYNC  0x03u
#define LS_SUB_PROG_CMD  0x04u

#define LS_DST_NEXT      0x7Eu      /* Immediate neighbor in ring (consume, do not forward) */
#define LS_DST_ALL       0x7Fu      /* Broadcast to all Volcas (consume + forward with ttl-1) */
#define LS_TTL_INIT      4u

/* ---- Chord Quality IDs (exact chromatic intervals, or diatonic in active scale) ---- */
enum {
    LS_Q_MAJ   = 0,  /* {0, 4, 7, 12} */
    LS_Q_MIN   = 1,  /* {0, 3, 7, 12} */
    LS_Q_DOM7  = 2,  /* {0, 4, 7, 10} */
    LS_Q_MIN7  = 3,  /* {0, 3, 7, 10} */
    LS_Q_MAJ7  = 4,  /* {0, 4, 7, 11} */
    LS_Q_HDIM7 = 5,  /* {0, 3, 6, 10} iiø7 */
    LS_Q_DIM7  = 6,  /* {0, 3, 6,  9} #Idim7 */
    LS_Q_ALT7  = 7,  /* {0, 4, 8, 10} V7alt */
    LS_Q_MIN6  = 8,  /* {0, 3, 7,  9} i6 */
    LS_Q_DIAT  = 9,  /* Diatonic in active fw_scale (Circle of 5ths & Live Note-Driven) */
};

/* ---- Callbacks from custom_seq.c -> link_swarm.c ---- */
void ls_ui_draw_leds(void);
void ls_ui_on_exit(void);
void ls_ui_on_rec_press(void);
void ls_ui_on_step_tap(uint32_t mask);
void ls_ui_on_knob(int id, uint32_t val);
void ls_ui_on_live_depth(uint32_t val);

void ls_on_pre_step(int pat_wrapped);
void ls_on_step_drop(uint32_t step, uint8_t note);
int  ls_should_force_play(uint32_t step, uint8_t *out_note);
int  ls_transform_note(int *oct, int *key, int send_midi, uint32_t r3);
uint8_t ls_eff_mod1(uint8_t base);
uint8_t ls_eff_mod2(uint8_t base);
int  ls_consume_poke_ratchet(void);
int  ls_consume_poke_step(int *delta_out);
void ls_on_ms_tick(void);

/* ---- Helpers exported by custom_seq.c -> link_swarm.c ---- */
uint32_t cs_scale_len(void);
int  cs_clamp(int v, int lo, int hi);
int  cs_to_deg(int oct, int key, int slen);
void cs_from_deg(int deg, int slen, int *oct_out, int *key_out);
void cs_flush_if_chained(void);
void cs_reset_runtime(void);
void cs_show_bar(uint32_t count);
void cs_link_flush_pat(void);
void cs_link_reset_runtime(void);
void cs_link_redraw_ui(void);
void cs_link_show_bar(uint32_t count);
void cs_link_output_note(int oct, int key, int send_midi, uint32_t r3);
void cs_link_inject_turing(int deg);

#endif
