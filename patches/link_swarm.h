/* Shared interface between custom_seq.c and link_swarm.c when built with -DWITH_LINK_SWARM. */
#ifndef LINK_SWARM_H
#define LINK_SWARM_H
#include <stdint.h>

/* ---- Link/Swarm RX Modes (Swarm Setup Steps 1..8, stored globally in ls_p.rx 0..7) ---- */
enum {
    LS_RX_OFF         = 0,  /* Step 1: Stock MIDI (+ CC 102-116 always listened) */
    LS_RX_HARM_TRIAD  = 1,  /* Step 2: Harmony Triad/Chord follower (Root/3rd/5th/7th/Arp) */
    LS_RX_HARM_BASS   = 2,  /* Step 3: Harmony Bass follower (-2/-1 oct, Root or Root/5th) */
    LS_RX_PAT_RELAY   = 3,  /* Step 4: Live SysEx Pattern Relay receiver (+ arrival mutation) */
    LS_RX_CROSS_MOD   = 4,  /* Step 5: Incoming notes/telemetry modulate custom_seq Mod 1 & 2 */
    LS_RX_STEP_POKE   = 5,  /* Step 6: Incoming notes nudge step / flip bounce / ratchet */
    LS_RX_NOTE_INJECT = 6,  /* Step 7: Incoming notes inject into live step / Turing reg */
    LS_RX_HOCKET      = 7,  /* Step 8: Call & Response when upstream drops a step */
};

/* ---- Link/Swarm TX & Routing Flags (Swarm Setup Steps 9..16, stored globally in ls_p.tx) ---- */
#define LS_TX_HARMONY    (1u << 0)  /* Step  9: TX Harmony Conductor (Scale/Tonic/Progression) */
#define LS_TX_PAT_RELAY  (1u << 1)  /* Step 10: TX Pattern Relay auto-send (16/32/64/128 steps) */
#define LS_TX_BAKE_MUT   (1u << 2)  /* Step 11: TX Bake evolved engine notes into Relay */
#define LS_TX_TELEM      (1u << 3)  /* Step 12: TX Pitch -> Mod telemetry */
#define LS_TX_HOCKET     (1u << 4)  /* Step 13: TX Hocket notification on dropped step */
#define LS_TX_PAT_SYNC   (1u << 5)  /* Step 14: TX Pattern / Chain slot sync */
#define LS_TX_SOFT_THRU  (1u << 6)  /* Step 15: Ring-safe Soft Thru (origin + TTL guard) */
#define LS_TX_BAR_QUANT  (1u << 7)  /* Step 16: Bar-quantized Relay pattern swap */

/* ---- Global Swarm flags (ls_p.flags) ---- */
#define LS_FLAG_PROG_LOCK (1u << 0) /* explicit progression override (CC 102 / Chord Editor) */
#define LS_FLAG_POLY_MIDI (1u << 1) /* 4-voice simultaneous MIDI Chord Out on unit MIDI ch */

/* ---- Harmony trigger flags (LS_CMD_HARMONY trig byte) ---- */
#define LS_TRIG_CHANGE    (1u << 0) /* chord changed during playback / note trigger */
#define LS_TRIG_AUDITION  (1u << 1) /* live 4-Volca audition from Chord Editor */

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

/* ---- Chord Quality IDs (0..14 chromatic/snapped, 15 = exact 16-key scale/custom mask) ---- */
enum {
    LS_Q_MAJ     = 0,  /* {0, 4, 7, 12} */
    LS_Q_MIN     = 1,  /* {0, 3, 7, 12} */
    LS_Q_SUS2    = 2,  /* {0, 2, 7, 14} */
    LS_Q_SUS4    = 3,  /* {0, 5, 7, 12} */
    LS_Q_MAJ7    = 4,  /* {0, 4, 7, 11} */
    LS_Q_MIN7    = 5,  /* {0, 3, 7, 10} */
    LS_Q_DOM7    = 6,  /* {0, 4, 7, 10} */
    LS_Q_MAJ9    = 7,  /* {0, 4, 11, 14} */
    LS_Q_MIN9    = 8,  /* {0, 3, 10, 14} */
    LS_Q_9SUS4   = 9,  /* {0, 5, 10, 14} */
    LS_Q_MIN6    = 10, /* {0, 3, 7,  9} */
    LS_Q_MAJ69   = 11, /* {0, 4, 9, 14} */
    LS_Q_HDIM7   = 12, /* {0, 3, 6, 10} m7b5 */
    LS_Q_QUARTAL = 13, /* {0, 5, 10, 15} stacked 4ths */
    LS_Q_OPEN5   = 14, /* {0, 7, 12, 19} open fifths */
    LS_Q_MASK    = 15, /* exact 16-key mask in active fw_scale (custom & scale-adaptive) */
};

/* ---- Global Swarm & Chord Editor callbacks from custom_seq.c -> link_swarm.c ---- */
void ls_toggle_enabled(void);
int  ls_is_enabled(void);

void ls_ui_draw_leds(void);
void ls_ui_on_exit(void);
void ls_ui_on_rec_press(void);
void ls_ui_on_step_tap(uint32_t mask);
void ls_ui_on_knob(int id, uint32_t val);
void ls_ui_on_live_depth(uint32_t val);

void ls_ce_on_enter(void);
void ls_ce_on_exit(void);
void ls_ce_draw_leds(void);
void ls_ce_draw_func_leds(void);
int  ls_ce_on_func_tap(void);
void ls_ce_on_rec_press(void);
void ls_ce_on_step_tap(uint32_t mask);
void ls_ce_on_knob(int id, uint32_t val);
int  ls_ce_on_func_step(uint32_t mask);
void ls_ce_save_to_slot(uint32_t slot);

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
void cs_led(int layer, uint32_t led, int on);
void cs_led_mask(int layer, uint16_t mask);
void cs_set_leds(uint16_t m0, uint16_t m2);
void cs_link_redraw_ui(void);
void cs_link_output_note(int oct, int key, int send_midi, uint32_t r3);
void cs_link_inject_turing(int deg);
void cs_link_stop_preview(void);

#endif
