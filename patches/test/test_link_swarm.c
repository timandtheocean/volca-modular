/* Host-side 4-Volca ring & ensemble simulation of custom_seq.c + link_swarm.c.
 *
 * Runs the EXACT production C code across 4 independent virtual Volca Modular
 * instances (Device IDs 1..4) wired in a closed MIDI ring:
 *     V0 (ID 1) -> V1 (ID 2) -> V2 (ID 3) -> V3 (ID 4) -> V0 (ID 1)
 *
 * Tests:
 *  1. Global Swarm Persistence (SVDHEAD GLOB +0x3D10 save/reboot/load),
 *     [FUNC]+[MEMORY]+[PLAY] non-destructive Master ON/OFF toggle from ANY mode,
 *     Swarm surviving pattern switches & chains, always-on synth CC 40-49 block
 *     when Swarm ON, [FUNC]+[MEMORY]+[REC] 3-step cycle, Split Strip, 3-knob Catch.
 *  2. All 16 upgraded Factory Progressions (Ambient/West Coast, Cinematic/Neo-Soul,
 *     Scale-Adaptive Diatonic, Live Note) across 4 Volcas, smooth voice-leading,
 *     grounded bass folding, strict active-scale adherence across 6 scales, slow
 *     rates (16/32/64/128), and ring clock guard.
 *  3. 4-Volca Ring Pattern Relay (~59-byte compact SysEx) with bar-quantized swap,
 *     arrival mutation, and targeted direct beam.
 *  4. Custom CCs 102..116, Cross-Mod, Step Poke, Note/Turing Inject, Hocket,
 *     Pattern Sync, stock Korg SysEx + interleaved 0xF8, MIDI options/Thru.
 *  5. Hybrid On-Device Chord Progression Editor (Step View + scale-locked Note
 *     Builder + Knob Builder), per-step TIME chord lengths (4..128 steps),
 *     Live 4-Volca Audition (LS_TRIG_AUDITION across all Follow Styles),
 *     FUNC+14 / CC 116 4-Voice Polyphonic MIDI Out (zero stuck notes, mono
 *     seq_midi_out suppression), FUNC+15 Clear, FUNC+16 Factory Reset, and
 *     FUNC+MEMORY (WRITE) save/copy to any slot 1-16.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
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
    uint8_t  midi_ch;
    uint8_t  pat_slots[16 * FW_PAT_SIZE];
    uint8_t  cur_pat_buf[FW_PAT_SIZE];
    uint8_t  flash_sector[0x4000]; /* simulated 16 KiB SVDHEAD flash sector */
    uint8_t  glob_valid;
    uint8_t  glob_sector;
    uint8_t  glob_dirty;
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
    uint8_t  led_func_l0, led_func_l2;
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
    int      next_save_pat_calls;
    int      clk_rx_seen;

    /* Poly / MIDI Out Note-On / Note-Off tracker */
    uint8_t  midi_note_held[128];
    int      midi_note_on_cnt;
    int      midi_note_off_cnt;
    int      seq_midi_out_cnt;
    uint8_t  last_poly_on[16];
    int      last_poly_on_n;

    /* UART MIDI TX & RX FIFOs */
    uint8_t  tx_q[MIDI_Q_SZ];
    uint32_t tx_head, tx_tail;
    uint8_t  rx_q[MIDI_Q_SZ];
    uint32_t rx_head, rx_tail;

    /* PRNG */
    uint32_t rng;

    /* Snapshots of custom_seq.c `cs` and link_swarm.c `ls` structs */
    uint8_t  cs_blob[512];
    uint8_t  ls_blob[1200];
} Volca;

static Volca units[4];
static Volca *V = &units[0];
static int    cur_unit = 0;

/* Map fw_* macros directly onto active Volca *V */
#define fw_pat_slots      (V->pat_slots)
#define fw_cur_pat_buf    (V->cur_pat_buf)
#define fw_glob_valid     (V->glob_valid)
#define fw_glob_sector    (V->glob_sector)
#define fw_glob_dirty     (V->glob_dirty)
#define LS_FLASH_SECTOR_PTR() (V->flash_sector)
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

#define FW_U32(addr) (*(uint32_t *)(V->cur_pat_buf + ((addr) - 0x2000e0c4u)))

void cs_view_led_update(uint32_t view);
void cs_seq_note_on(int oct, int key, int send_midi, uint32_t r3);
void cs_on_close_modals(void);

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
    if (led == 0x27u) {
        if (layer == 0) V->led_func_l0 = (uint8_t)(on ? 1 : 0);
        if (layer == 2) V->led_func_l2 = (uint8_t)(on ? 1 : 0);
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
static void fw_glob_load(void) {}
static void fw_glob_save_prep(void *buf) { memcpy(buf, V->flash_sector, sizeof(V->flash_sector)); }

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
static void fw_mem_btn(int press, int cancel)
{
    if (press) {
        V->btn_held |= FW_BTN_MEM;
        V->hw_btns  |= FW_BTN_MEM;
        fw_led_set(0, 0x26u, 1);
        if (V->btn_held & FW_BTN_FUNC) cs_on_close_modals();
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
static void fw_midi_note_on(uint32_t note)
{
    uint8_t n = (uint8_t)(note & 0x7Fu);
    V->midi_note_held[n]++;
    V->midi_note_on_cnt++;
    if (V->last_poly_on_n < 16) V->last_poly_on[V->last_poly_on_n++] = n;
}
static void fw_midi_note_off(uint32_t note)
{
    uint8_t n = (uint8_t)(note & 0x7Fu);
    assert(V->midi_note_held[n] > 0u);
    V->midi_note_held[n]--;
    V->midi_note_off_cnt++;
}

static void fw_midi_rx_cc(int ch, uint32_t cc, uint32_t val) { (void)ch; (void)cc; (void)val; V->stock_cc_calls++; }
static void fw_midi_rx_note_on(int ch, int note, uint32_t vel) { (void)ch; (void)note; (void)vel; V->stock_note_on_calls++; }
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
    if (send_midi) {
        V->last_midi_note = (uint8_t)(midi & 0x7Fu);
        V->seq_midi_out_cnt++;
    }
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
uint32_t cs_next_func_play(void) { return 0u; }
uint32_t cs_next_func_rec(void) { return 0u; }
void cs_next_save_pat(uint32_t pat) { (void)pat; V->next_save_pat_calls++; }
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
        units[i].midi_ch        = (uint8_t)i;
        units[i].pending_pat    = 0xFFu;
        units[i].last_midi_note = 0xFFu;
        units[i].step_len       = 72u;
        units[i].midi_rx_clk    = 1u;
        units[i].midi_rx_note   = 1u;
        units[i].midi_tx_enable = 1u;
        units[i].rng            = 0x12345678u + (uint32_t)i * 0x9E3779B9u;
        units[i].param_live[FW_PARAM_TIME]  = 350u;
        units[i].param_live[FW_PARAM_LPG1]  = 400u;
        units[i].param_live[FW_PARAM_LPG2]  = 500u;
        units[i].param_live[FW_PARAM_SPACE] = 300u;
        /* Default pattern: 4-on-the-floor C4 notes on steps 0,4,8,12 in Major scale */
        units[i].cur_pat_buf[0x3Cu] = 1u; /* Major */
        units[i].cur_pat_buf[0x3Du] = 0u; /* C */
        for (int s = 0; s < 16; s += 4)
            units[i].cur_pat_buf[0x18u + s] = (uint8_t)(0x80u | (4u << 4) | 3u);
        for (int p = 0; p < 16; p++)
            memcpy(units[i].pat_slots + p * FW_PAT_SIZE, units[i].cur_pat_buf, FW_PAT_SIZE);
    }
    cur_unit = 0;
    V = &units[0];
    for (int i = 0; i < 4; i++) {
        select_unit(i);
        ls_glob_load(); /* fresh boot defaults */
    }
    select_unit(0);
}

static void rx_push(int idx, uint8_t b)
{
    Volca *dst = &units[idx];
    uint32_t nxt = (dst->rx_head + 1u) % MIDI_Q_SZ;
    assert(nxt != dst->rx_tail);
    dst->rx_q[dst->rx_head] = b;
    dst->rx_head = nxt;
}

static int pump_ring(void)
{
    int total_bytes = 0;
    for (int round = 0; round < 12; round++) {
        int moved = 0;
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
        for (int i = 0; i < 4; i++) {
            select_unit(i);
            uint32_t b;
            while ((b = ls_midi_rx_pop()) != 0xFFu) {
                if (b == 0xF8u) V->clk_rx_seen++;
                else if (b < 0xF0u) V->stock_syx_bytes++;
            }
        }
        if (!moved) break;
        assert(round < 10);
    }
    return total_bytes;
}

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

static int midi_in_scale(int midi, uint8_t sc, uint8_t tonic)
{
    if (sc == 0u || sc == 13u) return 1;
    int rel = ((midi - 60 - (int)tonic) % 12 + 12) % 12;
    uint8_t sl = fw_scale_lens[sc];
    uint8_t off = fw_scale_offs[sc];
    for (uint8_t i = 0; i < sl; i++)
        if (fw_scale_notes[off + i] == rel) return 1;
    return 0;
}

static int count_held_midi_notes(void)
{
    int sum = 0;
    for (int i = 0; i < 128; i++) sum += V->midi_note_held[i];
    return sum;
}

/* Exact stock button combo helpers */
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
    if (!(V->btn_held & FW_BTN_FUNC)) return;
    V->btn_held &= (uint8_t)~FW_BTN_FUNC;
    fw_view_pop(0x13);
}

static uint32_t sim_func_rec_press(void)
{
    V->hw_btns |= FW_BTN_REC;
    cs_on_close_modals();
    fw_mem_btn(0, 1);
    uint32_t r = cs_on_func_rec();
    V->hw_btns &= (uint8_t)~FW_BTN_REC;
    return r;
}

static uint32_t sim_func_play_press(void)
{
    V->hw_btns |= FW_BTN_PLAY;
    uint32_t r = cs_on_func_play(); /* 0x08011042 runs BEFORE close_modals! */
    V->hw_btns &= (uint8_t)~FW_BTN_PLAY;
    return r;
}

static void sim_combo_func_mem_rec(void)
{
    sim_func_press();
    fw_mem_btn(1, 0);
    assert(sim_func_rec_press() == 1u);
    fw_mem_btn(0, 0);
    sim_func_release();
}

static void sim_combo_mem_func_rec(void)
{
    fw_mem_btn(1, 0);
    sim_func_press();
    assert(sim_func_rec_press() == 1u);
    sim_func_release();
    fw_mem_btn(0, 0);
}

static void sim_combo_func_mem_play(void)
{
    sim_func_press();
    fw_mem_btn(1, 0);
    assert(sim_func_play_press() == 1u);
    fw_mem_btn(0, 0);
    sim_func_release();
}

static void sim_combo_mem_func_play(void)
{
    fw_mem_btn(1, 0);
    sim_func_press();
    assert(sim_func_play_press() == 1u);
    sim_func_release();
    fw_mem_btn(0, 0);
}

/* ================================================================
 * TEST 1: Global Swarm Persistence, Master ON/OFF Toggle,
 *         Pattern-Switch Survival, Always-On Synth CC 40-49 Block,
 *         Swarm Setup & Chord Editor 3-Step Cycle
 * ================================================================ */
static void test_global_swarm_and_ui(void)
{
    init_all_units();
    select_unit(0);
    assert(ls_always_true() == 1u);
    assert(ls_is_enabled() == 0);

    /* [MEMORY]+[REC] cycles Normal -> Step Edit -> Mode Picker -> Normal */
    fw_mem_btn(1, 0); cs_toggle_rec(); fw_mem_btn(0, 0);
    assert(cs.ui_mode == CS_UI_STEP_EDIT);
    fw_mem_btn(1, 0); cs_toggle_rec(); fw_mem_btn(0, 0);
    assert(cs.ui_mode == CS_UI_MODE_PICK);
    fw_mem_btn(1, 0); cs_toggle_rec(); fw_mem_btn(0, 0);
    assert(cs.ui_mode == CS_UI_NORMAL && ls.ui_active == 0u);

    /* [FUNC]+[MEMORY]+[REC] cycles Normal -> Swarm Setup -> Chord Editor -> Normal */
    sim_combo_func_mem_rec();
    assert(cs.ui_mode == CS_UI_LINK && ls.ui_active == 1u);
    assert(V->led_rec_l0 == 0 && V->led_rec_l2 == 1);
    assert(V->led_mem_l0 == 1 && V->led_mem_l2 == 1);
    assert(V->led_func_l0 == 0); /* Swarm currently disabled */

    /* Configure Swarm RX/TX inside Swarm Setup -> auto-enables Swarm! */
    cs_on_step_tap(1u << 1);  /* step 2 -> RX_HARM_TRIAD */
    cs_on_step_tap(1u << 8);  /* step 9 -> TX_HARMONY */
    cs_on_step_tap(1u << 14); /* step 15 -> TX_SOFT_THRU */
    assert(ls_is_enabled() == 1 && V->led_func_l0 == 1);
    assert(ls_p.rx == LS_RX_HARM_TRIAD);
    assert(ls_p.tx == (LS_TX_HARMONY | LS_TX_SOFT_THRU));
    assert(V->glob_dirty == 1u);

    /* 2nd [FUNC]+[MEMORY]+[REC] cycles Swarm Setup -> Chord Editor! */
    sim_combo_func_mem_rec();
    assert(cs.ui_mode == CS_UI_CHORD_EDIT && ls.ce_active == 1u);
    assert(V->led_rec_l2 == 1 && V->led_func_l2 == 1 && V->led_mem_l2 == 0);

    /* 3rd [FUNC]+[MEMORY]+[REC] exits Chord Editor -> Normal! */
    sim_combo_func_mem_rec();
    assert(cs.ui_mode == CS_UI_NORMAL && ls.ui_active == 0u && ls.ce_active == 0u);
    assert(ls_is_enabled() == 1); /* Swarm stays ON in background! */

    /* Order B (MEM->FUNC->REC) enters Swarm Setup; clean FUNC tap exits cleanly! */
    sim_combo_mem_func_rec();
    assert(cs.ui_mode == CS_UI_LINK);
    sim_func_press(); sim_func_release();
    assert(cs.ui_mode == CS_UI_NORMAL && ls_is_enabled() == 1);

    /* Switching patterns (0 -> 1 -> 2 -> 3) NEVER loses Swarm config! */
    fw_load_pattern(1u);
    assert(ls_is_enabled() == 1 && ls_p.rx == LS_RX_HARM_TRIAD && ls_p.tx == (LS_TX_HARMONY | LS_TX_SOFT_THRU));
    fw_load_pattern(2u);
    assert(ls_is_enabled() == 1 && ls_p.rx == LS_RX_HARM_TRIAD);

    /* While Swarm is ON in Normal / Step Edit / Mode Picker:
     * incoming synth CCs (40..49) are ALWAYS IGNORED, while CCs 102..116 still work! */
    int cc_before = V->stock_cc_calls;
    ls_midi_rx_cc(0, 44u, 99u); /* synth CC 44 -> ignored! */
    ls_midi_rx_cc(0, 49u, 127u);
    assert(V->stock_cc_calls == cc_before);
    ls_midi_rx_cc(0, 102u, 5u); /* Progression CC 102 -> still works! */
    ls_midi_rx_cc(0, 110u, 30u); /* Mod 1 CC 110 -> still works! */
    assert(ls_p.prog == 5u && fw_cs_mod1 == 60u);

    /* [FUNC]+[MEMORY]+[PLAY] toggles Swarm OFF from Step Edit WITHOUT exiting Step Edit! */
    fw_mem_btn(1, 0); cs_toggle_rec(); fw_mem_btn(0, 0);
    assert(cs.ui_mode == CS_UI_STEP_EDIT);
    sim_combo_func_mem_play();
    assert(cs.ui_mode == CS_UI_STEP_EDIT); /* stayed in Step Edit! */
    assert(ls_is_enabled() == 0);
    /* Settings preserved intact while disabled! */
    assert(ls_p.rx == LS_RX_HARM_TRIAD && ls_p.tx == (LS_TX_HARMONY | LS_TX_SOFT_THRU) && ls_p.prog == 5u);
    /* Synth CC 44 resumes immediately when Swarm is OFF! */
    ls_midi_rx_cc(0, 44u, 88u);
    assert(V->stock_cc_calls == cc_before + 1);

    /* Order B (MEM->FUNC->PLAY) toggles Swarm back ON from Step Edit! */
    sim_combo_mem_func_play();
    assert(cs.ui_mode == CS_UI_STEP_EDIT && ls_is_enabled() == 1);
    for (int ms = 0; ms < 600; ms++) cs_ms_tick(); /* confirmation flash restores Step Edit LEDs */
    assert(V->led_rec_l2 == 1 && V->led_mem_l2 == 0);
    sim_func_press(); sim_func_release();
    assert(cs.ui_mode == CS_UI_NORMAL);

    /* All 3 knobs in Swarm Setup are Catch-protected + REC beam/push works */
    sim_combo_func_mem_rec();
    int before_knobs = V->next_knob_calls;
    cs_knob_set_param(FW_PARAM_LPG1,  900u, 1);
    cs_knob_set_param(FW_PARAM_LPG2,  700u, 1);
    cs_knob_set_param(FW_PARAM_SPACE, 800u, 1);
    assert(V->next_knob_calls == before_knobs);
    for (int ms = 0; ms < 905; ms++) cs_ms_tick();
    assert(V->led_mask[0] == ((uint16_t)ls_p.tx << 8));

    /* REC + step 3 beams directly to Device ID 3; plain REC tap pushes 59 B packet */
    V->tx_head = V->tx_tail = 0;
    V->hw_btns |= FW_BTN_REC; cs_toggle_rec();
    cs_on_step_tap(1u << 2);
    assert(V->tx_q[3] == LS_CMD_PATTERN && V->tx_q[5] == 2u);
    uint32_t sent_len = V->tx_head;
    V->hw_btns &= (uint8_t)~FW_BTN_REC; cs_ms_tick();
    assert(V->tx_head == sent_len);

    V->tx_head = V->tx_tail = 0;
    ls_p.target = 0u;
    V->hw_btns |= FW_BTN_REC; cs_toggle_rec();
    V->hw_btns &= (uint8_t)~FW_BTN_REC; cs_ms_tick();
    assert(V->tx_head == 59u && V->tx_q[5] == LS_DST_NEXT && V->tx_q[58] == 0xF7u);

    /* Flash persistence round-trip: save to SVDHEAD GLOB +0x3D10, wipe RAM, reload! */
    uint8_t tmp_sector[0x4000];
    ls_p.progs[3][0] = 0x0550u;
    ls_p.prog_lens[3][0] = 0x52u;
    ls_p.user_dirty_mask |= (1u << 3);
    ls_glob_save_prep(tmp_sector);
    memcpy(V->flash_sector, tmp_sector, sizeof(tmp_sector));
    V->glob_valid = 1u;
    memset(&ls, 0, sizeof(ls));
    assert(ls_p.enabled == 0u && ls_p.progs[3][0] == 0u);
    ls_glob_load();
    assert(ls_p.enabled == 1u && ls_p.rx == LS_RX_HARM_TRIAD);
    assert(ls_p.tx == (LS_TX_HARMONY | LS_TX_SOFT_THRU) && ls_p.prog == 5u);
    assert((ls_p.user_dirty_mask & (1u << 3)) && ls_p.progs[3][0] == 0x0550u && ls_p.prog_lens[3][0] == 0x52u);

    /* CLEAR ALL does not touch global Swarm config */
    cs_clear_all();
    assert(ls_p.enabled == 1u && ls_p.rx == LS_RX_HARM_TRIAD);

    printf("  [OK] Test 1: Global Swarm persistence, [FUNC]+[MEM]+[PLAY] toggle, pattern survival, CC 40-49 block, Mode 4 UI\n");
}

/* ================================================================
 * TEST 2: 16 Upgraded Progressions, Smooth Voice-Leading,
 *         Grounded Bass & Strict Active-Scale Adherence (6 Scales)
 * ================================================================ */
static void setup_harmony_ensemble(uint8_t scale, uint8_t prog, uint8_t rate_mod2, uint8_t v2_role, uint8_t v3_role)
{
    init_all_units();
    select_unit(0);
    fw_scale    = scale;
    fw_tonic    = 0u;
    ls_p.enabled = 1u;
    ls_p.rx     = LS_RX_HARM_TRIAD;
    ls_p.tx     = LS_TX_HARMONY | LS_TX_SOFT_THRU;
    ls_p.prog   = prog;
    ls_p.flags  = LS_FLAG_PROG_LOCK;
    ls_p.mod1   = 0u;
    ls_p.mod2   = rate_mod2;

    select_unit(1);
    fw_scale    = 2u; /* different scale -> must sync to V0! */
    fw_tonic    = 7u;
    ls_p.enabled = 1u;
    ls_p.rx     = LS_RX_HARM_TRIAD;
    ls_p.tx     = LS_TX_SOFT_THRU;
    ls_p.mod1   = (uint8_t)(v2_role << 5);
    ls_p.mod2   = 40u;

    select_unit(2);
    ls_p.enabled = 1u;
    ls_p.rx     = LS_RX_HARM_TRIAD;
    ls_p.tx     = LS_TX_SOFT_THRU;
    ls_p.mod1   = (uint8_t)(v3_role << 5);
    ls_p.mod2   = 128u;

    select_unit(3);
    ls_p.enabled = 1u;
    ls_p.rx     = LS_RX_HARM_BASS;
    ls_p.tx     = LS_TX_SOFT_THRU;
    ls_p.mod1   = 0u; /* Root -2 oct */
    ls_p.mod2   = 40u;
}

static void test_upgraded_progressions_and_scales(void)
{
    /* A. Chromatic mode (fw_scale=0): verify all 10 Ambient/West Coast + Cinematic/Neo-Soul
     *    progressions have smooth voice-leading (max leap <= 6 semitones on Triad voices)
     *    and grounded bass (all bass roots folded into [31..42] at -2 oct)! */
    for (uint8_t p = 0; p < 10u; p++) {
        setup_harmony_ensemble(0u /* Chromatic */, p, 64u /* 16 steps */, 1u, 3u);
        int len = ls_fact_len[p];
        int prev_v1 = -1, prev_v2 = -1;
        for (int ch = 0; ch < len; ch++) {
            for (int s = 0; s < 16; s++) {
                int step = ch * 16 + s;
                tick_step(0, step); pump_ring();
                tick_step(1, step); tick_step(2, step); tick_step(3, step);
            }
            int p1 = units[1].last_midi_pitch;
            int p2 = units[2].last_midi_pitch;
            int pb = units[3].last_midi_pitch;
            assert(pb >= 36 && pb <= 47); /* Non-clipping bass range C2..B2 at -2 oct (DAC floor = 36)! */
            if (prev_v1 >= 0) assert(abs(p1 - prev_v1) <= 6); /* Smooth voice-leading! */
            if (prev_v2 >= 0) assert(abs(p2 - prev_v2) <= 6);
            prev_v1 = p1; prev_v2 = p2;
        }
    }

    /* B. Verify 8-chord journeys (Slot 5 Dorian Tape Loop, Slot 9 Bittersweet Cinema,
     *    Slot 14 Diatonic Wave, Slot 15 Circle of 5ths) advance cleanly across all 8 chords */
    const uint8_t progs8[4] = { 4u, 8u, 13u, 14u };
    for (int i = 0; i < 4; i++) {
        setup_harmony_ensemble(0u, progs8[i], 64u, 1u, 2u);
        for (int ch = 0; ch < 8; ch++) {
            for (int s = 0; s < 16; s++) { tick_step(0, ch * 16 + s); pump_ring(); }
            select_unit(0);
            assert(ls.harm_idx == (uint8_t)ch);
        }
        tick_step(0, 128); pump_ring();
        select_unit(0);
        assert(ls.harm_idx == 0u); /* wrapped cleanly after 8 chords! */
    }

    /* C. STRICT SCALE ADHERENCE across ALL 15 fixed progressions in 5 non-chromatic scales!
     *    (Major=1, Natural Minor=2, Dorian=5, Pelog=10, Minor Pent=11) */
    const uint8_t test_scales[5] = { 1u, 2u, 5u, 10u, 11u };
    for (int si = 0; si < 5; si++) {
        uint8_t sc = test_scales[si];
        for (uint8_t p = 0; p < 15u; p++) {
            setup_harmony_ensemble(sc, p, 64u, 1u, 2u);
            int len = ls_fact_len[p];
            for (int ch = 0; ch < len; ch++) {
                tick_step(0, ch * 16); pump_ring();
                tick_step(1, ch * 16); tick_step(2, ch * 16); tick_step(3, ch * 16);
                for (int u = 0; u < 4; u++) {
                    assert(units[u].cur_pat_buf[0x3Cu] == sc);
                    assert(midi_in_scale(units[u].last_midi_pitch, sc, 0u));
                }
            }
        }
    }

    /* D. Verify Slow Broadcast Rates (16, 32, 64, 128 steps) */
    const uint8_t rate_m2[4] = { 64u, 128u, 192u, 240u };
    const int     rate_st[4] = { 16,  32,   64,   128 };
    for (int r = 0; r < 4; r++) {
        setup_harmony_ensemble(0u, 0u /* West Coast Drift */, rate_m2[r], 1u, 2u);
        for (int step = 0; step < rate_st[r] + 2; step++) {
            tick_step(0, step); pump_ring(); tick_step(3, step);
            if (step == 0)              assert(units[3].last_midi_pitch == 36); /* C2 */
            if (step == rate_st[r] - 1) assert(units[3].last_midi_pitch == 36);
            if (step == rate_st[r])     assert(units[3].last_midi_pitch == 41); /* F2 */
        }
    }

    /* E. Live Note-Driven (Slot 16) in Dorian (scale 5) via Touch Strip & MIDI Note */
    setup_harmony_ensemble(5u, 15u, 0u, 1u, 2u);
    select_unit(0);
    ls_kbd_note_on(0, 3 + 3, 0x11u); /* F (deg 3 in C Dorian) */
    pump_ring();
    tick_step(1, 0); tick_step(2, 0); tick_step(3, 0);
    for (int u = 1; u < 4; u++) assert(midi_in_scale(units[u].last_midi_pitch, 5u, 0u));

    /* F. Ring MIDI Clock 0xF8 guard */
    select_unit(0);
    V->clk_state = 0u;
    rx_push(0, 0xF8u);
    assert(ls_midi_rx_pop() == 0xFFu);

    printf("  [OK] Test 2: 16 upgraded progressions, smooth voice-leading, grounded bass, 100%% scale adherence across 6 scales\n");
}

/* ================================================================
 * TEST 3: 4-Volca Ring Pattern Relay (59B SysEx, Bar-Quantized,
 *         Mutation, Targeted Direct Beam, Global Swarm Preserved)
 * ================================================================ */
static void test_pattern_relay_ring(void)
{
    init_all_units();
    for (int i = 0; i < 4; i++) {
        select_unit(i);
        ls_p.enabled = 1u;
        ls_p.rx      = LS_RX_PAT_RELAY;
        ls_p.tx      = LS_TX_PAT_RELAY | LS_TX_SOFT_THRU | LS_TX_BAR_QUANT;
        ls_p.target  = 0u;
        ls_p.mod1    = 0u;
        ls_p.mod2    = 64u;
        fw_cs_mode   = 0u;
    }

    select_unit(0);
    for (int s = 0; s < 16; s++) {
        fw_pat_notes[s] = (uint8_t)(0x80u | ((uint32_t)(3 + (s & 3)) << 4) | (uint32_t)(3 + (s % 7)));
        fw_step_cond[s] = (uint8_t)(s * 5);
    }
    fw_active_steps = 0x55AAu; fw_ties_fwd = 0x00F0u; fw_ties_rev = 0x0F00u;
    fw_scale = 5u; fw_tonic = 2u; fw_cs_mode = 3u; fw_cs_mod1 = 77u; fw_cs_mod2 = 144u; fw_cs_flags = 1u;

    for (int st = 0; st < 16; st++) { tick_step(0, st); tick_step(1, st); pump_ring(); }
    select_unit(1);
    assert(ls.rx_pat_pending == 1u && fw_scale != 5u);
    tick_step(1, 16);
    assert(ls.rx_pat_pending == 0u && fw_scale == 5u && fw_tonic == 2u && fw_cs_mode == 3u);
    for (int s = 0; s < 16; s++) {
        assert(fw_pat_notes[s] == units[0].cur_pat_buf[0x18u + s]);
        assert(fw_step_cond[s] == units[0].cur_pat_buf[0x2E0u + s]);
    }

    /* Targeted Direct Beam V0 -> V2 through V1 Soft Thru */
    init_all_units();
    for (int i = 0; i < 4; i++) { select_unit(i); ls_p.enabled = 1u; ls_p.rx = LS_RX_PAT_RELAY; ls_p.tx = LS_TX_SOFT_THRU; }
    select_unit(0); fw_tonic = 9u;
    ls_midi_rx_cc(0, 109u, 3u);
    pump_ring();
    assert(units[1].cur_pat_buf[0x3Du] == 0u && units[2].cur_pat_buf[0x3Du] == 9u && units[3].cur_pat_buf[0x3Du] == 0u);

    printf("  [OK] Test 3: 4-Volca Ring Pattern Relay (59B SysEx lossless, bar-quantized, targeted beam)\n");
}

/* ================================================================
 * TEST 4: CCs 102-116, Cross-Mod, Hocket, Poke, Inject,
 *         Pattern Sync, Stock SysEx + 0xF8, MIDI Options/Thru
 * ================================================================ */
static void test_ccs_and_influence_modes(void)
{
    init_all_units();
    select_unit(0);
    ls_p.enabled = 1u; ls_p.tx = LS_TX_HARMONY; fw_scale = 0u;
    ls_midi_rx_cc(0, 102u, 7u); /* Blade Runner Noir */
    assert(ls_p.prog == 7u && ls.harm_idx == 0u && ls.harm_qual == LS_Q_MIN9);
    ls_midi_rx_cc(0, 104u, 127u); /* +1 -> Abmaj9 */
    assert(ls.harm_idx == 1u && ls.harm_root == 8u && ls.harm_qual == LS_Q_MAJ9);
    ls_midi_rx_cc(0, 104u, 0u); /* reset */
    assert(ls.harm_idx == 0u);
    ls_midi_rx_cc(0, 105u, 5u); ls_midi_rx_cc(0, 106u, 7u);
    assert(fw_scale == 5u && fw_tonic == 7u);

    /* Cross-Mod */
    init_all_units();
    select_unit(0); ls_p.enabled = 1u; ls_p.tx = LS_TX_TELEM;
    select_unit(1); ls_p.enabled = 1u; ls_p.rx = LS_RX_CROSS_MOD; ls_p.mod1 = 255u; fw_cs_mod1 = 10u;
    tick_step(0, 0); pump_ring();
    select_unit(1); assert(ls.xmod_active == 1u && ls_eff_mod1(10u) != 10u);

    /* Hocket */
    init_all_units();
    select_unit(0); ls_p.enabled = 1u; ls_p.tx = LS_TX_HOCKET; fw_step_cond[0] = 1u;
    select_unit(1); ls_p.enabled = 1u; ls_p.rx = LS_RX_HOCKET; memset(fw_pat_notes, 0, 16);
    tick_step(0, 0); pump_ring();
    select_unit(1); assert(ls.hocket_pend == 1u);
    tick_step(1, 0); assert(V->note_count == 1);

    /* Step Poke & Note/Turing Inject */
    init_all_units();
    select_unit(1); ls_p.enabled = 1u; ls_p.rx = LS_RX_STEP_POKE; ls_p.mod1 = 100u;
    ls_midi_rx_note_on(1, 64, 100u);
    int d = 0; assert(ls_consume_poke_step(&d) == 1 && fw_bounce_dir == 1u);
    ls_p.rx = LS_RX_NOTE_INJECT; fw_cur_step = 3u; fw_pat_notes[3] = 0u;
    ls_midi_rx_note_on(1, 67, 100u);
    assert((fw_pat_notes[3] & 0x80u) != 0u && cs.turing_init == 1u);

    /* Pattern Sync */
    init_all_units();
    select_unit(0); ls_p.enabled = 1u; ls_p.tx = LS_TX_PAT_SYNC; cs_ms_tick(); fw_cur_pat = 5u;
    select_unit(1); ls_p.enabled = 1u; ls_p.rx = LS_RX_HARM_TRIAD; V->playing = 1u;
    select_unit(0); cs_ms_tick(); pump_ring();
    assert(units[1].pending_pat == 5u);

    /* Stock SysEx + interleaved 0xF8 inside 17-byte LS_Q_MASK Harmony SysEx */
    init_all_units();
    select_unit(1); ls_p.enabled = 1u; ls_p.rx = LS_RX_HARM_TRIAD;
    rx_push(1, 0xF0u); rx_push(1, 0x42u); rx_push(1, 0x31u); rx_push(1, 0xF7u);
    assert(ls_midi_rx_pop() == 0xF0u && ls_midi_rx_pop() == 0x42u && ls_midi_rx_pop() == 0x31u && ls_midi_rx_pop() == 0xF7u);
    uint16_t want_mask = 0x8AA8u; /* bits 3,5,7,9,11,15 */
    uint8_t pkt[] = { 0xF0, 0x7D, 0x56, LS_CMD_HARMONY, 0, LS_DST_ALL, 4,
                      0xF8, 5, 2, 0, LS_Q_MASK, 0, 1,
                      (uint8_t)(want_mask & 0x7F), (uint8_t)((want_mask >> 7) & 0x7F), (uint8_t)((want_mask >> 14) & 3), 0xF7 };
    for (size_t i = 0; i < sizeof(pkt); i++) rx_push(1, pkt[i]);
    int saw_f8 = 0; uint32_t b;
    while ((b = ls_midi_rx_pop()) != 0xFFu) if (b == 0xF8u) saw_f8++;
    assert(saw_f8 == 1 && ls.harm_qual == LS_Q_MASK && ls.harm_mask == want_mask && fw_scale == 5u && fw_tonic == 2u);

    /* Power-on MIDI options (clock out off, Thru) & CC 110..116 */
    init_all_units(); select_unit(0);
    ls_tx_rt(0xF8u); assert(V->tx_head == 1u);
    V->tx_head = V->tx_tail = 0u; fw_opts = 0x0100u;
    ls_tx_rt(0xF8u); ls_tx_rt(0xFAu); assert(V->tx_head == 0u);
    fw_opts = 0x0200u;
    static const uint8_t msg[] = { 0x90, 0x3C, 0x7F, 0x3D, 0x7F, 0xC0, 0x05, 0xF0, 0x7D, 0x01, 0xF7, 0xF8, 0xB0, 0x07, 0x40 };
    for (unsigned i = 0; i < sizeof msg; i++) rx_push(0, msg[i]);
    while (ls_midi_rx_pop() != 0xFFu) {}
    static const uint8_t exp1[] = { 0x90, 0x3C, 0x7F, 0x90, 0x3D, 0x7F, 0xC0, 0x05, 0xB0, 0x07, 0x40 };
    assert(V->tx_head == sizeof exp1 && memcmp(V->tx_q, exp1, sizeof exp1) == 0);
    fw_opts = 0u;
    ls_midi_rx_cc(0, 110u, 64u); ls_midi_rx_cc(0, 115u, 127u); ls_midi_rx_cc(0, 116u, 127u);
    assert(fw_cs_mod1 == 128u && (fw_rvb_flags >> 4) == 7u && (ls_p.flags & LS_FLAG_POLY_MIDI));
    ls_midi_rx_cc(0, 116u, 0u);
    assert(!(ls_p.flags & LS_FLAG_POLY_MIDI));

    printf("  [OK] Test 4: CC 102-116, Cross-Mod, Hocket, Poke, Inject, Pattern Sync, 17B LS_Q_MASK SysEx, MIDI options\n");
}

/* ================================================================
 * TEST 5: Hybrid On-Device Chord Progression Editor, Scale-Locked
 *         Note Builder, Per-Step TIME Length, Live 4-Volca Audition,
 *         4-Voice Polyphonic MIDI Out & WRITE Save/Copy
 * ================================================================ */
static void test_chord_editor_audition_and_poly_midi(void)
{
    /* Setup 4-Volca rig: V1/V2 in Rhythmic Voicing (mod2=128) & Transpose (mod2=220)
     * with NON-EMPTY patterns, STOPPED — proving LS_TRIG_AUDITION still triggers all 3! */
    init_all_units();
    select_unit(0);
    fw_scale = 5u; /* Dorian */
    fw_tonic = 2u; /* D Dorian */
    ls_p.enabled = 1u;
    ls_p.tx      = LS_TX_HARMONY | LS_TX_SOFT_THRU;
    ls_p.prog    = 15u; /* Slot 16 (Live Note -> edit into custom progression!) */
    ls_p.flags   = LS_FLAG_PROG_LOCK;

    select_unit(1);
    ls_p.enabled = 1u; ls_p.rx = LS_RX_HARM_TRIAD; ls_p.tx = LS_TX_SOFT_THRU;
    ls_p.mod1 = (1u << 5); /* Voice 2 (3rd) */
    ls_p.mod2 = 128u;      /* Rhythmic Voicing (NOT Chord Lock!) */

    select_unit(2);
    ls_p.enabled = 1u; ls_p.rx = LS_RX_HARM_TRIAD; ls_p.tx = LS_TX_SOFT_THRU;
    ls_p.mod1 = (2u << 5); /* Voice 3 (5th) */
    ls_p.mod2 = 220u;      /* Transpose (NOT Chord Lock!) */

    select_unit(3);
    ls_p.enabled = 1u; ls_p.rx = LS_RX_HARM_BASS; ls_p.tx = LS_TX_SOFT_THRU;
    ls_p.mod1 = 0u;        /* Bass -2 oct */
    ls_p.mod2 = 200u;      /* Rhythmic Bass (NOT Chord Lock!) */

    /* Enter Chord Editor on V0 via [FUNC]+[MEMORY]+[REC] twice */
    select_unit(0);
    sim_combo_func_mem_rec();
    assert(cs.ui_mode == CS_UI_LINK);
    sim_combo_func_mem_rec();
    assert(cs.ui_mode == CS_UI_CHORD_EDIT && ls.ce_sub == 0u);
    assert(V->led_rec_l2 == 1 && V->led_func_l2 == 1);

    /* Enable 4-Voice Poly MIDI Out via FUNC + step 14 inside Chord Editor */
    sim_func_press();
    assert(V->led_mask[0] == 0u); /* LED 14 OFF initially */
    cs_on_func_step(1u << 13);    /* step 14 -> toggle Poly MIDI Out ON */
    assert((ls_p.flags & LS_FLAG_POLY_MIDI) != 0u);
    assert(V->led_mask[0] == 0x000Fu); /* flashes 4 LEDs confirming 4 voices! */
    sim_func_release();
    assert(cs.ui_mode == CS_UI_CHORD_EDIT); /* FUNC+14 did not exit Chord Editor */
    sim_func_press();
    assert(V->led_mask[0] == (1u << 13)); /* LED 14 now lit when holding FUNC! */
    cs.func_used = 1u; /* don't exit on release */
    sim_func_release();

    /* Step 1: Enter Note Builder via REC tap, tap 4 custom scale keys in D Dorian:
     * keys 3 (D4), 5 (F4), 7 (A4), 9 (C5) -> Dm7! */
    V->hw_btns |= FW_BTN_REC; cs_toggle_rec(); V->hw_btns &= (uint8_t)~FW_BTN_REC; cs_ms_tick();
    assert(ls.ce_sub == 1u);
    assert(V->led_rec_l0 == 1 && V->led_func_l0 == 1 && V->led_rec_l2 == 0);

    int g1_before = units[1].gate_trigs, g2_before = units[2].gate_trigs, g3_before = units[3].gate_trigs;
    cs_on_step_tap(1u << 3); /* D4 */
    cs_on_step_tap(1u << 5); /* F4 */
    cs_on_step_tap(1u << 7); /* A4 */
    V->last_poly_on_n = 0;
    cs_on_step_tap(1u << 9); /* C5 */
    assert(ls_p.progs[15][0] == ((1u << 3) | (1u << 5) | (1u << 7) | (1u << 9)));
    assert(V->led_mask[0] == ls_p.progs[15][0]);

    /* Verify 4 simultaneous MIDI Note-Ons sent on Poly MIDI Out: D4(62), F4(65), A4(69), C5(72)! */
    assert(V->last_poly_on_n == 4);
    assert(V->last_poly_on[0] == 62 && V->last_poly_on[1] == 65 && V->last_poly_on[2] == 69 && V->last_poly_on[3] == 72);
    assert(count_held_midi_notes() == 4);

    /* Pump ring -> verify ALL 3 follower Volcas auditioned live despite Rhythmic/Transpose & stopped! */
    pump_ring();
    assert(units[1].gate_trigs > g1_before && units[1].last_midi_pitch == 65); /* F4 (3rd)! */
    assert(units[2].gate_trigs > g2_before && units[2].last_midi_pitch == 69); /* A4 (5th)! */
    assert(units[3].gate_trigs > g3_before && units[3].last_midi_pitch == 38); /* D2 (Bass)! */
    for (int u = 0; u < 4; u++) assert(midi_in_scale(units[u].last_midi_pitch, 5u, 2u));

    /* Set Step 1 chord length via Catch-protected TIME knob = 32 steps (code 5: val=560) */
    select_unit(0);
    int knobs_before = V->next_knob_calls;
    cs_knob_set_param(FW_PARAM_TIME, 560u, 1); /* (560*10)>>10 = 5 -> 32 steps! */
    assert(V->next_knob_calls == knobs_before); /* Catch-protected! */
    assert(ls_get_step_len_code(15u, 0u) == 5u && ls_dur_tbl[5] == 32u);

    /* Wait 460 ms -> Poly MIDI audition notes auto-release cleanly (ZERO stuck notes!) */
    for (int ms = 0; ms < 460; ms++) cs_ms_tick();
    assert(count_held_midi_notes() == 0);

    /* Clean FUNC tap in Note Builder returns to Step View (does NOT exit Chord Editor!) */
    sim_func_press(); sim_func_release();
    assert(cs.ui_mode == CS_UI_CHORD_EDIT && ls.ce_sub == 0u);
    for (int ms = 0; ms < 460; ms++) cs_ms_tick();
    assert(count_held_midi_notes() == 0);

    /* Step 2: select step 2, use Knob Builder (LPG2=root deg 3 (G) + SPACE=7th voicing) in D Dorian */
    cs_on_step_tap(1u << 1);
    assert(ls.ce_step == 1u);
    cs_knob_set_param(FW_PARAM_LPG2,  480u, 1); /* (480*7)>>10 = 3 -> G */
    cs_knob_set_param(FW_PARAM_SPACE, 280u, 1); /* (280*12)>>10 = 3 -> 7th (G7 in D Dorian!) */
    assert(ls_p.progs[15][1] != 0u);
    /* Set Step 2 length = 8 steps (code 2: val=220) */
    cs_knob_set_param(FW_PARAM_TIME, 220u, 1); /* (220*10)>>10 = 2 -> 8 steps! */
    assert(ls_get_step_len_code(15u, 1u) == 2u && ls_dur_tbl[2] == 8u);

    /* Step 3: build chord via Knob Builder & set length = 16 steps (code 3: val=330) */
    cs_on_step_tap(1u << 2);
    cs_knob_set_param(FW_PARAM_LPG2,  600u, 1); /* deg 4 -> A */
    cs_knob_set_param(FW_PARAM_SPACE, 200u, 1); /* Sus4 */
    cs_knob_set_param(FW_PARAM_TIME,  330u, 1); /* code 3 -> 16 steps! */
    assert(ls_get_step_len_code(15u, 2u) == 3u);
    for (int ms = 0; ms < 460; ms++) cs_ms_tick();
    assert(count_held_midi_notes() == 0);

    /* Test FUNC+MEMORY (WRITE) inside Chord Editor -> copies progression + lengths to Slot 4! */
    int save_pat_before = V->next_save_pat_calls;
    sim_func_press();
    fw_mem_btn(1, 0); /* opens WRITE, records prev_ui == CS_UI_CHORD_EDIT */
    cs_on_save_pat(3u); /* tap step 4 -> save to Progression Slot 4! */
    fw_mem_btn(0, 0);
    sim_func_release();
    assert(V->next_save_pat_calls == save_pat_before); /* synth patterns untouched! */
    assert(cs.ui_mode == CS_UI_CHORD_EDIT); /* seamlessly returned to Chord Editor! */
    assert(ls_p.prog == 3u && (ls_p.user_dirty_mask & (1u << 3)));
    assert(ls_p.progs[3][0] == ls_p.progs[15][0] && ls_p.progs[3][1] == ls_p.progs[15][1]);
    assert(ls_get_step_len_code(3u, 0u) == 5u && ls_get_step_len_code(3u, 1u) == 2u && ls_get_step_len_code(3u, 2u) == 3u);

    /* Exit Chord Editor via clean FUNC tap -> Normal Mode, play saved Slot 4 in Swarm! */
    sim_func_press(); sim_func_release();
    assert(cs.ui_mode == CS_UI_NORMAL);

    /* Simulate 60 steps of Swarm playback on Slot 4 (asymmetric lengths: 32 + 8 + 16 = 56 steps!):
     * Step 0..31  -> Chord 0 (Dm7, 32 steps)
     * Step 32..39 -> Chord 1 (G7, 8 steps)
     * Step 40..55 -> Chord 2 (Asus4, 16 steps)
     * Step 56     -> wraps back to Chord 0! */
    select_unit(0);
    V->seq_midi_out_cnt = 0;
    V->note_count = 0;
    ls.harm_idx = 0u; ls.harm_sent_init = 0u; ls.harm_step_cnt = 0u;
    for (int st = 0; st < 60; st++) {
        tick_step(0, st); pump_ring();
        tick_step(1, st); tick_step(2, st); tick_step(3, st);
        select_unit(0);
        if (st == 0)  assert(ls.harm_idx == 0u && count_held_midi_notes() == 4);
        if (st == 31) assert(ls.harm_idx == 0u);
        if (st == 32) assert(ls.harm_idx == 1u && count_held_midi_notes() >= 3 && count_held_midi_notes() <= 4);
        if (st == 39) assert(ls.harm_idx == 1u);
        if (st == 40) assert(ls.harm_idx == 2u);
        if (st == 55) assert(ls.harm_idx == 2u);
        if (st == 56) assert(ls.harm_idx == 0u);
        /* Verify ALL 4 Volcas stay 100% inside D Dorian across custom progression! */
        for (int u = 0; u < 4; u++) assert(midi_in_scale(units[u].last_midi_pitch, 5u, 2u));
    }
    select_unit(0);
    /* Mono seq_midi_out was suppressed on MIDI Out while Poly MIDI Out owned Ch 1,
     * yet internal CV audio STILL fired every step! */
    assert(V->seq_midi_out_cnt == 0 && V->note_count > 0);

    /* STOP playback -> ALL held 4-Voice Poly MIDI notes release immediately (zero stuck notes!) */
    V->playing = 0u;
    cs_ms_tick();
    assert(count_held_midi_notes() == 0);

    /* Verify Standalone Rolled Arp Preview (when TX_HARMONY is OFF) */
    ls_p.tx = 0u;
    ls_p.flags &= (uint8_t)~LS_FLAG_POLY_MIDI;
    sim_combo_func_mem_rec(); sim_combo_func_mem_rec();
    assert(cs.ui_mode == CS_UI_CHORD_EDIT);
    V->note_count = 0;
    cs_on_step_tap(1u << 0); /* step 1 (4 notes in Dm7) */
    assert(ls.arp_prev_cnt == 4u && V->note_count == 1);
    for (int ms = 0; ms < 400; ms++) cs_ms_tick();
    assert(V->note_count == 4); /* rolled all 4 notes! */

    /* Verify FUNC+15 Clear Progression & FUNC+16 Factory Reset */
    cs_on_func_step(1u << 14); /* clear Slot 4 */
    assert(ls_p.progs[3][0] == 0u && ls_p.progs[3][1] == 0u);
    cs_on_func_step(1u << 15); /* reset Slot 4 back to Factory (Quartal Clouds) */
    assert((ls_p.user_dirty_mask & (1u << 3)) == 0u);
    assert(ls_slot_step_mask(3u, 0u) != 0u);

    printf("  [OK] Test 5: Hybrid Chord Editor, scale-locked Note Builder, per-step TIME length, 4-Volca audition, 4-Voice Poly MIDI Out\n");
}

int main(void)
{
    test_global_swarm_and_ui();
    test_upgraded_progressions_and_scales();
    test_pattern_relay_ring();
    test_ccs_and_influence_modes();
    test_chord_editor_audition_and_poly_midi();
    printf("test_link_swarm: ALL PASSED (Global Swarm, 16 Scale-Aware Progs, Hybrid Chord Editor, 4-Volca Audition, 4-Voice Poly MIDI Out)\n");
    return 0;
}
