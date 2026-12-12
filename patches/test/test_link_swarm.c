/* Host-side 4-Volca ring & ensemble simulation of custom_seq.c + link_swarm.c.
 *
 * Runs the EXACT production C code across 4 independent virtual Volca Modular
 * instances (Device IDs 1..4) wired in a closed MIDI ring:
 *     V0 (ID 1) -> V1 (ID 2) -> V2 (ID 3) -> V3 (ID 4) -> V0 (ID 1)
 *
 * Tests:
 *  1. Mode 4 UI cycle, sequential MEMORY <-> REC alternating blink, split
 *     1-8 RX / 9-16 TX strip, 3-knob Catch Mode (LPG1/LPG2/SPACE), live
 *     [FUNC]+LPG1 Depth macro, REC tap push vs Hold-REC+step direct beam,
 *     and CLEAR ALL preservation of +0x2F4..+0x2FB.
 *  2. All 16 user-specified Blues/Jazz/Modal/Neo-Soul/Circle-of-5ths/Live
 *     chord progressions across 4 Volcas (Conductor + 3rd + 5th/7th + Bass),
 *     verifying exact MIDI pitch numbers, true chromatic voicings (#Idim7,
 *     V7alt, iiø7, i6, bVIImaj7), zero fw_scale corruption, slow broadcast
 *     rates (16 / 32 / 64 / 128 steps), touch-keyboard & MIDI-note steering,
 *     and zero infinite ring loops (origin + TTL + 0xF8 clock guard).
 *  3. 4-Volca Ring Pattern Relay (~59-byte compact SysEx): lossless 44-byte
 *     7-bit packing/unpacking, bar-quantized apply without stopping playback,
 *     arrival & bake mutation, receiver Link settings preserved, and targeted
 *     direct beam (V0 -> V2 through V1 Soft Thru).
 *  4. Custom CCs 102..109, Cross-Mod, Step Poke, Note/Turing Inject, Hocket,
 *     Pattern Sync, stock Korg SysEx coexistence, and interleaved 0xF8 clock.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define FW_H
#define WITH_LINK_SWARM

#define FW_PAT_SIZE    0x300u
#define FW_BTN_FUNC    0x80u
#define FW_BTN_MEM     0x40u
#define FW_BTN_REC     0x20u
#define FW_BTN_PLAY    0x10u
#define FW_SEQ_BOUNCE  0x0400u
#define FW_SEQ_STOCH   0x0800u
#define FW_PARAM_TIME  6
#define FW_PARAM_LPG1  7
#define FW_PARAM_LPG2  8
#define FW_PARAM_SPACE 9

/* Exact stock 1.08 scale table from app.bin @ 0x0801ac5e */
static const int8_t fw_scale_notes[96] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,      /* 0: Chromatic (12) */
    0, 2, 4, 5, 7, 9, 11,                      /* 1: Major (7) */
    0, 2, 3, 5, 7, 8, 10,                      /* 2: Natural Minor (7) */
    0, 2, 3, 5, 7, 8, 11,                      /* 3: Harmonic Minor (7) */
    0, 2, 3, 5, 7, 9, 11,                      /* 4: Melodic Minor (7) */
    0, 2, 3, 5, 7, 9, 10,                      /* 5: Dorian (7) */
    0, 1, 3, 5, 7, 8, 10,                      /* 6: Phrygian (7) */
    0, 2, 4, 6, 7, 9, 11,                      /* 7: Lydian (7) */
    0, 1, 3, 6, 7, 8, 11,                      /* 8: Gypsy (7) */
    0, 2, 4, 6, 8, 10,                         /* 9: Whole Tone (6) */
    0, 1, 5, 7, 8,                             /* 10: Pelog (5) */
    0, 3, 5, 7, 10,                            /* 11: Minor Pent (5) */
    0, 2, 4, 7, 9,                             /* 12: Major Pent (5) */
    0, -1, -2, -3, -4, -5, -6                  /* 13: Chromatic Reverse */
};
static const uint8_t fw_scale_lens[14] = {
    12, 7, 7, 7, 7, 7, 7, 7, 7, 6, 5, 5, 5, 12
};
static const uint8_t fw_scale_offs[14] = {
    0, 12, 19, 26, 33, 40, 47, 54, 61, 68, 74, 79, 84, 0
};

/* ---- Per-Volca hardware state ---- */
#define MIDI_Q_SZ 2048u

typedef struct {
    uint8_t  midi_ch;        /* Device ID 0..15 */
    uint8_t  pat_slots[16 * FW_PAT_SIZE];
    uint8_t  cur_pat_buf[FW_PAT_SIZE];
    uint8_t  hw_btns;
    uint8_t  btn_held;
    uint8_t  ui_view;
    uint16_t func_leds;
    uint16_t touch_held;
    uint8_t  clk_state;
    uint8_t  cur_step;
    uint8_t  step_rec;
    uint8_t  bounce_dir;
    uint16_t chain_mask;
    uint8_t  cur_pat;
    uint8_t  pending_pat;
    uint8_t  last_midi_note;
    uint8_t  note_source;
    uint8_t  rec_armed;
    uint8_t  playing;
    uint8_t  subtick;
    uint8_t  ui_led_view;
    uint8_t  motion_step;
    uint8_t  seq_first_step;
    uint8_t  step_len;
    uint8_t  chain_first;
    uint8_t  midi_rx_clk;
    uint8_t  midi_rx_note;
    uint8_t  midi_tx_enable;
    uint16_t opts;
    uint32_t param_live[10];

    /* LEDs */
    uint16_t led_mask[4];
    uint8_t  led_rec_l0, led_rec_l2;
    uint8_t  led_mem_l0, led_mem_l2;
    int      led_flash_cnt;
    uint32_t led_flash_last;

    /* Modal stacks */
    uint8_t  stack1[8], stack1_len;
    uint8_t  stack2[8], stack2_len;

    /* Audio / MIDI observation */
    int      last_midi_pitch;
    int      note_count;
    int      midi_notes_log[256];
    int      midi_notes_n;
    int      gate_trigs;
    int      stock_cc_calls;
    int      stock_note_on_calls;
    int      stock_syx_bytes;
    int      next_knob_calls;
    uint32_t next_knob_val;
    int      next_knob_id;
    int      clk_rx_seen;

    /* UART MIDI TX & RX FIFOs */
    uint8_t  tx_q[MIDI_Q_SZ];
    uint32_t tx_head, tx_tail;
    uint8_t  rx_q[MIDI_Q_SZ];
    uint32_t rx_head, rx_tail;

    /* PRNG */
    uint32_t rng;

    /* Snapshots of custom_seq.c `cs` and link_swarm.c `ls` structs */
    uint8_t  cs_blob[512];
    uint8_t  ls_blob[512];
} Volca;

static Volca units[4];
static Volca *V = &units[0];
static int    cur_unit = 0;

/* Map fw_* macros directly onto active Volca *V */
#define fw_pat_slots      (V->pat_slots)
#define fw_cur_pat_buf    (V->cur_pat_buf)
#define fw_hw_btns        (V->hw_btns)
#define fw_btn_held       (V->btn_held)
#define fw_ui_view        (V->ui_view)
#define fw_func_leds      (V->func_leds)
#define fw_touch_held     (V->touch_held)
#define fw_clk_state      (V->clk_state)
#define fw_cur_step       (V->cur_step)
#define fw_step_rec       (V->step_rec)
#define fw_bounce_dir     (V->bounce_dir)
#define fw_chain_mask     (V->chain_mask)
#define fw_cur_pat        (V->cur_pat)
#define fw_pending_pat    (V->pending_pat)
#define fw_last_midi_note (V->last_midi_note)
#define fw_note_source    (V->note_source)
#define fw_rec_armed      (V->rec_armed)
#define fw_playing        (V->playing)
#define fw_subtick        (V->subtick)
#define fw_ui_led_view    (V->ui_led_view)
#define fw_motion_step    (V->motion_step)
#define fw_seq_first_step (V->seq_first_step)
#define fw_step_len       (V->step_len)
#define fw_chain_first    (V->chain_first)
#define fw_midi_rx_clk    (V->midi_rx_clk)
#define fw_midi_rx_note   (V->midi_rx_note)
#define fw_midi_tx_enable (V->midi_tx_enable)
#define fw_opts           (V->opts)
#define fw_param_val(id)  (V->param_live[(uint32_t)(id)])

#define fw_pat_notes      (V->cur_pat_buf + 0x18u)
#define fw_rvb_preset     (*(uint8_t  *)(V->cur_pat_buf + 0x28u))
#define fw_rvb_decay      (*(uint8_t  *)(V->cur_pat_buf + 0x29u))
#define fw_rvb_drive      (*(uint8_t  *)(V->cur_pat_buf + 0x2Au))
#define fw_rvb_flags      (*(uint8_t  *)(V->cur_pat_buf + 0x2Bu))
#define fw_active_steps   (*(uint16_t *)(V->cur_pat_buf + 0x30u))
#define fw_ties_fwd       (*(uint16_t *)(V->cur_pat_buf + 0x34u))
#define fw_ties_rev       (*(uint16_t *)(V->cur_pat_buf + 0x36u))
#define fw_seq_flags      (*(uint16_t *)(V->cur_pat_buf + 0x38u))
#define fw_scale          (*(uint8_t  *)(V->cur_pat_buf + 0x3Cu))
#define fw_tonic          (*(uint8_t  *)(V->cur_pat_buf + 0x3Du))
#define fw_step_cond      (V->cur_pat_buf + 0x2E0u)
#define fw_cs_mode        (*(uint8_t  *)(V->cur_pat_buf + 0x2F0u))
#define fw_cs_mod1        (*(uint8_t  *)(V->cur_pat_buf + 0x2F1u))
#define fw_cs_mod2        (*(uint8_t  *)(V->cur_pat_buf + 0x2F2u))
#define fw_cs_flags       (*(uint8_t  *)(V->cur_pat_buf + 0x2F3u))
#define fw_ls_rx          (*(uint8_t  *)(V->cur_pat_buf + 0x2F4u))
#define fw_ls_tx          (*(uint8_t  *)(V->cur_pat_buf + 0x2F5u))
#define fw_ls_mod1        (*(uint8_t  *)(V->cur_pat_buf + 0x2F6u))
#define fw_ls_mod2        (*(uint8_t  *)(V->cur_pat_buf + 0x2F7u))
#define fw_ls_target      (*(uint8_t  *)(V->cur_pat_buf + 0x2F8u))
#define fw_ls_depth       (*(uint8_t  *)(V->cur_pat_buf + 0x2F9u))
#define fw_ls_prog        (*(uint8_t  *)(V->cur_pat_buf + 0x2FAu))
#define fw_ls_flags       (*(uint8_t  *)(V->cur_pat_buf + 0x2FBu))

#define FW_U32(addr) (*(uint32_t *)(V->cur_pat_buf + ((addr) - 0x2000e0c4u)))

void cs_view_led_update(uint32_t view);
void cs_seq_note_on(int oct, int key, int send_midi, uint32_t r3);

/* ---- Stock firmware stubs ---- */
static uint8_t stack_rm(uint8_t *a, uint8_t len, uint8_t v)
{
    for (uint8_t i = 0; i < len; i++) {
        if (a[i] == v) {
            for (uint8_t j = i; j + 1u < len; j++) a[j] = a[j + 1u];
            return (uint8_t)(len - 1u);
        }
    }
    return len;
}

static void fw_led_set(int layer, uint32_t led, int on)
{
    if (layer >= 0 && layer < 4 && led < 16u) {
        if (on) V->led_mask[layer] |= (uint16_t)(1u << led);
        else    V->led_mask[layer] &= (uint16_t)~(1u << led);
    }
    if (led == 0x25u) {
        if (layer == 0) V->led_rec_l0 = (uint8_t)(on ? 1 : 0);
        if (layer == 2) V->led_rec_l2 = (uint8_t)(on ? 1 : 0);
    }
    if (led == 0x26u) {
        if (layer == 0) V->led_mem_l0 = (uint8_t)(on ? 1 : 0);
        if (layer == 2) V->led_mem_l2 = (uint8_t)(on ? 1 : 0);
    }
}

static void fw_led_set_mask(int layer, uint32_t unused, uint16_t mask)
{
    (void)unused;
    if (layer >= 0 && layer < 4) V->led_mask[layer] = mask;
}

static void fw_led_flash(uint32_t led, int count)
{
    (void)count;
    V->led_flash_cnt++;
    V->led_flash_last = led;
}

static void fw_memcpy(void *dst, const void *src, uint32_t len) { memcpy(dst, src, len); }

static void fw_view_refresh(void)
{
    uint8_t top1 = V->stack1_len ? V->stack1[V->stack1_len - 1u] : 0u;
    uint8_t top2 = V->stack2_len ? V->stack2[V->stack2_len - 1u] : 0u;
    V->ui_view = top1 ? top1 : top2;
    cs_view_led_update(V->ui_view == 0x13u ? top2 : V->ui_view);
}

static int fw_view_push(int view)
{
    uint8_t v = (uint8_t)view;
    if (v == 0x13u || v == 0x14u || v == 0x27u) {
        V->stack1_len = stack_rm(V->stack1, V->stack1_len, v);
        V->stack1[V->stack1_len++] = v;
    } else {
        V->stack2_len = stack_rm(V->stack2, V->stack2_len, v);
        V->stack2[V->stack2_len++] = v;
    }
    fw_view_refresh();
    return V->ui_view;
}

static void fw_view_pop(int view)
{
    uint8_t v = (uint8_t)view;
    V->stack1_len = stack_rm(V->stack1, V->stack1_len, v);
    V->stack2_len = stack_rm(V->stack2, V->stack2_len, v);
    fw_view_refresh();
}

static void fw_close_modals(void) { V->stack2_len = 0; fw_view_refresh(); }
void cs_on_close_modals(void);
static void fw_mem_btn(int press, int cancel)
{
    (void)cancel;
    if (press) {
        V->btn_held |= FW_BTN_MEM;
        V->hw_btns  |= FW_BTN_MEM;
        fw_led_set(0, 0x26u, 1);
        if (V->btn_held & FW_BTN_FUNC) cs_on_close_modals(); /* mirrors 0x08010E52 */
        fw_view_push(0x14);
    } else {
        V->btn_held &= (uint8_t)~FW_BTN_MEM;
        if (!cancel) V->hw_btns &= (uint8_t)~FW_BTN_MEM;
        fw_led_set(0, 0x26u, 0);
        fw_view_pop(0x14);
    }
}
static void fw_func_step_btn(uint32_t mask) { (void)mask; }
static void fw_gate_release(void) {}
static void fw_gate_trigger(void) { V->gate_trigs++; }
static void fw_update_vco2(int m) { (void)m; }
static void fw_view_leds(uint32_t v) { V->ui_led_view = (uint8_t)v; }
static void fw_active_tap(uint32_t m) { (void)m; }
static void fw_ms_tick(void) {}
static void fw_kbd_release(void) {}
static void fw_motion_interp(void) {}

static void fw_midi_tx_byte(uint32_t b)
{
    uint32_t nxt = (V->tx_head + 1u) % MIDI_Q_SZ;
    assert(nxt != V->tx_tail);
    V->tx_q[V->tx_head] = (uint8_t)(b & 0xFFu);
    V->tx_head = nxt;
}

static uint32_t fw_midi_rx_pop(void)
{
    if (V->rx_head == V->rx_tail) return 0xFFu;
    uint8_t b = V->rx_q[V->rx_tail];
    V->rx_tail = (V->rx_tail + 1u) % MIDI_Q_SZ;
    return b;
}

static uint32_t fw_midi_ch_get(void) { return V->midi_ch; }
static void fw_midi_note_on(uint32_t note)  { (void)note; }
static void fw_midi_note_off(uint32_t note) { (void)note; }

static void fw_midi_rx_cc(int ch, uint32_t cc, uint32_t val)
{
    (void)ch; (void)cc; (void)val;
    V->stock_cc_calls++;
}

static void fw_midi_rx_note_on(int ch, int note, uint32_t vel)
{
    (void)ch; (void)note; (void)vel;
    V->stock_note_on_calls++;
}

static void fw_midi_rx_note_off(int ch, uint32_t note) { (void)ch; (void)note; }
static void fw_note_on_src(int oct, int key, uint32_t src) { (void)oct; (void)key; (void)src; }

/* Exact pitch calculation mirroring stock FUN_080127f0 */
static void fw_set_note(int oct, int key, int send_midi, uint32_t r3)
{
    (void)r3;
    uint32_t sc = fw_scale;
    uint32_t sl = (sc < 14u) ? fw_scale_lens[sc] : 12u;
    if (key < 3) { key += (int)sl; oct -= 1; }
    int q = (key - 3) / (int)sl;
    oct += q;
    int idx = (key - 3) - (int)sl * q;
    int8_t semi = fw_scale_notes[(uint32_t)idx + fw_scale_offs[sc]];
    if (sc == 13u) oct = -oct;
    int midi = oct * 12 + (int)fw_tonic + (int)semi + 60;
    V->last_midi_pitch = midi;
    V->note_count++;
    if (V->midi_notes_n < 256) V->midi_notes_log[V->midi_notes_n++] = midi;
    if (send_midi) V->last_midi_note = (uint8_t)(midi & 0x7Fu);
}

static void fw_play_step(void)
{
    uint8_t n = fw_pat_notes[fw_cur_step];
    if (n & 0x80u) {
        int oct = (int)((n & 0x7Fu) >> 4) - 4;
        int key = (int)(n & 0x0Fu);
        cs_seq_note_on(oct, key, 1, 0u);
    }
}

static void fw_load_pattern(uint32_t pat)
{
    if (pat < 16u) {
        memcpy(fw_cur_pat_buf, fw_pat_slots + pat * FW_PAT_SIZE, FW_PAT_SIZE);
        fw_cur_pat = (uint8_t)pat;
    }
    fw_pending_pat = 0xFFu;
}

static uint32_t fw_rand(uint32_t range)
{
    uint32_t x = V->rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    V->rng = x;
    return range ? (x % range) : x;
}

/* Chained-wrapper targets */
void cs_next_toggle_rec(void) { V->rec_armed ^= 1u; }
uint32_t cs_next_func_rec(void) { return 0u; }
void cs_next_knob_set_param(int id, uint32_t val, int send_cc)
{
    (void)send_cc;
    V->next_knob_calls++;
    V->next_knob_id  = id;
    V->next_knob_val = val;
    V->param_live[id] = val;
}
void cs_next_pre_step(void) {}
void cs_next_load_pat(uint32_t pat) { fw_load_pattern(pat); }
void cs_next_set_note(int oct, int key, int send_midi, uint32_t r3) { fw_set_note(oct, key, send_midi, r3); }
void cs_next_clear_all(void)
{
    memset(fw_pat_notes, 0, 16);
    memset(fw_cur_pat_buf + 0x2E0u, 0, 28);
}

/* Include BOTH exact production patch files! */
#include "../custom_seq.c"
#include "../link_swarm.c"

/* ---- Multi-Volca context switcher ---- */
static void select_unit(int idx)
{
    assert(sizeof(cs) <= sizeof(V->cs_blob));
    assert(sizeof(ls) <= sizeof(V->ls_blob));
    memcpy(units[cur_unit].cs_blob, &cs, sizeof(cs));
    memcpy(units[cur_unit].ls_blob, &ls, sizeof(ls));
    cur_unit = idx;
    V = &units[idx];
    memcpy(&cs, V->cs_blob, sizeof(cs));
    memcpy(&ls, V->ls_blob, sizeof(ls));
}

static void init_all_units(void)
{
    memset(units, 0, sizeof(units));
    memset(&cs, 0, sizeof(cs));
    memset(&ls, 0, sizeof(ls));
    for (int i = 0; i < 4; i++) {
        units[i].midi_ch        = (uint8_t)i; /* Device IDs 1, 2, 3, 4 */
        units[i].pending_pat    = 0xFFu;
        units[i].last_midi_note = 0xFFu;
        units[i].step_len       = 72u;
        units[i].midi_rx_clk    = 1u;
        units[i].midi_rx_note   = 1u;
        units[i].midi_tx_enable = 1u;
        units[i].rng            = 0x12345678u + (uint32_t)i * 0x9E3779B9u;
        units[i].param_live[FW_PARAM_LPG1]  = 400u;
        units[i].param_live[FW_PARAM_LPG2]  = 500u;
        units[i].param_live[FW_PARAM_SPACE] = 300u;
        /* Default pattern: 4-on-the-floor C4 notes on steps 0,4,8,12 in Major scale */
        units[i].cur_pat_buf[0x3Cu] = 1u; /* Major */
        units[i].cur_pat_buf[0x3Du] = 0u; /* C */
        for (int s = 0; s < 16; s += 4)
            units[i].cur_pat_buf[0x18u + s] = (uint8_t)(0x80u | (4u << 4) | 3u);
        memcpy(units[i].pat_slots, units[i].cur_pat_buf, FW_PAT_SIZE);
    }
    cur_unit = 0;
    V = &units[0];
}

/* Push a raw byte into unit[idx]'s MIDI RX FIFO */
static void rx_push(int idx, uint8_t b)
{
    Volca *dst = &units[idx];
    uint32_t nxt = (dst->rx_head + 1u) % MIDI_Q_SZ;
    assert(nxt != dst->rx_tail);
    dst->rx_q[dst->rx_head] = b;
    dst->rx_head = nxt;
}

/* Deliver all pending TX bytes around the ring V0->V1->V2->V3->V0 and drain RX */
static int pump_ring(void)
{
    int total_bytes = 0;
    for (int round = 0; round < 12; round++) {
        int moved = 0;
        /* 1. Move TX -> next unit's RX */
        for (int i = 0; i < 4; i++) {
            int nxt = (i + 1) & 3;
            while (units[i].tx_tail != units[i].tx_head) {
                uint8_t b = units[i].tx_q[units[i].tx_tail];
                units[i].tx_tail = (units[i].tx_tail + 1u) % MIDI_Q_SZ;
                rx_push(nxt, b);
                moved++;
                total_bytes++;
            }
        }
        /* 2. Drain each unit's RX through ls_midi_rx_pop */
        for (int i = 0; i < 4; i++) {
            select_unit(i);
            uint32_t b;
            while ((b = ls_midi_rx_pop()) != 0xFFu) {
                if (b == 0xF8u) V->clk_rx_seen++;
                else if (b < 0xF0u) V->stock_syx_bytes++;
            }
        }
        if (!moved) break;
        assert(round < 10); /* Catch any infinite ring loop immediately! */
    }
    return total_bytes;
}

/* Advance one sequencer step on unit[idx] */
static void tick_step(int idx, int step_num)
{
    select_unit(idx);
    V->playing        = 1u;
    V->seq_first_step = (step_num == 0) ? 1u : 0u;
    cs_pre_step();
    uint8_t next_s = (uint8_t)(step_num & 15);
    V->cur_step    = next_s;
    V->motion_step = next_s;
    cs_post_step(1, next_s, 1);
    cs_play_step();
}

/* Exact stock FUNC press / release & FUNC+REC combo simulation (0x080110BE..0x080110CA) */
static void sim_func_press(void)
{
    V->btn_held |= FW_BTN_FUNC;
    V->hw_btns  |= FW_BTN_FUNC;
    cs_on_func_press();
    fw_mem_btn(0, 1);
    fw_view_push(0x13);
}

static void sim_func_release(void)
{
    V->hw_btns &= (uint8_t)~FW_BTN_FUNC;
    if (!(V->btn_held & FW_BTN_FUNC)) return; /* mirrors stock case 7 release guard */
    V->btn_held &= (uint8_t)~FW_BTN_FUNC;
    fw_view_pop(0x13);
}

static uint32_t sim_func_rec_press(void)
{
    V->hw_btns |= FW_BTN_REC;
    cs_on_close_modals();    /* 0x080110BE */
    fw_mem_btn(0, 1);        /* 0x080110C6 */
    uint32_t r = cs_on_func_rec(); /* 0x080110CA */
    V->hw_btns &= (uint8_t)~FW_BTN_REC;
    return r;
}

/* Order A: hold FUNC, hold MEMORY, press REC, release all */
static void sim_combo_func_mem_rec(void)
{
    sim_func_press();
    fw_mem_btn(1, 0);
    assert(sim_func_rec_press() == 1u);
    fw_mem_btn(0, 0);
    sim_func_release();
}

/* Order B: hold MEMORY, hold FUNC, press REC, release all */
static void sim_combo_mem_func_rec(void)
{
    fw_mem_btn(1, 0);
    sim_func_press();
    assert(sim_func_rec_press() == 1u);
    sim_func_release();
    fw_mem_btn(0, 0);
}

/* ================================================================
 * TEST 1: Mode 4 UI, FUNC+MEMORY+REC entry/exit, Swarm CC ignore,
 *         Sequential MEMORY<->REC Blink, Split Strip, 3-Knob Catch,
 *         Live Depth, REC Push/Beam, CLEAR ALL
 * ================================================================ */
static void test_mode4_ui(void)
{
    init_all_units();
    select_unit(0);
    assert(ls_always_true() == 1u);

    /* [MEMORY]+[REC] cycles ONLY Normal -> Step Edit -> Mode Picker -> Normal (no Swarm!) */
    fw_mem_btn(1, 0); cs_toggle_rec(); fw_mem_btn(0, 0);
    assert(cs.ui_mode == CS_UI_STEP_EDIT);
    assert(V->led_rec_l2 == 1 && V->led_mem_l2 == 0);

    fw_mem_btn(1, 0); cs_toggle_rec(); fw_mem_btn(0, 0);
    assert(cs.ui_mode == CS_UI_MODE_PICK);
    assert(V->led_rec_l2 == 1 && V->led_mem_l2 == 1 && V->led_mem_l0 == 0); /* in-phase */

    fw_mem_btn(1, 0); cs_toggle_rec(); fw_mem_btn(0, 0);
    assert(cs.ui_mode == CS_UI_NORMAL && ls.ui_active == 0u);

    /* Stock [FUNC]+[REC] (without MEMORY) still passes through to Step Rec (returns 0)! */
    sim_func_press();
    assert(sim_func_rec_press() == 0u);
    sim_func_release();
    assert(cs.ui_mode == CS_UI_NORMAL);

    /* Enter Swarm Mode via [FUNC]+[MEMORY]+[REC] (Order A: FUNC -> MEM -> REC) */
    sim_combo_func_mem_rec();
    assert(cs.ui_mode == CS_UI_LINK && ls.ui_active == 1u);
    /* Verify sequential alternating blink via hardware XOR:
     * REC (L0=0, L2=1) vs MEMORY (L0=1, L2=1) -> exact anti-phase! */
    assert(V->led_rec_l0 == 0 && V->led_rec_l2 == 1);
    assert(V->led_mem_l0 == 1 && V->led_mem_l2 == 1);

    /* Clean FUNC tap inside Swarm Mode does NOT exit Swarm Mode! */
    sim_func_press();
    sim_func_release();
    assert(cs.ui_mode == CS_UI_LINK && ls.ui_active == 1u);

    /* Incoming MIDI CCs (40-49, 102-109, 110-115) are IGNORED while inside Swarm Mode! */
    int cc_before = V->stock_cc_calls;
    fw_cs_mod1 = 10u;
    fw_ls_prog = 0u;
    fw_rvb_preset = 1u;
    ls_midi_rx_cc(0, 44u, 99u);   /* stock CC 44 */
    ls_midi_rx_cc(0, 102u, 7u);   /* Link progression CC */
    ls_midi_rx_cc(0, 110u, 80u);  /* Mod 1 CC */
    ls_midi_rx_cc(0, 114u, 120u); /* FX preset CC */
    assert(V->stock_cc_calls == cc_before);
    assert(fw_ls_prog == 0u && fw_cs_mod1 == 10u && fw_rvb_preset == 1u);

    /* Toggle Swarm Mode OFF via [FUNC]+[MEMORY]+[REC] (Order A), then re-enter via Order B! */
    sim_combo_func_mem_rec();
    assert(cs.ui_mode == CS_UI_NORMAL && ls.ui_active == 0u);
    /* After exiting Swarm Mode, incoming CCs work normally again! */
    ls_midi_rx_cc(0, 44u, 99u);
    ls_midi_rx_cc(0, 110u, 25u);
    assert(V->stock_cc_calls == cc_before + 1 && fw_cs_mod1 == 50u);

    /* Order B (MEMORY -> FUNC -> REC) enters AND exits Swarm Mode cleanly */
    sim_combo_mem_func_rec();
    assert(cs.ui_mode == CS_UI_LINK && ls.ui_active == 1u);
    sim_combo_mem_func_rec();
    assert(cs.ui_mode == CS_UI_NORMAL && ls.ui_active == 0u);

    /* Re-enter Swarm Mode from Step Edit via [FUNC]+[MEMORY]+[REC] for split-strip tests */
    fw_mem_btn(1, 0); cs_toggle_rec(); fw_mem_btn(0, 0);
    assert(cs.ui_mode == CS_UI_STEP_EDIT);
    sim_combo_func_mem_rec();
    assert(cs.ui_mode == CS_UI_LINK && ls.ui_active == 1u);

    /* Split strip: tap step 2 (RX_HARM_TRIAD) and step 9 (TX_HARMONY) + step 15 (SOFT_THRU) */
    cs_on_step_tap(1u << 1);  /* step 2 -> RX_HARM_TRIAD */
    assert(fw_ls_rx == LS_RX_HARM_TRIAD);
    assert(V->led_mask[2] == (1u << 1));

    cs_on_step_tap(1u << 8);  /* step 9 -> TX_HARMONY */
    cs_on_step_tap(1u << 14); /* step 15 -> TX_SOFT_THRU */
    assert(fw_ls_tx == (LS_TX_HARMONY | LS_TX_SOFT_THRU));
    assert(V->led_mask[0] == ((uint16_t)fw_ls_tx << 8));

    /* All 3 knobs inside Mode 4 are Catch-protected (zero sound writes!) */
    int before_knobs = V->next_knob_calls;
    cs_knob_set_param(FW_PARAM_LPG1,  900u, 1); /* Target */
    cs_knob_set_param(FW_PARAM_LPG2,  700u, 1); /* Mod 1 */
    cs_knob_set_param(FW_PARAM_SPACE, 800u, 1); /* Mod 2 */
    assert(V->next_knob_calls == before_knobs);
    assert(cs.catch_locked[1] && cs.catch_locked[2] && cs.catch_locked[3]);

    /* 900ms auto-restore snaps Mode 4 split strip LEDs back */
    for (int ms = 0; ms < 905; ms++) cs_ms_tick();
    assert(V->led_mask[0] == ((uint16_t)fw_ls_tx << 8));
    assert(V->led_mask[2] == (1u << 1));

    /* REC tap in Mode 4 pushes pattern on release; Hold-REC + step 3 beams directly to ID 3 */
    V->tx_head = V->tx_tail = 0;
    V->hw_btns |= FW_BTN_REC;
    cs_toggle_rec();                /* press REC */
    assert(V->tx_head == V->tx_tail); /* not sent yet! */
    cs_on_step_tap(1u << 2);        /* tap step 3 -> beam directly to Device ID 3 (dst=2)! */
    assert(V->tx_head != V->tx_tail);
    assert(V->tx_q[0] == 0xF0u && V->tx_q[1] == 0x7Du && V->tx_q[2] == 0x56u);
    assert(V->tx_q[3] == LS_CMD_PATTERN && V->tx_q[5] == 2u); /* dst = ID 3 (index 2) */
    uint32_t sent_len = V->tx_head;
    V->hw_btns &= (uint8_t)~FW_BTN_REC;
    cs_ms_tick();                   /* release REC: must NOT double-send! */
    assert(V->tx_head == sent_len);

    /* Plain REC tap without step sends to configured Target (fw_ls_target) */
    V->tx_head = V->tx_tail = 0;
    fw_ls_target = 0u; /* Next Neighbor (0x7E) */
    V->hw_btns |= FW_BTN_REC;
    cs_toggle_rec();
    V->hw_btns &= (uint8_t)~FW_BTN_REC;
    cs_ms_tick();
    assert(V->tx_head == 59u); /* Exact 59-byte compact live Pattern Relay packet! */
    assert(V->tx_q[5] == LS_DST_NEXT && V->tx_q[58] == 0xF7u);

    /* Exit Mode 4 via [MEMORY]+[REC]: MEMORY L0 & L2 cleanly cleared & CCs resumed! */
    fw_mem_btn(1, 0); cs_toggle_rec(); fw_mem_btn(0, 0);
    assert(cs.ui_mode == CS_UI_NORMAL && ls.ui_active == 0u);
    assert(V->led_rec_l2 == 0 && V->led_mem_l0 == 0 && V->led_mem_l2 == 0);

    /* FUNC+MEMORY (WRITE) from Swarm Mode clears was_link on returning to Normal */
    sim_combo_func_mem_rec();
    assert(cs.ui_mode == CS_UI_LINK);
    sim_func_press(); fw_mem_btn(1, 0); /* enters WRITE, exits Swarm */
    fw_mem_btn(0, 0); sim_func_release(); /* back to Normal view 0 */
    assert(cs.ui_mode == CS_UI_NORMAL && cs.was_link == 0u && ls.ui_active == 0u);
    sim_combo_func_mem_rec(); /* must re-enter Swarm cleanly! */
    assert(cs.ui_mode == CS_UI_LINK && ls.ui_active == 1u);
    fw_mem_btn(1, 0); cs_toggle_rec(); fw_mem_btn(0, 0);
    assert(cs.ui_mode == CS_UI_NORMAL && ls.ui_active == 0u);

    /* Catch Mode STILL protects LPG1/LPG2/SPACE in Normal Mode until crossing real values */
    cs_knob_set_param(FW_PARAM_LPG1, 880u, 1); /* real is 400 -> blocked */
    assert(V->next_knob_calls == before_knobs);
    cs_knob_set_param(FW_PARAM_LPG1, 402u, 1); /* within pickup threshold -> unlocked! */
    assert(V->next_knob_calls == before_knobs + 1);

    /* Live [FUNC] + LPG1 Depth macro in Normal Mode (Catch-protected) */
    V->btn_held |= FW_BTN_FUNC;
    cs_knob_set_param(FW_PARAM_LPG1, 512u, 1);
    assert(fw_ls_depth == 128u);
    assert(V->next_knob_calls == before_knobs + 1); /* sound unchanged! */
    V->btn_held &= (uint8_t)~FW_BTN_FUNC;

    /* CLEAR ALL preserves +0x2F4..+0x2FB Link/Swarm settings */
    uint8_t keep_rx = fw_ls_rx, keep_tx = fw_ls_tx, keep_d = fw_ls_depth;
    cs_clear_all();
    assert(fw_ls_rx == keep_rx && fw_ls_tx == keep_tx && fw_ls_depth == keep_d);

    /* Clean FUNC tap still exits Step Edit / Mode Picker, but NOT Swarm Mode */
    fw_mem_btn(1, 0); cs_toggle_rec(); fw_mem_btn(0, 0); /* Step Edit */
    assert(cs.ui_mode == CS_UI_STEP_EDIT);
    sim_func_press(); sim_func_release();
    assert(cs.ui_mode == CS_UI_NORMAL);

    printf("  [OK] Test 1: Mode 4 UI, FUNC+MEM+REC entry/exit, Swarm CC ignore, sequential blink, split strip, 3-knob Catch, REC push/beam\n");
}

/* ================================================================
 * TEST 2: 4-Volca Harmony Ensemble in a Ring — ALL 16 Progressions,
 *         Exact Chromatic Voicings, Slow Rates (16/32/64/128),
 *         Note/Keyboard Steering & Ring Loop Guard
 * ================================================================ */
static void setup_harmony_ensemble(uint8_t prog, uint8_t rate_mod2, uint8_t v2_role, uint8_t v3_role)
{
    init_all_units();
    /* V0 (ID 1): Conductor (TX Harmony + Soft Thru) */
    select_unit(0);
    fw_scale    = 1u; /* Major */
    fw_tonic    = 0u; /* C */
    fw_ls_rx    = LS_RX_HARM_TRIAD; /* V0 also plays progression Root! */
    fw_ls_tx    = LS_TX_HARMONY | LS_TX_SOFT_THRU;
    fw_ls_prog  = prog;
    fw_ls_flags = 1u; /* explicit prog */
    fw_ls_mod1  = 0u; /* Root */
    fw_ls_mod2  = rate_mod2;

    /* V1 (ID 2): Triad Voice A (e.g. 3rd) + Soft Thru */
    select_unit(1);
    fw_scale   = 2u; /* deliberately different scale -> must sync to V0! */
    fw_tonic   = 7u;
    fw_ls_rx   = LS_RX_HARM_TRIAD;
    fw_ls_tx   = LS_TX_SOFT_THRU;
    fw_ls_mod1 = (uint8_t)(v2_role << 5);
    fw_ls_mod2 = 40u; /* Chord Lock */

    /* V2 (ID 3): Triad Voice B (e.g. 5th or 7th) + Soft Thru */
    select_unit(2);
    fw_ls_rx   = LS_RX_HARM_TRIAD;
    fw_ls_tx   = LS_TX_SOFT_THRU;
    fw_ls_mod1 = (uint8_t)(v3_role << 5);
    fw_ls_mod2 = 128u; /* Rhythmic Voicing */

    /* V3 (ID 4): Bass (-2 oct) + Soft Thru */
    select_unit(3);
    fw_ls_rx   = LS_RX_HARM_BASS;
    fw_ls_tx   = LS_TX_SOFT_THRU;
    fw_ls_mod1 = 0u;  /* Root -2 oct */
    fw_ls_mod2 = 40u; /* Chord Lock */
}

static void assert_chord_notes(int exp_r, int exp_3, int exp_5, int exp_b)
{
    assert(units[0].last_midi_pitch == exp_r);
    assert(units[1].last_midi_pitch == exp_3);
    assert(units[2].last_midi_pitch == exp_5);
    assert(units[3].last_midi_pitch == exp_b);
    /* Verify fw_scale synced to V0 (Major=1) and NEVER corrupted to 0! */
    for (int i = 0; i < 4; i++) {
        assert(units[i].cur_pat_buf[0x3Cu] == 1u);
        assert(units[i].cur_pat_buf[0x3Du] == 0u);
    }
}

static void test_harmony_16_progressions(void)
{
    /* Verify Prog #8: iiø7 - V7alt - i6 - V7alt (Smoky Minor ii-V-i) at 16-step rate */
    setup_harmony_ensemble(7u, 64u /* 16 steps */, 1u /* 3rd */, 2u /* 5th */);
    int p8[4][4] = {
        { 62, 65, 68, 38 }, /* Dm7b5: D4, F4, Ab4, D2 */
        { 67, 71, 75, 43 }, /* G7alt: G4, B4, D#5, G2 */
        { 60, 63, 67, 36 }, /* Cm6:   C4, Eb4, G4, C2 */
        { 67, 71, 75, 43 }, /* G7alt: G4, B4, D#5, G2 */
    };
    for (int step = 0; step < 64; step++) {
        tick_step(0, step);
        pump_ring();
        tick_step(1, step);
        tick_step(2, step);
        tick_step(3, step);
        if ((step & 15) == 0) {
            int ch = step / 16;
            assert_chord_notes(p8[ch][0], p8[ch][1], p8[ch][2], p8[ch][3]);
        }
    }

    /* Verify Prog #8 7th/6th voice (role 3): C5 (72), F5 (77), A4 (69), F5 (77)! */
    setup_harmony_ensemble(7u, 64u, 1u /* 3rd */, 3u /* 7th/6th */);
    int p8_7th[4] = { 72, 77, 69, 77 };
    for (int step = 0; step < 64; step++) {
        tick_step(0, step); pump_ring();
        tick_step(2, step);
        if ((step & 15) == 0) assert(units[2].last_midi_pitch == p8_7th[step / 16]);
    }

    /* Verify Prog #12: Imaj7 - #Idim7 - ii7 - V7 (Diminished Walk-Up) with 7th voice! */
    setup_harmony_ensemble(11u, 64u, 1u /* 3rd */, 3u /* 7th */);
    int p12[4][4] = {
        { 60, 64, 71, 36 }, /* Cmaj7:  C4, E4, B4, C2 */
        { 61, 64, 70, 37 }, /* C#dim7: C#4, E4, Bb4, C#2 */
        { 62, 65, 72, 38 }, /* Dm7:    D4, F4, C5, D2 */
        { 67, 71, 77, 43 }, /* G7:     G4, B4, F5, G2 */
    };
    for (int step = 0; step < 64; step++) {
        tick_step(0, step); pump_ring();
        tick_step(1, step); tick_step(2, step); tick_step(3, step);
        if ((step & 15) == 0) {
            int ch = step / 16;
            assert_chord_notes(p12[ch][0], p12[ch][1], p12[ch][2], p12[ch][3]);
        }
    }

    /* Verify Prog #13: i7 - IV7 - bVIImaj7 - Imaj7 (Neo-Soul Backdoor) */
    setup_harmony_ensemble(12u, 64u, 1u /* 3rd */, 3u /* 7th */);
    int p13[4][4] = {
        { 60, 63, 70, 36 }, /* Cm7:     C4, Eb4, Bb4, C2 */
        { 65, 69, 75, 41 }, /* F7:      F4, A4,  Eb5, F2 */
        { 70, 74, 81, 46 }, /* Bbmaj7:  Bb4, D5, A5,  Bb2 */
        { 60, 64, 71, 36 }, /* Cmaj7:   C4, E4,  B4,  C2 */
    };
    for (int step = 0; step < 64; step++) {
        tick_step(0, step); pump_ring();
        tick_step(1, step); tick_step(2, step); tick_step(3, step);
        if ((step & 15) == 0) {
            int ch = step / 16;
            assert_chord_notes(p13[ch][0], p13[ch][1], p13[ch][2], p13[ch][3]);
        }
    }

    /* Verify Slow Rates: 32, 64, and 128 steps on Prog #1 (I7-IV7-I7-V7) */
    const uint8_t rate_m2[4] = { 64u, 128u, 192u, 240u };
    const int     rate_st[4] = { 16,  32,   64,   128 };
    for (int r = 0; r < 4; r++) {
        setup_harmony_ensemble(0u /* Quick-Change Blues */, rate_m2[r], 1u, 2u);
        for (int step = 0; step < rate_st[r] + 2; step++) {
            tick_step(0, step); pump_ring();
            tick_step(3, step);
            if (step == 0)                 assert(units[3].last_midi_pitch == 36); /* C2 (I7) */
            if (step == rate_st[r] - 1)    assert(units[3].last_midi_pitch == 36); /* still I7! */
            if (step == rate_st[r])        assert(units[3].last_midi_pitch == 41); /* F2 (IV7)! */
        }
    }

    /* Verify Prog #15: Circle of 5ths (8 diatonic chords in C Major: C, F, B°, Em, Am, Dm, G, C) */
    setup_harmony_ensemble(14u, 64u /* 16 steps */, 1u /* diat 3rd */, 2u /* diat 5th */);
    int c5_roots[8] = { 60, 65, 71, 64, 69, 62, 67, 60 };
    int c5_3rds[8]  = { 64, 69, 74, 67, 72, 65, 71, 64 };
    int c5_5ths[8]  = { 67, 72, 77, 71, 76, 69, 74, 67 };
    for (int step = 0; step < 128; step++) {
        tick_step(0, step); pump_ring();
        tick_step(1, step); tick_step(2, step);
        if ((step & 15) == 0) {
            int ch = step / 16;
            assert(units[0].last_midi_pitch == c5_roots[ch]);
            assert(units[1].last_midi_pitch == c5_3rds[ch]);
            assert(units[2].last_midi_pitch == c5_5ths[ch]);
        }
    }

    /* Verify Prog #16: Live Note-Driven via Touch Keyboard AND incoming MIDI Note */
    setup_harmony_ensemble(15u, 0u /* Manual/Note */, 1u, 2u);
    select_unit(0);
    ls_kbd_note_on(0, 3 + 4, 0x11u); /* Play G (degree 4 in C Major) on V0 touch strip */
    pump_ring();
    tick_step(1, 0); tick_step(2, 0); tick_step(3, 0);
    assert(units[1].last_midi_pitch == 71); /* B4 (3rd of G) */
    assert(units[2].last_midi_pitch == 74); /* D5 (5th of G) */
    assert(units[3].last_midi_pitch == 43); /* G2 (Bass) */

    /* Incoming MIDI Note to V0 in Prog #16 steers chord to A (MIDI 69 = deg 5) */
    select_unit(0);
    ls_midi_rx_note_on(0, 69, 100u);
    pump_ring();
    tick_step(1, 4); tick_step(2, 4); tick_step(3, 4);
    assert(units[1].last_midi_pitch == 72); /* C5 (minor 3rd of Am!) */
    assert(units[2].last_midi_pitch == 76); /* E5 (5th of Am!) */
    assert(units[3].last_midi_pitch == 45); /* A2 (Bass) */

    /* Verify ALL 14 fixed progressions have valid chord data & exact voices */
    for (uint8_t p = 0; p < 14u; p++) {
        setup_harmony_ensemble(p, 64u, 1u, 2u);
        for (int ch = 0; ch < 4; ch++) {
            tick_step(0, ch * 16); pump_ring();
            tick_step(1, ch * 16); tick_step(2, ch * 16); tick_step(3, ch * 16);
            assert(units[0].last_midi_pitch >= 48 && units[0].last_midi_pitch <= 84);
            assert(units[1].last_midi_pitch > units[0].last_midi_pitch);
            assert(units[2].last_midi_pitch > units[1].last_midi_pitch);
            assert(units[3].last_midi_pitch < units[0].last_midi_pitch);
        }
    }

    /* Ring MIDI Clock 0xF8 guard: Conductor on internal clock ignores looped 0xF8 */
    select_unit(0);
    V->clk_state = 0u;
    V->clk_rx_seen = 0;
    rx_push(0, 0xF8u);
    assert(ls_midi_rx_pop() == 0xFFu);

    printf("  [OK] Test 2: All 16 progressions (Blues/Jazz/Modal/Neo-Soul/C5/Live), 16/32/64/128 rates, 4-Volca ring\n");
}

/* ================================================================
 * TEST 3: 4-Volca Ring Pattern Relay (Compact ~59-Byte SysEx)
 * ================================================================ */
static void test_pattern_relay_ring(void)
{
    init_all_units();

    /* Configure all 4 Volcas as a Pattern Relay Ring (V0 -> V1 -> V2 -> V3 -> V0) */
    for (int i = 0; i < 4; i++) {
        select_unit(i);
        fw_ls_rx     = LS_RX_PAT_RELAY;
        fw_ls_tx     = LS_TX_PAT_RELAY | LS_TX_SOFT_THRU | LS_TX_BAR_QUANT;
        fw_ls_target = 0u;    /* Next Neighbor (0x7E) */
        fw_ls_mod1   = 0u;    /* 0% mutation first: test bit-exact round-trip */
        fw_ls_mod2   = 64u;   /* Relay every 16 steps */
        fw_ls_depth  = 0u;
        fw_cs_mode   = 0u;
    }

    /* Give V0 a distinctive pattern with step conditions, ties, scale, tonic, mode */
    select_unit(0);
    for (int s = 0; s < 16; s++) {
        fw_pat_notes[s] = (uint8_t)(0x80u | ((uint32_t)(3 + (s & 3)) << 4) | (uint32_t)(3 + (s % 7)));
        fw_step_cond[s] = (uint8_t)(s * 5);
    }
    fw_active_steps = 0x55AAu;
    fw_ties_fwd     = 0x00F0u;
    fw_ties_rev     = 0x0F00u;
    fw_scale        = 5u; /* Dorian */
    fw_tonic        = 2u; /* D */
    fw_cs_mode      = 3u; /* Brownian */
    fw_cs_mod1      = 77u;
    fw_cs_mod2      = 144u;
    fw_cs_flags     = 1u;

    /* Run 16 steps on V0 -> triggers auto Pattern Relay to V1 (Next Neighbor) */
    for (int st = 0; st < 16; st++) {
        tick_step(0, st);
        tick_step(1, st);
        pump_ring();
    }
    /* V1 should have it STAGED (bar-quantized) and NOT yet applied before bar edge! */
    select_unit(1);
    assert(ls.rx_pat_pending == 1u);
    assert(fw_scale != 5u);

    /* Next bar downbeat (step 16 -> step 0) applies cleanly WITHOUT stopping playback! */
    tick_step(1, 16);
    assert(ls.rx_pat_pending == 0u);
    assert(fw_playing == 1u);
    assert(fw_scale == 5u && fw_tonic == 2u);
    assert(fw_active_steps == 0x55AAu && fw_ties_fwd == 0x00F0u && fw_ties_rev == 0x0F00u);
    assert(fw_cs_mode == 3u && fw_cs_mod1 == 77u && fw_cs_mod2 == 144u);
    for (int s = 0; s < 16; s++) {
        assert(fw_pat_notes[s] == units[0].cur_pat_buf[0x18u + s]);
        assert(fw_step_cond[s] == units[0].cur_pat_buf[0x2E0u + s]);
    }
    /* Receiver's own Link settings MUST remain untouched! */
    assert(fw_ls_rx == LS_RX_PAT_RELAY);
    assert(fw_ls_tx == (LS_TX_PAT_RELAY | LS_TX_SOFT_THRU | LS_TX_BAR_QUANT));
    /* V2 must NOT have received it yet (dst = Next Neighbor is never forwarded!) */
    assert(units[2].cur_pat_buf[0x3Cu] != 5u);

    /* Now enable arrival mutation (Mod 1 = 200) on V2 and relay V1 -> V2! */
    select_unit(2);
    fw_ls_mod1 = 200u;
    fw_ls_tx  &= (uint8_t)~LS_TX_BAR_QUANT; /* instant apply on V2 */
    for (int st = 0; st < 16; st++) {
        tick_step(1, 16 + st);
        pump_ring();
    }
    int diffs = 0;
    for (int s = 0; s < 16; s++) {
        if (units[2].cur_pat_buf[0x18u + s] != units[1].cur_pat_buf[0x18u + s]) diffs++;
    }
    assert(diffs > 0); /* Pattern genuinely mutated on arrival! */

    /* Targeted Direct Beam: V0 beams directly to Device ID 3 (V2), skipping V1 via Soft Thru! */
    init_all_units();
    for (int i = 0; i < 4; i++) {
        select_unit(i);
        fw_ls_rx = LS_RX_PAT_RELAY;
        fw_ls_tx = LS_TX_SOFT_THRU; /* instant apply */
    }
    select_unit(0);
    fw_tonic = 9u; /* A */
    fw_pat_notes[0] = (uint8_t)(0x80u | (5u << 4) | 6u);
    ls_midi_rx_cc(0, 109u, 3u); /* CC 109 val=3 -> push directly to Device ID 3 (V2)! */
    pump_ring();
    assert(units[1].cur_pat_buf[0x3Du] == 0u);  /* V1 untouched (forwarded silently) */
    assert(units[2].cur_pat_buf[0x3Du] == 9u);  /* V2 received it! */
    assert(units[2].cur_pat_buf[0x18u] == units[0].cur_pat_buf[0x18u]);
    assert(units[3].cur_pat_buf[0x3Du] == 0u);  /* V3 untouched (V2 consumed dst==me) */

    printf("  [OK] Test 3: 4-Volca Ring Pattern Relay (59B SysEx lossless, bar-quantized, mutation, targeted beam)\n");
}

/* ================================================================
 * TEST 4: CCs 102-109, Cross-Mod, Step Poke, Note/Turing Inject,
 *         Hocket, Pattern Sync, Stock SysEx + Interleaved 0xF8
 * ================================================================ */
static void test_ccs_and_influence_modes(void)
{
    init_all_units();

    /* Custom CCs 102..108 & stock CC 40 pass-through */
    select_unit(0);
    fw_ls_tx = LS_TX_HARMONY;
    ls_midi_rx_cc(0, 40u, 64u);
    assert(V->stock_cc_calls == 1); /* stock CC 40 passed straight through */

    ls_midi_rx_cc(0, 102u, 11u);    /* Select Prog #12 (Diminished Walk-Up) */
    assert(fw_ls_prog == 11u && ls.harm_idx == 0u);
    ls_midi_rx_cc(0, 104u, 127u);   /* Step progression +1 -> #Idim7! */
    assert(ls.harm_idx == 1u && ls.harm_root == 1u && ls.harm_qual == LS_Q_DIM7);
    ls_midi_rx_cc(0, 104u, 0u);     /* Reset progression -> Imaj7 */
    assert(ls.harm_idx == 0u);
    ls_midi_rx_cc(0, 105u, 5u);     /* Scale -> Dorian */
    ls_midi_rx_cc(0, 106u, 7u);     /* Tonic -> G */
    assert(fw_scale == 5u && fw_tonic == 7u);

    /* Cross-Mod (RX 5) via TX Pitch->Mod Telemetry (Step 12) */
    init_all_units();
    select_unit(0);
    fw_ls_tx = LS_TX_TELEM;
    fw_ls_target = 0u;
    select_unit(1);
    fw_ls_rx   = LS_RX_CROSS_MOD;
    fw_ls_mod1 = 255u;
    fw_cs_mod1 = 10u;
    tick_step(0, 0);
    pump_ring();
    select_unit(1);
    assert(ls.xmod_active == 1u);
    assert(ls_eff_mod1(10u) != 10u);

    /* Hocket (TX Step 13 -> RX Step 8) */
    init_all_units();
    select_unit(0);
    fw_ls_tx = LS_TX_HOCKET;
    fw_step_cond[0] = 1u; /* 0% prob -> forces step drop! */
    select_unit(1);
    fw_ls_rx = LS_RX_HOCKET;
    memset(fw_pat_notes, 0, 16); /* V1 empty pattern */
    tick_step(0, 0);
    pump_ring();
    select_unit(1);
    assert(ls.hocket_pend == 1u);
    tick_step(1, 0);
    assert(V->note_count == 1); /* V1 answered V0's dropped step! */

    /* Step Poke (RX 6) & Note/Turing Inject (RX 7) */
    init_all_units();
    select_unit(1);
    fw_ls_rx   = LS_RX_STEP_POKE;
    fw_ls_mod1 = 100u; /* flip bounce dir */
    ls_midi_rx_note_on(1, 64, 100u);
    int d = 0;
    assert(ls_consume_poke_step(&d) == 1 && fw_bounce_dir == 1u);

    fw_ls_rx = LS_RX_NOTE_INJECT;
    fw_cur_step = 3u;
    fw_pat_notes[3] = 0u;
    ls_midi_rx_note_on(1, 67, 100u); /* G4 in C Major */
    assert((fw_pat_notes[3] & 0x80u) != 0u && cs.turing_init == 1u);

    /* Pattern Sync (TX Step 14) */
    init_all_units();
    select_unit(0);
    fw_ls_tx = LS_TX_PAT_SYNC;
    cs_ms_tick(); /* init watcher */
    fw_cur_pat = 5u;
    select_unit(1);
    fw_ls_rx = LS_RX_HARM_TRIAD;
    V->playing = 1u;
    select_unit(0);
    cs_ms_tick(); /* detects pattern change -> broadcasts! */
    pump_ring();
    assert(units[1].pending_pat == 5u);

    /* Stock Korg SysEx (F0 42 ...) passes through untouched, and 0xF8 interleaved
     * inside custom SysEx F0 7D 56 ... F7 is preserved without corrupting packet! */
    init_all_units();
    select_unit(1);
    fw_ls_rx = LS_RX_HARM_TRIAD;
    rx_push(1, 0xF0u); rx_push(1, 0x42u); rx_push(1, 0x31u); rx_push(1, 0xF7u);
    assert(ls_midi_rx_pop() == 0xF0u);
    assert(ls_midi_rx_pop() == 0x42u);
    assert(ls_midi_rx_pop() == 0x31u);
    assert(ls_midi_rx_pop() == 0xF7u);

    /* Custom Harmony SysEx with 0xF8 clock right in the middle! */
    uint8_t pkt[] = { 0xF0, 0x7D, 0x56, LS_CMD_HARMONY, 0, LS_DST_ALL, 4,
                      0xF8, /* realtime clock inside SysEx! */
                      2, 4, 7, LS_Q_ALT7, 7, 1, 0xF7 };
    for (size_t i = 0; i < sizeof(pkt); i++) rx_push(1, pkt[i]);
    int saw_f8 = 0;
    uint32_t b;
    while ((b = ls_midi_rx_pop()) != 0xFFu) {
        if (b == 0xF8u) saw_f8++;
    }
    assert(saw_f8 == 1);
    assert(ls.harm_valid == 1u && ls.harm_root == 7u && ls.harm_qual == LS_Q_ALT7);
    assert(fw_scale == 2u && fw_tonic == 4u);

    printf("  [OK] Test 4: CC 102-109, Cross-Mod, Hocket, Poke, Inject, Pattern Sync, stock SysEx + 0xF8\n");
}

/* Power-on MIDI options: clock-out gate, MIDI Thru, CC 110..114 */
static void test_midi_options(void)
{
    select_unit(0);
    V->tx_head = V->tx_tail = 0u;
    ls_tx_rt(0xF8u);
    assert(V->tx_head == 1u); /* default: clock out enabled */
    V->tx_head = V->tx_tail = 0u;
    fw_opts = 0x0100u;
    ls_tx_rt(0xF8u);
    ls_tx_rt(0xFAu);
    assert(V->tx_head == 0u); /* clock out disabled */

    /* Thru off: nothing forwarded */
    fw_opts = 0u;
    static const uint8_t msg[] = { 0x90, 0x3C, 0x7F, 0x3D, 0x7F, 0xC0, 0x05, 0xF0, 0x7D, 0x01, 0xF7, 0xF8, 0xB0, 0x07, 0x40 };
    for (unsigned i = 0; i < sizeof msg; i++) rx_push(0, msg[i]);
    while (ls_midi_rx_pop() != 0xFFu) {}
    assert(V->tx_head == 0u);

    /* Thru on, clock out on: channel msgs (incl. running status) forwarded, SysEx + clock not */
    fw_opts = 0x0200u;
    for (unsigned i = 0; i < sizeof msg; i++) rx_push(0, msg[i]);
    while (ls_midi_rx_pop() != 0xFFu) {}
    static const uint8_t exp1[] = { 0x90, 0x3C, 0x7F, 0x90, 0x3D, 0x7F, 0xC0, 0x05, 0xB0, 0x07, 0x40 };
    assert(V->tx_head == sizeof exp1 && memcmp(V->tx_q, exp1, sizeof exp1) == 0);

    /* Thru on + clock out off: realtime clock is echoed too */
    V->tx_head = V->tx_tail = 0u;
    fw_opts = 0x0300u;
    rx_push(0, 0xF8u);
    while (ls_midi_rx_pop() != 0xFFu) {}
    assert(V->tx_head == 1u && V->tx_q[0] == 0xF8u);
    fw_opts = 0u;

    /* CC 110..114 */
    uint8_t ch = V->midi_ch;
    ls_midi_rx_cc(ch, 110u, 64u);
    ls_midi_rx_cc(ch, 111u, 100u);
    assert(fw_cs_mod1 == 128u && fw_cs_mod2 == 200u);
    fw_rvb_flags = 0u;
    ls_midi_rx_cc(ch, 112u, 90u);
    assert(fw_rvb_decay == 180u && (fw_rvb_flags & 1u));
    ls_midi_rx_cc(ch, 113u, 1u);
    assert(fw_rvb_drive == 0u && (fw_rvb_flags & 2u));
    ls_midi_rx_cc(ch, 113u, 60u);
    assert(fw_rvb_drive == 120u);
    ls_midi_rx_cc(ch, 115u, 16u); /* CV Target 1 (Preset Scan) */
    assert((fw_rvb_flags >> 4) == 1u);
    ls_midi_rx_cc(ch, 114u, 127u); /* Preset 16 preserves CV target */
    assert(fw_rvb_preset == 15u && (fw_rvb_flags & 0x0Fu) == 0u && (fw_rvb_flags >> 4) == 1u);
    ls_midi_rx_cc(ch, 115u, 127u); /* CV Target 7 (Mod Depth) */
    assert((fw_rvb_flags >> 4) == 7u);
    ls_midi_rx_cc(ch, 110u, 10u);
    assert(fw_cs_mod1 == 20u);
    ls_midi_rx_cc((ch + 1) & 15, 110u, 99u); /* other channel ignored */
    assert(fw_cs_mod1 == 20u);
}

int main(void)
{
    test_midi_options();
    test_mode4_ui();
    test_harmony_16_progressions();
    test_pattern_relay_ring();
    test_ccs_and_influence_modes();
    printf("test_link_swarm: ALL PASSED (4-Volca ring, 16 progressions, 59B SysEx relay, Mode 4 UI)\n");
    return 0;
}
