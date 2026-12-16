/*
 * Unified 16-Mode Generative Sequencer + Step Edit Mode + Soft-Takeover Catch.
 *
 * UI State Cycle via [MEMORY] + [REC] (works stopped or while playing):
 *   Normal  ->  Step Edit (REC blinks)  ->  Mode Picker (MEMORY + REC blink)  ->  Normal
 *   (Cleanly tapping FUNC also exits Step Edit or Mode Picker back to Normal.)
 *
 * Modifiers (ALWAYS catch-protected so LPG2 & SPACE OUT never alter sound during
 * or after editing — sweep back across the real sound value to regain control):
 *   - Modifier 1 : [FUNC] + LPG2 CUTOFF  (or hold step + LPG2 in Step Edit)
 *   - Modifier 2 : [FUNC] + SPACE OUT    (or hold step + SPACE OUT in Step Edit)
 *
 * 16 Playback Engines (per-step prob/A:B conditions work across ALL 16 modes):
 *    1. Normal (Stock + Step Cond)    9. Krell (Self-Clocking Trigger)
 *    2. Bounce + Stoch               10. Ratchet / Bouncing Ball
 *    3. Turing Machine               11. Call & Response (Mirror/Invert)
 *    4. Brownian / Drunk Walk        12. Gravity Wells (Downbeat Attractors)
 *    5. Pendulum + Octave Fold/Prob  13. Pitch-Sort Arpeggiator
 *    6. Euclidean Trigger Mask       14. Micro-Loop / Stutter
 *    7. Polyrhythmic Stride          15. Markov / Interval Echo
 *    8. Woggle (Buchla 266 Walk)     16. Dual Cursor (Poly-Step Hocket)
 *
 * Per-pattern storage in unused pattern tail (+0x2E0..+0x2F3, saved with FUNC+MEMORY):
 *   +0x2E0..+0x2EF : fw_step_cond[16]  (0=100%, 1..100=0..99%, 101..114=1:2..8:8)
 *   +0x2F0..+0x2F3 : mode (0..15), mod1 (0..255), mod2 (0..255), flags
 */
#include "fw.h"
#ifdef WITH_LINK_SWARM
#include "link_swarm.h"
#endif

#define CS_VIEW_CODE    0x26u
#define CS_PREVIEW_MS   140u
#define CS_DEFAULT_NOTE (0x80u | (4u << 4) | 3u)
#define CS_PICKUP_TH    10
#define NOINLINE        __attribute__((noinline))

#define CS_UI_NORMAL    0u
#define CS_UI_STEP_EDIT 1u
#define CS_UI_MODE_PICK 2u
#ifdef WITH_LINK_SWARM
#define CS_UI_LINK       3u
#define CS_UI_CHORD_EDIT 4u
#define CS_EXT_SECT      __attribute__((section(".text.ext.cs")))
#define CS_EXT2_SECT     __attribute__((section(".text.ext2.cs")))
#define CS_EXT5_SECT     __attribute__((section(".text.ext5.cs")))
#define CS_EXT6_SECT     __attribute__((section(".text.ext6.cs")))
#else
#define CS_EXT_SECT
#define CS_EXT2_SECT
#define CS_EXT5_SECT
#define CS_EXT6_SECT
#endif
#define CS_CATCH_N      4u

enum {
    MODE_NORMAL   = 0,
    MODE_BOUNCE_S = 1,
    MODE_TURING   = 2,
    MODE_BROWNIAN = 3,
    MODE_PENDULUM = 4,
    MODE_EUCLID   = 5,
    MODE_STRIDE   = 6,
    MODE_WOGGLE   = 7,
    MODE_KRELL    = 8,
    MODE_RATCHET  = 9,
    MODE_CALLRESP = 10,
    MODE_GRAVITY  = 11,
    MODE_ARP      = 12,
    MODE_MICRO    = 13,
    MODE_MARKOV   = 14,
    MODE_DUAL     = 15,
};

extern void cs_next_toggle_rec(void);
extern uint32_t cs_next_func_play(void);
extern uint32_t cs_next_func_rec(void);
extern void cs_next_save_pat(uint32_t pat);
extern void cs_next_knob_set_param(int id, uint32_t val, int send_cc);
extern void cs_next_pre_step(void);
extern void cs_next_load_pat(uint32_t pat);
extern void cs_next_set_note(int oct, int key, int send_midi, uint32_t r3);
extern void cs_next_clear_all(void);

/* ---- Constant tables (.rodata) ---- */
static const uint8_t cs_ab_table[14][2] = {
    {1, 2}, {2, 2},
    {1, 4}, {2, 4}, {3, 4}, {4, 4},
    {1, 8}, {2, 8}, {3, 8}, {4, 8}, {5, 8}, {6, 8}, {7, 8}, {8, 8},
};

static const uint8_t cs_mode_def[16][2] = {
    {  0,   0}, {  0, 128}, { 64, 128}, { 64, 128},
    {184,  40}, { 80,   0}, { 64,  64}, {110,  96},
    {176,  96}, {128,  40}, {140, 128}, {128,   0},
    {  0,   0}, {100,  80}, { 96, 110}, {110, 128},
};

static const uint8_t cs_len_tbl[8]    = { 1, 2, 3, 4, 6, 8, 12, 16 };
static const uint8_t cs_stride_tbl[8] = { 1, 2, 3, 4, 5, 6, 7, 9 };
static const int8_t  cs_dual_b_tbl[8] = { -1, 2, 3, 4, 5, 7, -2, 0 };

/* ---- Single .bss struct in PRAM (all hot scalars in offset 0..31 -> 16-bit Thumb ldrb/strb!) ---- */
static struct {
    /* Hot runtime fields (zeroed by cs_reset_runtime) */
    uint8_t tick_idx;
    uint8_t walk_pos;
    uint8_t dual_b_pos;
    uint8_t dual_use_b;
    int8_t  arp_dir;
    uint8_t arp_oct;
    uint8_t micro_start;
    uint8_t micro_pos;
    uint8_t cr_in_resp;
    uint8_t wrap_accent;
    uint8_t turing_init;
    uint8_t turing_pos;
    uint8_t turing_flip;
    int8_t  woggle_deg;
    uint8_t woggle_init;
    int8_t  markov_deg;
    int8_t  markov_prev;
    uint8_t markov_init;
    uint8_t ratch_cnt;
    uint8_t ratch_next;
    uint8_t ratch_off;
    uint8_t ratch_midi;
    uint8_t krell_gate;
    /* UI & step-snapshot scalars */
    uint8_t ui_mode;
    uint8_t prev_ui;
    uint8_t reenter_ce;
    uint8_t step;
    uint8_t func_used;
    uint8_t came_from_func;
    uint8_t plock_leds;
    uint8_t mod_leds;
    uint8_t old_first;
    uint8_t pat_wrapped;
    uint8_t step_valid;
    uint8_t old_step;
    uint8_t old_mstep;
    uint8_t old_bdir;
    uint8_t last_note;
    uint8_t last_note_idx;
    uint8_t shown_pat;
    uint8_t catch_locked[CS_CATCH_N];
    int8_t  catch_side[CS_CATCH_N];
    uint16_t preview_ms;
    uint16_t edit_led_ms;
    uint16_t catch_target[CS_CATCH_N];
    uint32_t loop_cnt;
    /* Cold arrays at the end (outside offset 0..31) */
    uint8_t ratch_hits[8];
    int8_t  turing_reg[16];
    uint8_t saved_note[16];
} cs;
#define CS_RT_SCALAR_BYTES 23u

#ifdef WITH_LINK_SWARM
#define CS_SHARED
#else
#define CS_SHARED static
#endif

/* ---- Multi-caller compact veneers ---- */
static NOINLINE uint32_t cs_rnd(uint32_t range) { return fw_rand(range); }
static NOINLINE uint32_t cs_rnd8(void)          { return fw_rand(0u) & 0xFFu; }
CS_SHARED NOINLINE void cs_led(int layer, uint32_t led, int on) { fw_led_set(layer, led, on); }
CS_SHARED NOINLINE void cs_led_mask(int layer, uint16_t mask)   { fw_led_set_mask(layer, 0, mask); }
static NOINLINE void cs_clear_blink(void)                       { cs_led_mask(2, 0); cs_led_mask(3, 0); }
CS_SHARED NOINLINE void cs_set_leds(uint16_t m0, uint16_t m2)   { cs_led_mask(0, m0); cs_led_mask(2, m2); cs_led_mask(3, 0); }

static NOINLINE void cs_midi_off(void)
{
    if (fw_last_midi_note != 0xFFu) {
        fw_midi_note_off(fw_last_midi_note);
        fw_last_midi_note = 0xFFu;
    }
}

static NOINLINE void cs_gate_midi_off(void)
{
    fw_gate_release();
    cs_midi_off();
}

CS_SHARED NOINLINE int cs_clamp(int v, int lo, int hi)
{
    return (v < lo) ? lo : (v > hi ? hi : v);
}

static int cs_sgn(int x) { return (x > 0) - (x < 0); }

static NOINLINE uint16_t cs_live_param(int id)
{
    return (uint16_t)(fw_param_val(id) & 0x3FFu);
}

static NOINLINE uint32_t cs_active_mode(void)
{
    uint32_t m = fw_cs_mode;
    if (m >= 16u) m = 0u;
    if (m == MODE_NORMAL &&
        (fw_seq_flags & (FW_SEQ_BOUNCE | FW_SEQ_STOCH)) == (FW_SEQ_BOUNCE | FW_SEQ_STOCH))
        return MODE_BOUNCE_S;
    return m;
}

CS_SHARED NOINLINE uint32_t cs_scale_len(void)
{
    uint32_t sc = fw_scale;
    uint32_t sl = (sc < 14u) ? fw_scale_lens[sc] : 12u;
    return (sl == 0u || sl > 12u) ? 12u : sl;
}

static uint16_t cs_active_mask(void)
{
    uint16_t m = fw_active_steps;
    return m ? m : 0xFFFFu;
}

static NOINLINE uint32_t cs_active_list(uint8_t out[16])
{
    uint16_t m = cs_active_mask();
    uint32_t cnt = 0;
    for (uint32_t i = 0; i < 16u; i++) {
        if ((m >> i) & 1u) out[cnt++] = (uint8_t)i;
    }
    return cnt ? cnt : 1u;
}

static NOINLINE uint32_t cs_find_in_list(const uint8_t *list, uint32_t cnt, uint32_t step)
{
    for (uint32_t i = 0; i < cnt; i++) {
        if (list[i] == step) return i;
    }
    return 0u;
}

CS_SHARED NOINLINE int cs_to_deg(int oct, int key, int slen)
{
    if (key <= 2) { key += slen; oct -= 1; }
    int rel = key - 3;
    int q   = rel / slen;
    return (oct + q) * slen + (rel - q * slen);
}

CS_SHARED NOINLINE void cs_from_deg(int deg, int slen, int *oct_out, int *key_out)
{
    deg = cs_clamp(deg, -2 * slen, 3 * slen - 1);
    int oct = 0;
    while (deg < 0)     { deg += slen; oct--; }
    while (deg >= slen) { deg -= slen; oct++; }
    *oct_out = oct;
    *key_out = 3 + deg;
}

static NOINLINE int cs_note_to_deg(uint8_t note, int slen)
{
    return cs_to_deg((int)((note & 0x7Fu) >> 4) - 4, (int)(note & 0x0Fu), slen);
}

static NOINLINE int cs_wrap_deg(int deg, int slen)
{
    if (deg < -slen)     deg += slen;
    if (deg >= 2 * slen) deg -= slen;
    return deg;
}

/* Compact scale- & range-safe octave jump (reused by Modes 1, 2, 4, 5, 7, 11)
 * Safe playable octaves across all 14 scales & tonics: [-2..+2] ([-2..+3] non-reverse) */
static NOINLINE int cs_oct_jump(int oct, uint32_t amount, int bias)
{
    if (amount < 6u) return oct;
    if (amount < 248u && cs_rnd8() >= amount) return oct;

    int lo = -2;
    int hi = (fw_scale == 13u) ? 2 : 3;
    int target;
    if (bias != 0) {
        target = cs_clamp(oct + bias * (1 + (int)cs_rnd(amount >= 160u ? 2u : 1u)), lo, hi);
    } else if (amount >= 175u) {
        target = lo + (int)cs_rnd((uint32_t)(hi - lo + 1));
    } else {
        int r  = (amount < 90u) ? 1 : 2;
        int wl = cs_clamp(oct - r, lo, hi);
        int wh = cs_clamp(oct + r, lo, hi);
        if (wh <= wl) return oct;
        target = wl + (int)cs_rnd((uint32_t)(wh - wl));
        if (target >= oct) target++;
    }
    return target;
}

/* Reflect a cursor step across [0 .. cnt-1] walls (reused by Bounce+Stoch, Brownian, Pendulum) */
static NOINLINE int cs_reflect_step(int pos, int delta, int cnt, int flip_bdir)
{
    if (cnt <= 1) return 0;
    pos += delta;
    if (pos < 0) {
        pos = -pos;
        if (flip_bdir) fw_bounce_dir = 0;
    }
    if (pos >= cnt) {
        pos = 2 * cnt - 2 - pos;
        if (flip_bdir) fw_bounce_dir = 1;
    }
    return cs_clamp(pos, 0, cnt - 1);
}

/* Shared Euclidean mask builder (Mode 6 playback + live LED feedback) */
static NOINLINE uint16_t cs_euclid_mask(uint32_t mod1, uint32_t mod2, uint8_t *rot_led_out)
{
    uint8_t  list[16];
    uint32_t cnt    = cs_active_list(list);
    uint32_t pulses = 1u + ((mod1 * cnt) >> 8);
    if (pulses > cnt) pulses = cnt;
    uint32_t rot    = (mod2 * cnt) >> 8;
    uint16_t mask   = 0;
    for (uint32_t i = 0; i < cnt; i++) {
        uint32_t pos = (i + cnt - (rot % cnt)) % cnt;
        if (pulses >= cnt || (((pos * pulses) % cnt) < pulses))
            mask |= (uint16_t)(1u << list[i]);
    }
    if (rot_led_out) *rot_led_out = list[rot % cnt];
    return mask;
}

static NOINLINE uint16_t cs_notes_mask(void)
{
    uint16_t m = 0;
    for (uint32_t i = 0; i < 16u; i++)
        if (fw_pat_notes[i] & 0x80u) m |= (uint16_t)(1u << i);
    return m;
}

static NOINLINE uint16_t cs_gravity_mask(uint32_t mod2)
{
    static const uint16_t grids[3] = { 0x1111u, 0x1249u, 0x8421u };
    uint32_t g = mod2 >> 6;
    if (g < 3u) return grids[g];
    uint16_t m = cs_notes_mask();
    return m ? m : 0x1111u;
}

CS_SHARED NOINLINE void cs_reset_runtime(void)
{
    uint8_t *p = (uint8_t *)&cs;
    for (uint32_t i = 0; i < CS_RT_SCALAR_BYTES; i++) p[i] = 0u;
    cs.arp_dir    = 1;
    cs.ratch_midi = 0xFFu;
    fw_step_len   = 72u;
}

CS_SHARED NOINLINE void cs_flush_if_chained(void)
{
    uint32_t cur = fw_cur_pat;
    if (fw_chain_mask != 0 && cur < 16u && ((fw_chain_mask >> cur) & 1u))
        fw_memcpy(fw_pat_slots + cur * FW_PAT_SIZE, fw_cur_pat_buf, FW_PAT_SIZE);
}

static NOINLINE void cs_write_step_note(uint32_t s, uint8_t note)
{
    uint16_t bit    = (uint16_t)(1u << s);
    fw_pat_notes[s] = note;
    fw_ties_fwd    &= (uint16_t)~bit;
    fw_ties_rev    &= (uint16_t)~bit;
}

static NOINLINE void cs_catch_engage(int id, uint32_t knob_val)
{
    int k = id - FW_PARAM_TIME;
    if (!cs.catch_locked[k]) {
        cs.catch_target[k] = cs_live_param(id);
        cs.catch_locked[k] = 1;
    }
    cs.catch_side[k] = (int8_t)cs_sgn((int)knob_val - (int)cs.catch_target[k]);
}

static NOINLINE void cs_stop_preview(void)
{
    if (cs.preview_ms != 0) {
        cs.preview_ms = 0;
        if (fw_playing == 0) cs_gate_midi_off();
    }
}

static NOINLINE void cs_preview_note(int oct, int key)
{
    if (fw_playing != 0) return;
    cs_midi_off();
    fw_set_note(oct, key, 1, 0);
    fw_update_vco2(0);
    fw_gate_trigger();
    cs.preview_ms = CS_PREVIEW_MS;
}

static CS_EXT_SECT NOINLINE void cs_preview_packed(uint8_t n)
{
    cs_preview_note((int)((n & 0x7Fu) >> 4) - 4, (int)(n & 0x0Fu));
}

CS_SHARED NOINLINE void cs_show_bar(uint32_t count)
{
    cs_set_leds((count == 0u) ? 0u : (count >= 16u ? 0xFFFFu : (uint16_t)((1u << count) - 1u)), 0);
}

static CS_EXT6_SECT NOINLINE void cs_draw_ui_leds(void)
{
    fw_ui_led_view = CS_VIEW_CODE;
    if (cs.shown_pat != fw_cur_pat) {
        uint32_t *z = (uint32_t *)cs.saved_note;
        z[0] = z[1] = z[2] = z[3] = 0u;
        cs.shown_pat = fw_cur_pat;
    }

#ifdef WITH_LINK_SWARM
    if (cs.ui_mode == CS_UI_LINK) {
        cs_led_mask(3, 0);
        ls_ui_draw_leds();
        return;
    }
    if (cs.ui_mode == CS_UI_CHORD_EDIT) {
        ls_ce_draw_leds();
        return;
    }
    cs_led(0, 0x26u, 0);
    cs_led(0, 0x27u, 0);
    cs_led(2, 0x27u, 0);
#endif

    if (cs.ui_mode == CS_UI_STEP_EDIT) {
        cs_set_leds(cs_notes_mask(), 0);
        cs_led_mask(3, (uint16_t)(1u << (cs.step & 0x0Fu)));
    } else {
        cs_set_leds(0, (uint16_t)(1u << (cs_active_mode() & 0x0Fu)));
    }
    cs_led(2, 0x25u, 1);                              /* REC blinks */
    cs_led(2, 0x26u, cs.ui_mode == CS_UI_MODE_PICK);  /* MEMORY blinks in Mode Picker */

    if (fw_playing != 0 && fw_cur_step < 16u)
        cs_led(1, fw_cur_step, 1);
}

static CS_EXT6_SECT NOINLINE void cs_exit(int pop_view)
{
    cs.ui_mode = cs.func_used = cs.came_from_func = cs.plock_leds = cs.mod_leds = 0;
    cs.edit_led_ms = 0;
    cs_stop_preview();
    cs_flush_if_chained();
#ifdef WITH_LINK_SWARM
    ls_ui_on_exit();
    ls_ce_on_exit();
    cs_led(0, 0x27u, 0);
    cs_led(2, 0x27u, 0);
#endif
    cs_led(2, 0x25u, 0);
    cs_led(2, 0x26u, 0);
    cs_clear_blink();
    if (pop_view) fw_view_pop((int)CS_VIEW_CODE);
}

#ifdef WITH_LINK_SWARM
CS_EXT6_SECT void cs_link_redraw_ui(void)
{
    if (cs.ui_mode != CS_UI_NORMAL && fw_ui_view == CS_VIEW_CODE) {
        cs_draw_ui_leds();
    } else if (cs.ui_mode == CS_UI_NORMAL && fw_ui_view == 0u) {
        cs_clear_blink();
        fw_ui_led_view = 0xFFu;
        fw_view_leds(0u);
    }
}
CS_EXT6_SECT void cs_link_output_note(int oct, int key, int send_midi, uint32_t r3) { cs_next_set_note(oct, key, send_midi, r3); }
CS_EXT6_SECT void cs_link_inject_turing(int deg) { cs.turing_reg[cs.turing_pos & 0x0Fu] = (int8_t)deg; cs.turing_init = 1; }
CS_EXT6_SECT void cs_link_stop_preview(void) { cs_stop_preview(); }
#endif

/* ---- 1. Stock BOUNCE + STOCH mutual-exclusion bypass ---- */

static NOINLINE void cs_keep_flag(uint16_t bit)
{
    if (fw_seq_flags & bit) fw_func_leds |= bit;
}

void cs_keep_stoch(uint32_t enable)  { (void)enable; cs_keep_flag(FW_SEQ_STOCH); }
void cs_keep_bounce(uint32_t enable) { (void)enable; cs_keep_flag(FW_SEQ_BOUNCE); }

/* ---- 2. MEMORY + REC cycle (Normal -> Step Edit -> Mode Picker -> Normal) ---- */

static NOINLINE void cs_enter_ui(uint8_t mode)
{
    if (fw_rec_armed != 0) cs_next_toggle_rec();
    fw_kbd_release();
    cs.ui_mode   = mode;
    cs.func_used = cs.came_from_func = cs.plock_leds = 0;
    fw_view_push((int)CS_VIEW_CODE);
}

void cs_toggle_rec(void)
{
    if (fw_btn_held & FW_BTN_MEM) {
        if (cs.ui_mode == CS_UI_NORMAL) {
            fw_mem_btn(0, 1);
            fw_close_modals();
            cs.step          = (fw_cur_step < 16u) ? fw_cur_step : 0u;
            cs.last_note_idx = 0xFFu;
            cs_enter_ui(CS_UI_STEP_EDIT);
            return;
        }
        cs.func_used = cs.came_from_func = cs.plock_leds = 0;
        if (cs.ui_mode < CS_UI_MODE_PICK) {
            cs_stop_preview();
            cs_flush_if_chained();
            cs.ui_mode++;
        } else {
            cs_exit(1);
        }
        fw_mem_btn(0, 1);
        return;
    }

    if (cs.ui_mode == CS_UI_STEP_EDIT) {
        uint32_t s   = cs.step & 0x0Fu;
        uint8_t  cur = fw_pat_notes[s];
        if (cur & 0x80u) {
            cs.saved_note[s] = cur;
            cs.last_note     = cur;
            cs_write_step_note(s, 0u);
            cs_stop_preview();
        } else {
            uint8_t n = cs.saved_note[s];
            if (!(n & 0x80u)) n = (cs.last_note & 0x80u) ? cs.last_note : CS_DEFAULT_NOTE;
            cs_write_step_note(s, n);
            if (fw_step_cond[s] == 1u) fw_step_cond[s] = 0u;
            cs.last_note = n;
            cs_preview_packed(n);
        }
        cs.plock_leds  = 0;
        cs.edit_led_ms = 0;
        cs_flush_if_chained();
        cs_draw_ui_leds();
        return;
    }

    if (cs.ui_mode == CS_UI_MODE_PICK) {
        cs.ui_mode = CS_UI_STEP_EDIT;
        cs_draw_ui_leds();
        return;
    }

#ifdef WITH_LINK_SWARM
    if (cs.ui_mode == CS_UI_LINK) {
        ls_ui_on_rec_press();
        return;
    }
    if (cs.ui_mode == CS_UI_CHORD_EDIT) {
        ls_ce_on_rec_press();
        return;
    }
#endif

    cs_next_toggle_rec();
}

/* ---- 3. Modal stack & step-strip hooks ---- */

CS_EXT_SECT void cs_on_func_press(void)
{
    if (cs.ui_mode != CS_UI_NORMAL) {
        cs.func_used = 0;
        cs.came_from_func = 1;
        return;
    }
    fw_close_modals();
}

CS_EXT_SECT void cs_on_close_modals(void)
{
    if (cs.ui_mode != CS_UI_NORMAL) {
#ifdef WITH_LINK_SWARM
        cs.prev_ui = cs.ui_mode;
#endif
        cs_exit(0);
    }
    fw_close_modals();
}

CS_EXT6_SECT uint32_t cs_on_func_play(void)
{
#ifdef WITH_LINK_SWARM
    if ((fw_hw_btns & (FW_BTN_FUNC | FW_BTN_MEM)) == (FW_BTN_FUNC | FW_BTN_MEM)) {
        uint8_t restore = cs.prev_ui;
        cs.prev_ui        = 0u;
        cs.came_from_func = 0u;
        cs.func_used      = 1u;
        fw_mem_btn(0, 1);
        fw_btn_held &= (uint8_t)~FW_BTN_FUNC;
        cs_led(0, 0x27u, 0);
        fw_view_pop(0x13);
        if (cs.ui_mode == CS_UI_NORMAL && restore != CS_UI_NORMAL)
            cs_enter_ui(restore);
        ls_toggle_enabled();
        return 1u;
    }
#endif
    return cs_next_func_play();
}

CS_EXT_SECT uint32_t cs_on_func_rec(void)
{
#ifdef WITH_LINK_SWARM
    if ((fw_hw_btns & (FW_BTN_FUNC | FW_BTN_MEM)) == (FW_BTN_FUNC | FW_BTN_MEM)) {
        uint8_t prev = cs.prev_ui;
        cs.prev_ui = 0u;
        fw_btn_held &= (uint8_t)~FW_BTN_FUNC;
        cs_led(0, 0x27u, 0);
        fw_view_pop(0x13);
        if (prev == CS_UI_LINK) {
            ls_ce_on_enter();
            cs_enter_ui(CS_UI_CHORD_EDIT);
        } else if (prev != CS_UI_CHORD_EDIT) {
            cs_enter_ui(CS_UI_LINK);
        }
        return 1u;
    }
#endif
    return cs_next_func_rec();
}

CS_EXT6_SECT void cs_on_save_pat(uint32_t pat)
{
#ifdef WITH_LINK_SWARM
    if (cs.prev_ui == CS_UI_CHORD_EDIT) {
        cs.prev_ui    = 0u;
        cs.reenter_ce = 1u;
        ls_ce_save_to_slot(pat);
        return;
    }
#endif
    cs_next_save_pat(pat);
}

CS_EXT_SECT void cs_on_func_step(uint32_t mask)
{
    if (cs.ui_mode != CS_UI_NORMAL) cs.func_used = 1;
#ifdef WITH_LINK_SWARM
    if (cs.ui_mode == CS_UI_CHORD_EDIT && ls_ce_on_func_step(mask))
        return;
#endif
    fw_func_step_btn(mask);
}

CS_EXT_SECT void cs_view_led_update(uint32_t view)
{
    uint32_t cur = fw_ui_view;

    if (cs.ui_mode == CS_UI_NORMAL) {
        if (cur == 0u) {
#ifdef WITH_LINK_SWARM
            cs.prev_ui = 0u;
            if (cs.reenter_ce) {
                cs.reenter_ce = 0u;
                cs_enter_ui(CS_UI_CHORD_EDIT);
                return;
            }
#endif
            if (cs.mod_leds) {
                cs.mod_leds    = 0;
                cs_clear_blink();
                fw_ui_led_view = 0xFFu;
            }
        }
        fw_view_leds(view);
        return;
    }

    if (cur == 0x13u) {
        cs_clear_blink();
#ifdef WITH_LINK_SWARM
        if (cs.ui_mode == CS_UI_CHORD_EDIT) ls_ce_draw_func_leds();
#endif
        return;
    }
    if (cur == 0x14u) {
        cs_flush_if_chained();
        cs_clear_blink();
        cs_led(2, 0x26u, 0);
        fw_view_leds(view);
        return;
    }
    if (cur == CS_VIEW_CODE) {
        if (cs.came_from_func && (fw_btn_held & FW_BTN_FUNC) == 0u) {
            cs.came_from_func = 0;
            if (!cs.func_used) {
#ifdef WITH_LINK_SWARM
                if (cs.ui_mode == CS_UI_CHORD_EDIT && ls_ce_on_func_tap()) {
                    cs_draw_ui_leds();
                    return;
                }
#endif
                cs_exit(1);
                return;
            }
            cs.func_used = 0;
        }
        cs.plock_leds = 0;
        cs_draw_ui_leds();
        return;
    }
    fw_view_leds(view);
}

CS_EXT_SECT void cs_on_step_tap(uint32_t mask)
{
    if (cs.ui_mode == CS_UI_NORMAL) { fw_active_tap(mask); return; }
    if (mask == 0u) {
        if (cs.plock_leds) {
            cs.plock_leds = 0;
            cs_flush_if_chained();
            cs_draw_ui_leds();
        }
        return;
    }
#ifdef WITH_LINK_SWARM
    if (cs.ui_mode == CS_UI_LINK) {
        ls_ui_on_step_tap(mask);
        return;
    }
    if (cs.ui_mode == CS_UI_CHORD_EDIT) {
        ls_ce_on_step_tap(mask);
        return;
    }
#endif
    for (uint32_t s = 0; s < 16u; s++) {
        if (!((mask >> s) & 1u)) continue;
        if (cs.ui_mode == CS_UI_STEP_EDIT) {
            cs.step          = (uint8_t)s;
            cs.last_note_idx = 0xFFu;
            cs.plock_leds    = 0;
            cs.edit_led_ms   = 0;
            uint8_t n        = fw_pat_notes[s];
            if (n & 0x80u) {
                cs.last_note = n;
                cs_preview_packed(n);
            } else {
                cs_stop_preview();
            }
        } else {
            if (fw_cs_mode != (uint8_t)s) {
                fw_cs_mode  = (uint8_t)s;
                fw_cs_mod1  = cs_mode_def[s][0];
                fw_cs_mod2  = cs_mode_def[s][1];
                fw_cs_flags = 1u;
                cs_reset_runtime();
            }
            cs_flush_if_chained();
        }
        cs_draw_ui_leds();
        return;
    }
}

/* ---- 4. Step Edit, [MEMORY] Space Out & Mode Mod 1 / Mod 2 knob handling ---- */

void cs_knob_set_param(int id, uint32_t val, int send_cc)
{
    if ((unsigned)(id - FW_PARAM_TIME) < CS_CATCH_N) {
        int func_held = (fw_btn_held & FW_BTN_FUNC) != 0;

        /* [MEMORY] + TIME (Decay), LPG1 (CV Target 1-8), LPG2 (Drive), SPACE OUT (Preset 1-16) */
        if ((fw_btn_held & (FW_BTN_MEM | FW_BTN_FUNC)) == FW_BTN_MEM) {
            cs_catch_engage(id, val);
            uint8_t fl = fw_rvb_flags;
            if (id == FW_PARAM_SPACE || id == FW_PARAM_LPG1) {
                uint32_t idx;
                if (id == FW_PARAM_SPACE) {
                    idx = (val >> 6) & 0x0Fu;
                    if ((fw_rvb_preset & 0x0Fu) != idx) {
                        fw_rvb_preset = (uint8_t)idx;
                        fl &= 0xF0u;
                    }
                } else {
                    idx = (val >> 7) & 7u;
                    fl = (uint8_t)((fl & 0x0Fu) | (idx << 4));
                }
                cs_set_leds((uint16_t)(1u << idx), 0);
            } else {
                uint8_t v8 = (uint8_t)(val >> 2);
                if (id == FW_PARAM_TIME) {
                    fw_rvb_decay = v8;
                    fl |= 1u;
                } else {
                    v8 = (v8 < 4u) ? 0u : v8;
                    fw_rvb_drive = v8;
                    fl |= 2u;
                }
                cs_show_bar((v8 == 0u) ? 0u : (1u + (((uint32_t)v8 * 15u + 127u) >> 8)));
            }
            fw_rvb_flags = fl;
            cs_flush_if_chained();
            return;
        }

#ifdef WITH_LINK_SWARM
        if (cs.ui_mode == CS_UI_CHORD_EDIT) {
            cs_catch_engage(id, val);
            if (func_held) cs.func_used = 1;
            ls_ce_on_knob(id, val);
            return;
        }
#endif

        if (id == FW_PARAM_TIME)
            goto catch_filter;

#ifdef WITH_LINK_SWARM
        if (cs.ui_mode == CS_UI_LINK) {
            cs_catch_engage(id, val);
            if (func_held) cs.func_used = 1;
            ls_ui_on_knob(id, val);
            return;
        }
        if (id == FW_PARAM_LPG1) {
            if (func_held && cs.ui_mode == CS_UI_NORMAL && ls_is_enabled()) {
                cs_catch_engage(id, val);
                cs.mod_leds = 1;
                ls_ui_on_live_depth(val);
                return;
            }
            goto catch_filter;
        }
#else
        if (id == FW_PARAM_LPG1)
            goto catch_filter;
#endif

        /* Step Edit Mode: turning LPG2 or SPACE OUT directly edits the selected step */
        if (cs.ui_mode == CS_UI_STEP_EDIT) {
            uint16_t held = fw_touch_held;
            cs_catch_engage(id, val);
            if (func_held) cs.func_used = 1;
            if (held != 0u) {
                cs.plock_leds = 1;
                if (!((held >> (cs.step & 0x0Fu)) & 1u)) {
                    for (uint32_t i = 0; i < 16u; i++) {
                        if ((held >> i) & 1u) { cs.step = (uint8_t)i; break; }
                    }
                }
            }
            cs.edit_led_ms = (!func_held && held == 0u) ? 900u : 0u;
            uint32_t s = cs.step & 0x0Fu;

            if (id == FW_PARAM_LPG2) {
                uint32_t slen  = cs_scale_len();
                uint32_t idx   = (val * (slen * 3u)) >> 10;
                int oct      = (int)(idx / slen) - 1;
                int key      = 3 + (int)(idx % slen);
                uint8_t note = (uint8_t)(0x80u | ((uint32_t)(oct + 4) << 4) | ((uint32_t)key & 0x0Fu));
                cs_write_step_note(s, note);
                cs.last_note = note;
                if (idx != cs.last_note_idx) {
                    cs.last_note_idx = (uint8_t)idx;
                    cs_preview_note(oct, key);
                }
                cs_set_leds((uint16_t)(1u << (uint32_t)(oct + 1)), (uint16_t)(1u << (uint32_t)key));
                cs_flush_if_chained();
                return;
            }

            /* SPACE OUT = step probability (0-100%) / A:B condition (1:2..8:8) */
            uint8_t cond;
            if (val < 512u) {
                if (val < 16u)        cond = 1u;
                else if (val >= 496u) cond = 0u;
                else {
                    uint32_t pct = ((val - 16u) * 100u) / 480u;
                    cond = (pct >= 100u) ? 0u : (uint8_t)(pct + 1u);
                }
            } else {
                cond = (uint8_t)(101u + (((val - 512u) * 14u) >> 9));
            }
            fw_step_cond[s] = cond;
            if (cond <= 100u) {
                uint32_t pct = (cond == 0u) ? 100u : (uint32_t)(cond - 1u);
                cs_show_bar((pct * 16u + 50u) / 100u);
            } else {
                uint32_t idx = (uint32_t)(cond - 101u);
                cs_set_leds((uint16_t)(((1u << cs_ab_table[idx][1]) - 1u) << 8),
                            (uint16_t)(1u << (cs_ab_table[idx][0] - 1u)));
            }
            cs_flush_if_chained();
            return;
        }

        /* Mode Picker: the two knobs edit Mod 1 / Mod 2 directly, like Step Edit */
        if (func_held || cs.ui_mode == CS_UI_MODE_PICK) {
            cs_catch_engage(id, val);
            if (cs.ui_mode == CS_UI_NORMAL) cs.mod_leds = 1;
            else if (func_held)             cs.func_used = 1;
            else                            cs.edit_led_ms = 900u;

            uint8_t v8  = (uint8_t)(val >> 2);
            int is_mod2 = (id == FW_PARAM_SPACE);
            if (!is_mod2) fw_cs_mod1 = v8;
            else          fw_cs_mod2 = v8;
            fw_cs_flags |= 1u;

            uint32_t mode = cs_active_mode();
            if (mode == MODE_EUCLID) {
                uint8_t rot_led;
                uint16_t em = cs_euclid_mask(fw_cs_mod1, fw_cs_mod2, &rot_led);
                cs_set_leds(em, (uint16_t)(1u << rot_led));
            } else if (mode == MODE_GRAVITY && is_mod2) {
                cs_set_leds(cs_gravity_mask(v8), 0);
            } else {
                uint32_t bar = (v8 * 16u + 128u) >> 8;
                if (mode == MODE_TURING && is_mod2)  { bar = cs_len_tbl[v8 >> 5]; if (bar < 2u) bar = 2u; }
                else if (mode == MODE_MICRO && !is_mod2)  bar = cs_len_tbl[v8 >> 5];
                else if (mode == MODE_STRIDE && !is_mod2) bar = cs_stride_tbl[v8 >> 5];
                else if (mode == MODE_RATCHET && !is_mod2) {
                    bar = (v8 < 16u) ? 0u : (2u + ((v8 * 7u) >> 8));
                    if (bar > 8u) bar = 8u;
                }
                cs_show_bar(bar);
            }
            return;
        }

        /* Catch Mode filter: block sound changes until knob crosses real value */
    catch_filter:;
        int k = id - FW_PARAM_TIME;
        if (cs.catch_locked[k]) {
            uint16_t live = cs_live_param(id);
            if (live != cs.catch_target[k]) {
                cs.catch_target[k] = live;
                cs.catch_side[k]   = 0;
            }
            int d  = (int)val - (int)cs.catch_target[k];
            int ad = d < 0 ? -d : d;
            if (ad <= CS_PICKUP_TH ||
                (cs.catch_side[k] != 0 && cs_sgn(d) != cs.catch_side[k])) {
                cs.catch_locked[k] = 0;
            } else {
                if (cs.catch_side[k] == 0) cs.catch_side[k] = (int8_t)cs_sgn(d);
                return;
            }
        }
    }

    cs_next_knob_set_param(id, val, send_cc);
}

/* ---- 5. Step Engine: Pre-step, Chain Load, Post-step (16 modes) ---- */

void cs_pre_step(void)
{
    cs.preview_ms    = 0;
    cs.old_step      = fw_cur_step;
    cs.old_first     = fw_seq_first_step;
    cs.old_mstep     = fw_motion_step;
    cs.old_bdir      = fw_bounce_dir;
    cs.pat_wrapped   = 0;
    cs.step_valid    = 1;
    cs.ratch_cnt     = cs.krell_gate = 0;
    if (cs_active_mode() != MODE_KRELL) fw_step_len = 72u;
    if (cs.old_first != 0) {
        cs.loop_cnt = 0;
        cs_reset_runtime();
    }
    cs_next_pre_step();
}

void cs_chain_load_pat(uint32_t pat)
{
    if (fw_pending_pat != 0xFFu) {
        cs.loop_cnt = 0;
        cs_reset_runtime();
    } else {
        cs_flush_if_chained();
        if (fw_chain_mask != 0 && pat == fw_chain_first) cs.loop_cnt++;
    }
    cs.pat_wrapped  = 1;
    cs_next_load_pat(pat);
    cs.turing_init  = cs.markov_init = 0;
    if (cs.ui_mode != CS_UI_NORMAL && fw_ui_view == CS_VIEW_CODE)
        cs_draw_ui_leds();
}

void cs_post_step(int layer, uint32_t step, int on)
{
    uint32_t mode = cs_active_mode();
    cs.cr_in_resp = cs.wrap_accent = cs.dual_use_b = 0;

    if (!cs.old_first && !cs.pat_wrapped && fw_chain_mask == 0) {
        if (mode == MODE_NORMAL &&
            (fw_seq_flags & (FW_SEQ_BOUNCE | FW_SEQ_STOCH)) == FW_SEQ_BOUNCE) {
            if (cs.old_bdir != 0 && fw_bounce_dir == 0) cs.loop_cnt++;
        } else if (fw_motion_step <= cs.old_mstep) {
            cs.loop_cnt++;
        }
    }

#ifdef WITH_LINK_SWARM
    if (cs.step_valid && fw_step_rec == 0) {
        int bar_edge = cs.old_first || cs.pat_wrapped ||
                       (fw_chain_mask == 0 && fw_motion_step <= cs.old_mstep);
        ls_on_pre_step(bar_edge);
        mode = cs_active_mode();
    }
#endif

    if (cs.step_valid && fw_step_rec == 0 && mode != MODE_NORMAL) {
        uint8_t  list[16];
        uint32_t cnt    = cs_active_list(list);
#ifdef WITH_LINK_SWARM
        uint32_t mod1   = ls_eff_mod1(fw_cs_mod1);
        uint32_t mod2   = ls_eff_mod2(fw_cs_mod2);
#else
        uint32_t mod1   = fw_cs_mod1;
        uint32_t mod2   = fw_cs_mod2;
#endif
        uint32_t chosen = step;
        int      wp     = (int)cs.walk_pos;

        if (cs.old_first || cs.pat_wrapped) {
            wp                = 0;
            cs.dual_b_pos  = (cnt > 1u) ? (uint8_t)(cnt - 1u) : 0u;
            cs.micro_start = cs.micro_pos = cs.arp_oct = 0;
            cs.arp_dir     = 1;
            fw_bounce_dir     = 0;
            if ((0xA85Cu >> mode) & 1u) chosen = list[0];
        }
        if (!(cs.old_first || cs.pat_wrapped) || mode == MODE_ARP) {
        if (mode == MODE_BOUNCE_S) {
            int pos   = (int)cs_find_in_list(list, cnt, cs.old_step);
            int dir   = fw_bounce_dir ? -1 : 1;
            uint32_t r  = cs_rnd8();
            uint32_t pf = (mod2 < 128u) ? (256u - mod2) : (128u - ((mod2 - 128u) >> 1));
            uint32_t ps = pf + ((mod2 * 70u) >> 8);
            uint32_t pr = ps + ((mod2 * 48u) >> 8);
            int delta   = (r < pf) ? dir : (r < ps ? dir * 2 : (r < pr ? 0 : -dir));
            wp     = cs_reflect_step(pos, delta, (int)cnt, 1);
            chosen = list[wp];
        } else if (mode == MODE_TURING) {
            uint32_t len = cs_len_tbl[mod2 >> 5];
            if (len < 2u) len = 2u;
            if (len > cnt) len = cnt;
            cs.turing_pos = (uint8_t)((cs.turing_pos + 1u) % len);
            if (cs.turing_pos == 0u) cs.turing_flip ^= 1u;
            chosen = list[cs.turing_pos];
        } else if (mode == MODE_BROWNIAN) {
            int leap = 1 + (int)cs_rnd(mod1 < 128u ? 1u : (mod1 < 200u ? 2u : 3u));
            int dir  = (cs_rnd8() < (38u + ((mod2 * 180u) >> 8))) ? 1 : -1;
            wp       = cs_reflect_step(wp, dir * leap, (int)cnt, 0);
            chosen   = list[wp];
        } else if (mode == MODE_PENDULUM) {
            wp     = cs_reflect_step(wp, fw_bounce_dir ? -1 : 1, (int)cnt, 1);
            chosen = list[wp];
        } else if (mode == MODE_STRIDE) {
            uint32_t nxt = (uint32_t)wp + cs_stride_tbl[mod1 >> 5];
            if (nxt >= cnt) { nxt %= cnt; cs.wrap_accent = 1; }
            wp     = (int)nxt;
            chosen = list[wp];
        } else if (mode == MODE_CALLRESP) {
            uint32_t lin   = cs_find_in_list(list, cnt, step);
            uint32_t split = (mod2 < 85u) ? (cnt >> 2) : (cnt >> 1);
            if (split == 0u) split = 1u;
            int bar_form = (mod2 >= 170u);
            if (bar_form ? ((cs.loop_cnt & 3u) == 3u) : (lin >= split)) {
                cs.cr_in_resp = 1;
                if (cs_rnd8() < mod1)
                    chosen = list[cnt - 1u - (bar_form ? lin : (lin - split))];
            }
        } else if (mode == MODE_GRAVITY) {
            uint16_t wells = cs_gravity_mask(mod2) & cs_active_mask();
            if (!wells) wells = (uint16_t)(1u << list[0]);
            uint32_t ci = (uint32_t)wp;
            uint32_t ni = (ci + 1u) % cnt;
            if (cs_rnd8() < mod1) {
                uint32_t best = ni, bd = 32u, best_fwd = 0u;
                for (uint32_t i = 0; i < cnt; i++) {
                    if (!((wells >> list[i]) & 1u)) continue;
                    uint32_t fwd = (i + cnt - ci) % cnt;
                    uint32_t d   = (fwd <= (cnt >> 1)) ? fwd : (cnt - fwd);
                    if (d < bd) { bd = d; best = i; best_fwd = fwd; }
                }
                ni = (mod1 >= 216u || bd <= 1u) ? best
                   : ((best_fwd <= (cnt >> 1)) ? ni : ((ci + cnt - 1u) % cnt));
            }
            wp     = (int)ni;
            chosen = list[wp];
        } else if (mode == MODE_ARP) {
            int slen = (int)cs_scale_len();
            uint8_t arp[16];
            int8_t  degs[16];
            uint32_t an = 0;
            for (uint32_t i = 0; i < cnt; i++) {
                uint8_t s = list[i];
                if (fw_pat_notes[s] & 0x80u) {
                    int8_t d = (int8_t)cs_note_to_deg(fw_pat_notes[s], slen);
                    uint32_t j = an++;
                    while (j > 0u && degs[j - 1u] > d) {
                        arp[j] = arp[j - 1u]; degs[j] = degs[j - 1u]; j--;
                    }
                    arp[j] = s; degs[j] = d;
                }
            }
            if (an == 0u) { an = cnt; for (uint32_t i = 0; i < cnt; i++) arp[i] = list[i]; }
            uint32_t q  = mod1 >> 6;
            int two_oct = ((mod1 & 63u) >= 32u);
            if (wp >= (int)an) wp = 0;
            if (cs.old_first || cs.pat_wrapped) {
                wp = (q == 1u) ? (int)an - 1 : 0;
            } else if (!(mod2 >= 16u && cs_rnd8() < (mod2 >> 1) && cs_rnd(2u) == 0u)) {
                if (q == 3u) {
                    wp = (int)cs_rnd(an);
                    cs.arp_oct = (uint8_t)(two_oct && cs_rnd(2u));
                } else {
                    int sd = (q == 0u) ? 1 : (q == 1u ? -1 : cs.arp_dir);
                    wp += sd;
                    if (wp >= (int)an || wp < 0) {
                        if (q == 2u) {
                            cs.arp_dir = (int8_t)-sd;
                            wp = (an > 1u) ? (sd > 0 ? (int)an - 2 : 1) : 0;
                        } else {
                            wp = (sd > 0) ? 0 : (int)an - 1;
                        }
                        if (q != 2u || sd > 0)
                            cs.arp_oct = two_oct ? (cs.arp_oct ^ 1u) : 0u;
                    }
                }
            }
            chosen = arp[wp];
        } else if (mode == MODE_MICRO) {
            uint32_t w = cs_len_tbl[mod1 >> 5];
            if (w > cnt) w = cnt;
            if (++cs.micro_pos >= w) {
                cs.micro_pos = 0;
                if (cs_rnd8() < mod2) cs.micro_start = (uint8_t)cs_rnd(cnt);
            }
            chosen = list[(cs.micro_start + cs.micro_pos) % cnt];
        } else if (mode == MODE_DUAL) {
            wp = (int)(((uint32_t)wp + 1u) % cnt);
            int8_t sb = cs_dual_b_tbl[mod1 >> 5];
            cs.dual_b_pos = (sb == 0)
                ? (uint8_t)cs_rnd(cnt)
                : (uint8_t)(((int)cs.dual_b_pos + (int)sb + (int)cnt * 2) % (int)cnt);
            cs.dual_use_b = (mod2 >= 112u && mod2 <= 144u)
                ? (uint8_t)(cs.tick_idx & 1u)
                : (uint8_t)(cs_rnd8() < mod2);
            chosen = list[cs.dual_use_b ? cs.dual_b_pos : (uint32_t)wp];
        }
        }

        cs.walk_pos = (uint8_t)wp;
        cs.tick_idx++;
        fw_cur_step = (uint8_t)chosen;
        step        = chosen;
    }

#ifdef WITH_LINK_SWARM
    if (cs.step_valid && fw_step_rec == 0) {
        int poke_d = 0;
        if (ls_consume_poke_step(&poke_d) && poke_d != 0) {
            uint8_t list[16];
            uint32_t cnt = cs_active_list(list);
            int idx = (int)cs_find_in_list(list, cnt, step);
            idx = (idx + poke_d + (int)cnt) % (int)cnt;
            step        = list[idx];
            fw_cur_step = (uint8_t)step;
        }
    }
#endif

    cs.step_valid = 0;
    cs_led(layer, step, on);

    if (cs.ui_mode != CS_UI_NORMAL && fw_cur_pat != cs.shown_pat && fw_ui_view == CS_VIEW_CODE)
        cs_draw_ui_leds();
}

/* ---- 6. Step Condition, Gate Engine, Krell Timing & Ratchet Setup ---- */

void cs_play_step(void)
{
    uint32_t step = fw_cur_step;
    uint32_t mode = cs_active_mode();
#ifdef WITH_LINK_SWARM
    uint32_t mod1 = ls_eff_mod1(fw_cs_mod1);
    uint32_t mod2 = ls_eff_mod2(fw_cs_mod2);
#else
    uint32_t mod1 = fw_cs_mod1;
    uint32_t mod2 = fw_cs_mod2;
#endif

    if (fw_step_rec == 0 && step < 16u) {
        uint8_t note = fw_pat_notes[step];
#ifdef WITH_LINK_SWARM
        int forced_hocket = 0;
        if ((note & 0x80u) == 0u) {
            uint8_t hnote = 0u;
            if (ls_should_force_play(step, &hnote)) {
                fw_pat_notes[step] = hnote;
                note = hnote;
                forced_hocket = 1;
            }
        }
#endif
        if ((note & 0x80u) != 0) {
            int fire = 1;
            uint8_t cond = fw_step_cond[step];
            if (cond != 0u && cond <= 100u) {
                uint32_t pct = (uint32_t)(cond - 1u);
                fire = (pct != 0u) && (cs_rnd(100u) < pct);
            } else if (cond >= 101u && cond <= 114u) {
                uint32_t idx = (uint32_t)(cond - 101u);
                fire = ((cs.loop_cnt % cs_ab_table[idx][1]) == (uint32_t)(cs_ab_table[idx][0] - 1u));
            }

            if (fire && (mode == MODE_NORMAL || mode == MODE_PENDULUM) && mod2 >= 8u) {
                if (cs_rnd8() >= (256u - ((mod2 * 230u) >> 8))) fire = 0;
            }
            if (fire && mode == MODE_EUCLID) {
                if (!((cs_euclid_mask(mod1, mod2, 0) >> step) & 1u)) fire = 0;
            }
            if (fire && mode == MODE_KRELL && mod2 >= 32u) {
                if (cs_rnd8() < ((mod2 - 32u) >> 1)) fire = 0;
            }

            if (!fire) {
#ifdef WITH_LINK_SWARM
                ls_on_step_drop(step, note);
                if (forced_hocket) fw_pat_notes[step] = 0u;
#endif
                fw_pat_notes[step] = 0u;
                fw_play_step();
#ifdef WITH_LINK_SWARM
                if (!forced_hocket && fw_pat_notes[step] == 0u) fw_pat_notes[step] = note;
#else
                if (fw_pat_notes[step] == 0u) fw_pat_notes[step] = note;
#endif
                if (mode == MODE_KRELL) fw_step_len = 72u;
                return;
            }
        }

        fw_play_step();
#ifdef WITH_LINK_SWARM
        if (forced_hocket) fw_pat_notes[step] = 0u;
#endif

        if ((note & 0x80u) != 0) {
#ifdef WITH_LINK_SWARM
            int poke_r = ls_consume_poke_ratchet();
#else
            int poke_r = 0;
#endif
            if (mode == MODE_KRELL) {
                int slen  = (int)cs_scale_len();
                int norm  = cs_clamp((cs_note_to_deg(note, slen) * 64) / slen, -96, 96);
                int ticks = cs_clamp(72 - ((norm * ((int)mod1 - 128)) >> 7), 24, 216);
                fw_step_len = (uint8_t)ticks;
                if (mod2 >= 16u)
                    cs.krell_gate = (uint8_t)cs_clamp((ticks * (256 - (int)(mod2 >> 1))) >> 9, 8, 56);
            } else if (poke_r || (mode == MODE_RATCHET && mod1 >= 16u)) {
                if (poke_r || cs_rnd8() < (38u + ((mod1 * 218u) >> 8))) {
                    uint32_t n = poke_r ? 3u : (2u + ((mod1 * 7u) >> 8));
                    if (n > 8u) n = 8u;
                    uint32_t nn = n * n;
                    for (uint32_t k = 0; k < n; k++) {
                        uint32_t num = (mod2 < 96u) ? (k * k)
                                     : (mod2 < 160u ? (k * n) : (nn - (n - k) * (n - k)));
                        uint32_t t = (72u * num) / nn;
                        if (k > 0u && t <= cs.ratch_hits[k - 1u] + 2u)
                            t = cs.ratch_hits[k - 1u] + 3u;
                        cs.ratch_hits[k] = (uint8_t)(t > 69u ? 69u : t);
                    }
                    cs.ratch_cnt  = (uint8_t)n;
                    cs.ratch_next = 1u;
                    uint8_t h = (uint8_t)(cs.ratch_hits[1] >> 1);
                    cs.ratch_off  = h ? h : 1u;
                    cs.ratch_midi = fw_last_midi_note;
                    /* Take ownership of gate releases during ratchet bursts */
                    fw_note_source   = 0u;
                }
            }
        }
        return;
    }

    fw_play_step();
}

/* ---- 7. Pitch Transformation Hook (applies to CV AND seq_midi_out!) ---- */

void cs_seq_note_on(int oct, int key, int send_midi, uint32_t r3)
{
    uint32_t mode = cs_active_mode();
#ifdef WITH_LINK_SWARM
    uint32_t mod1 = ls_eff_mod1(fw_cs_mod1);
    uint32_t mod2 = ls_eff_mod2(fw_cs_mod2);
#else
    uint32_t mod1 = fw_cs_mod1;
    uint32_t mod2 = fw_cs_mod2;
#endif

    if (fw_step_rec == 0) {
        int slen = (int)cs_scale_len();
        int deg  = cs_to_deg(oct, key, slen);
        int set_deg = 0;

        if (mode == MODE_NORMAL || mode == MODE_BOUNCE_S) {
            oct = cs_oct_jump(oct, mod1, 0);
        } else if (mode == MODE_TURING) {
            if (!cs.turing_init) {
                for (uint32_t i = 0; i < 16u; i++) {
                    cs.turing_reg[i] = (fw_pat_notes[i] & 0x80u)
                        ? (int8_t)cs_note_to_deg(fw_pat_notes[i], slen) : 0;
                }
                cs.turing_init = 1;
            }
            uint32_t idx = cs.turing_pos & 0x0Fu;
            deg = cs.turing_reg[idx];
            if (mod1 >= 120u && mod1 <= 135u) {
                if (cs.turing_flip) deg = -deg;
            } else if (mod1 >= 16u && cs_rnd8() < mod1) {
                if (mod1 >= 230u) {
                    deg = (int)cs_rnd((uint32_t)(slen * 3)) - slen;
                } else {
                    int d = 1 + (int)cs_rnd(4u);
                    deg = cs_wrap_deg(deg + (cs_rnd(2u) ? d : -d), slen);
                }
                cs.turing_reg[idx] = (int8_t)deg;
            }
            set_deg = 1;
        } else if (mode == MODE_BROWNIAN) {
            if (mod1 >= 48u) oct = cs_oct_jump(oct, mod1 - 48u, 0);
        } else if (mode == MODE_PENDULUM) {
            int d  = (int)mod1 - 128;
            int ad = d < 0 ? -d : d;
            if (ad >= 12)
                oct = cs_oct_jump(oct, (uint32_t)(ad * 2), d > 0 ? 1 : -1);
        } else if (mode == MODE_STRIDE) {
            if (cs.wrap_accent && mod2 >= 8u && cs_rnd8() < mod2)
                oct = cs_oct_jump(oct, 255u, 1);
        } else if (mode == MODE_WOGGLE) {
            if (!cs.woggle_init) { cs.woggle_deg = (int8_t)deg; cs.woggle_init = 1; }
            if (mod1 >= 8u) {
                int ms = 1 + (int)((mod2 * (uint32_t)slen) >> 8);
                int w  = cs_wrap_deg((int)cs.woggle_deg + (int)cs_rnd((uint32_t)(ms * 2 + 1)) - ms, slen);
                cs.woggle_deg = (int8_t)w;
                deg = deg + (((w - deg) * (int)mod1) >> 8);
                set_deg = 1;
            }
        } else if (mode == MODE_CALLRESP) {
            if (cs.cr_in_resp && mod1 >= 16u) {
                if (cs_rnd8() < mod1) { deg = -deg; set_deg = 1; }
                if (mod1 >= 160u && cs_rnd8() < (mod1 - 100u)) {
                    deg += cs_rnd(2u) ? slen : -slen;
                    set_deg = 1;
                }
            }
        } else if (mode == MODE_ARP) {
            if (cs.arp_oct && oct < 2) oct++;
        } else if (mode == MODE_MARKOV) {
            if (!cs.markov_init || (mod2 >= 240u && fw_motion_step == 0u) ||
                (mod2 >= 16u && cs_rnd8() < (mod2 >> 2))) {
                cs.markov_deg = cs.markov_prev = (int8_t)deg;
                cs.markov_init = 1;
            } else {
                int diff = deg - (int)cs.markov_prev;
                cs.markov_prev = (int8_t)deg;
                if (mod1 >= 32u && cs_rnd8() < mod1)
                    diff = cs_rnd(2u) ? -diff : (diff + (cs_rnd(2u) ? 1 : -1));
                cs.markov_deg = (int8_t)cs_wrap_deg((int)cs.markov_deg + diff, slen);
            }
            deg = cs.markov_deg;
            set_deg = 1;
        } else if (mode == MODE_DUAL) {
            if (cs.dual_use_b && mod2 >= 144u && oct < 2) oct++;
        }

        if (set_deg)
            cs_from_deg(deg, slen, &oct, &key);
#ifdef WITH_LINK_SWARM
        if (ls_transform_note(&oct, &key, send_midi, r3))
            return;
#endif
    }

    cs_next_set_note(oct, key, send_midi, r3);
}

/* ---- 8. Sub-tick Hook (Ratchet / Bouncing Ball & Krell Gate) ---- */

void cs_subtick(void)
{
    fw_motion_interp();
    uint8_t st = fw_subtick;

    if (cs.krell_gate != 0u && st == cs.krell_gate) {
        cs.krell_gate = 0u;
        if (fw_note_source == 1u) {
            fw_note_source = 0u;
            cs_gate_midi_off();
        }
    }

    if (cs.ratch_cnt > 1u) {
        if (cs.ratch_off != 0u && st >= cs.ratch_off) {
            cs.ratch_off = 0u;
            cs_gate_midi_off();
        }
        if (cs.ratch_next < cs.ratch_cnt && st >= cs.ratch_hits[cs.ratch_next]) {
            uint8_t idx = cs.ratch_next++;
            fw_gate_trigger();
            if (cs.ratch_midi != 0xFFu) {
                fw_midi_note_on(cs.ratch_midi);
                fw_last_midi_note = cs.ratch_midi;
            }
            uint8_t nt  = (cs.ratch_next < cs.ratch_cnt) ? cs.ratch_hits[cs.ratch_next] : 71u;
            uint8_t mid = (uint8_t)((cs.ratch_hits[idx] + nt) >> 1);
            cs.ratch_off = (mid <= st) ? (uint8_t)(st + 1u) : mid;
        }
    }
}

/* ---- 9. 1ms Tick & Clear All ---- */

void cs_ms_tick(void)
{
    fw_ms_tick();
#ifdef WITH_LINK_SWARM
    ls_on_ms_tick();
#endif
    if (cs.edit_led_ms != 0u && --cs.edit_led_ms == 0u) {
        if ((cs.ui_mode == CS_UI_STEP_EDIT || cs.ui_mode == CS_UI_MODE_PICK) && fw_ui_view == CS_VIEW_CODE &&
            (fw_btn_held & (FW_BTN_FUNC | FW_BTN_MEM)) == 0u && fw_touch_held == 0u) {
            cs_draw_ui_leds();
        }
    }
    if (fw_playing == 0) {
        if ((cs.preview_ms != 0 && --cs.preview_ms == 0) || cs.ratch_cnt > 1u) {
            cs.ratch_cnt = 0;
            cs_gate_midi_off();
        }
    }
}

void cs_clear_all(void)
{
    uint32_t keep_rvb = FW_U32(0x2000e0ecu);
    volatile uint32_t *tail = &FW_U32(0x2000e3b4u);
    uint32_t k0 = tail[0];
#ifdef WITH_LINK_SWARM
    uint32_t k1 = tail[1];
    uint32_t k2 = tail[2];
#endif
    cs_next_clear_all();
    for (uint32_t i = 0; i < 16u; i++) {
        fw_step_cond[i]  = 0u;
        cs.saved_note[i] = 0u;
    }
    FW_U32(0x2000e0ecu) = keep_rvb;
    tail[0] = k0;
#ifdef WITH_LINK_SWARM
    tail[1] = k1;
    tail[2] = k2;
#endif
    cs_reset_runtime();
    if (cs.ui_mode != CS_UI_NORMAL && fw_ui_view == CS_VIEW_CODE)
        cs_draw_ui_leds();
}
