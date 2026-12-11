/*
 * Step Edit Mode with per-step scale-honouring pitch, trigger probability
 * (0-100%), and Elektron-style A:B trig conditions (1:2..8:8).
 *
 * Entry / Exit (keeps normal REC and stock FUNC+REC 100% intact):
 *   - Hold MEMORY + press REC to toggle Step Edit Mode on/off (works both
 *     while stopped and while playing).
 *   - Cleanly tapping FUNC (without turning LPG2/TIME or pressing FUNC+step)
 *     also exits Step Edit Mode.
 *
 * Controls inside Step Edit Mode (REC blinks; solid step LEDs = steps with
 * notes; blinking step LED = currently selected step; playhead sweeps when
 * playing):
 *   - Tap step 1..16           : select step for editing (previews note if stopped).
 *   - Press REC                : toggle note ON / rest on the selected step.
 *   - Press PLAY               : play / stop audition loop while staying in Step Edit.
 *   - Hold FUNC + LPG2 CUTOFF  : set selected step's note across 3 octaves of
 *                                the active scale & tonic (previews note when
 *                                stopped; LEDs 1-3 = octave, blinking LED 4-15 = key).
 *   - Hold FUNC + EG2 TIME     : set selected step's probability or A:B condition:
 *                                  * 0..50% knob  : 0%..100% probability (12 o'clock
 *                                                   snaps to 100% = always; LEDs 1-16 bar)
 *                                  * 50..100% knob: 1:2, 2:2, 1:4..4:4, 1:8..8:8
 *                                                   (blinking LED A on 1-8 + solid B LEDs
 *                                                   on 9-16: 9-10=:2, 9-12=:4, 9-16=:8)
 *
 * Per-step conditions are stored in 16 unused bytes of the 0x300-byte pattern
 * struct (+0x2E0..+0x2EF = 0x2000e3a4..0x2000e3b3), so they are automatically
 * preserved per pattern in flash (FUNC+MEMORY) and across pattern chains.
 * Value 0 = 100% always trigger (100% backwards-compatible with stock patterns).
 */
#include "fw.h"

#define SE_VIEW_CODE      0x26u
#define SE_PREVIEW_MS     140u
#define SE_DEFAULT_NOTE   (0x80u | (4u << 4) | 3u) /* oct 0, key 3 = scale tonic */

/* Chained call targets resolved by tools/patch.py via --defsym */
extern void se_next_toggle_rec(void);
extern void se_next_knob_set_param(int id, uint32_t val, int send_cc);
extern void se_next_pre_step(void);
extern void se_next_load_pat(uint32_t pat);
extern void se_next_post_step(int layer, uint32_t step, int on);
extern void se_next_clear_all(void);

/* 14 power-of-two A:B trig conditions (codes 101..114) */
static const uint8_t se_ab_table[14][2] = {
    {1, 2}, {2, 2},
    {1, 4}, {2, 4}, {3, 4}, {4, 4},
    {1, 8}, {2, 8}, {3, 8}, {4, 8}, {5, 8}, {6, 8}, {7, 8}, {8, 8},
};

/* Zero-initialized .bss state in PRAM */
static uint32_t se_loop_cnt;
static uint16_t se_preview_ms;
static uint16_t se_edit_led_ms;
static uint16_t se_catch_target[2];
static uint8_t  se_catch_locked[2];
static int8_t   se_catch_side[2];
static uint8_t  se_active;
static uint8_t  se_step;
static uint8_t  se_func_used;
static uint8_t  se_came_from_func;
static uint8_t  se_last_note;
static uint8_t  se_last_note_idx;
static uint8_t  se_old_first;
static uint8_t  se_old_mstep;
static uint8_t  se_old_bdir;
static uint8_t  se_pat_wrapped;
static uint8_t  se_shown_pat;

static void se_flush_if_chained(void)
{
    uint32_t cur = fw_cur_pat;
    if (fw_chain_mask != 0 && cur < 16u && ((fw_chain_mask >> cur) & 1u))
        fw_memcpy(fw_pat_slots + cur * FW_PAT_SIZE, fw_cur_pat_buf, FW_PAT_SIZE);
}

static void se_stop_preview(void)
{
    if (se_preview_ms != 0) {
        se_preview_ms = 0;
        if (fw_playing == 0) {
            fw_gate_release();
            if (fw_last_midi_note != 0xFFu) {
                fw_midi_note_off(fw_last_midi_note);
                fw_last_midi_note = 0xFFu;
            }
        }
    }
}

static void se_preview_note(int oct, int key)
{
    if (fw_playing != 0)
        return;
    if (fw_last_midi_note != 0xFFu) {
        fw_midi_note_off(fw_last_midi_note);
        fw_last_midi_note = 0xFFu;
    }
    fw_set_note(oct, key, 1, 0);
    fw_update_vco2(0);
    fw_gate_trigger();
    se_preview_ms = SE_PREVIEW_MS;
}

static void se_draw_step_leds(void)
{
    uint16_t notes_mask = 0;
    for (uint32_t i = 0; i < 16u; i++) {
        if (fw_pat_notes[i] & 0x80u)
            notes_mask |= (uint16_t)(1u << i);
    }
    fw_ui_led_view = SE_VIEW_CODE;
    se_shown_pat   = fw_cur_pat;
    fw_led_set_mask(0, 0, notes_mask);
    fw_led_set_mask(2, 0, (uint16_t)(1u << (se_step & 0x0Fu)));
    fw_led_set(2, 0x25u, 1); /* REC LED blinks in Step Edit Mode */
    if (fw_playing != 0 && fw_cur_step < 16u)
        fw_led_set(1, fw_cur_step, 1);
}

static void se_exit(int pop_view)
{
    se_active         = 0;
    se_func_used      = 0;
    se_came_from_func = 0;
    se_edit_led_ms    = 0;
    se_stop_preview();
    se_flush_if_chained();
    fw_led_set(2, 0x25u, 0);
    fw_led_set_mask(2, 0, 0);
    if (pop_view)
        fw_view_pop((int)SE_VIEW_CODE);
}

/* ---- 1. Entry / exit via MEMORY + REC, note toggle via REC ---- */

void se_toggle_rec(void)
{
    if (fw_btn_held & FW_BTN_MEM) {
        if (!se_active) {
            if (fw_rec_armed != 0)
                se_next_toggle_rec();
            fw_mem_btn(0, 1);
            fw_kbd_release();
            fw_close_modals();
            se_active         = 1;
            se_step           = (fw_cur_step < 16u) ? fw_cur_step : 0u;
            se_func_used      = 0;
            se_came_from_func = 0;
            se_last_note_idx  = 0xFFu;
            fw_view_push((int)SE_VIEW_CODE);
        } else {
            se_exit(1);
            fw_mem_btn(0, 1);
        }
        return;
    }

    if (se_active) {
        uint32_t s = se_step & 0x0Fu;
        uint8_t cur = fw_pat_notes[s];
        uint16_t bit = (uint16_t)(1u << s);
        if (cur & 0x80u) {
            se_last_note     = cur;
            fw_pat_notes[s]  = 0u;
            fw_ties_fwd     &= (uint16_t)~bit;
            fw_ties_rev     &= (uint16_t)~bit;
        } else {
            uint8_t n = (se_last_note & 0x80u) ? se_last_note : SE_DEFAULT_NOTE;
            fw_pat_notes[s] = n;
            fw_ties_fwd    &= (uint16_t)~bit;
            fw_ties_rev    &= (uint16_t)~bit;
        }
        se_stop_preview();
        se_edit_led_ms = 0;
        se_flush_if_chained();
        se_draw_step_leds();
        return;
    }

    se_next_toggle_rec();
}

/* ---- 2. Modal stack & button hooks ---- */

void se_on_func_press(void)
{
    if (se_active) {
        se_func_used      = 0;
        se_came_from_func = 1;
        return;
    }
    fw_close_modals();
}

void se_on_close_modals(void)
{
    if (se_active)
        se_exit(0);
    fw_close_modals();
}

void se_on_func_step(uint32_t mask)
{
    if (se_active)
        se_func_used = 1;
    fw_func_step_btn(mask);
}

void se_view_led_update(uint32_t view)
{
    if (!se_active) {
        fw_view_leds(view);
        return;
    }
    /* Note: 0x08010bfc stores the actual active view into fw_ui_view BEFORE
     * calling 0x08010c36, while passing the underlying stack-2 view (0x26) in
     * r0 when fw_ui_view == 0x13 (FUNC held). Always dispatch on fw_ui_view. */
    uint32_t cur = fw_ui_view;
    if (cur == 0x13u) {
        /* Holding FUNC inside Step Edit Mode: clear step blink while FUNC LEDs show */
        fw_led_set_mask(2, 0, 0);
        return;
    }
    if (cur == 0x14u) {
        /* Holding MEMORY inside Step Edit Mode (exit combo or pattern switch):
         * flush any chain edits and clear step blink so MEMORY LEDs show cleanly. */
        se_flush_if_chained();
        fw_led_set_mask(2, 0, 0);
        fw_view_leds(view);
        return;
    }
    if (cur == SE_VIEW_CODE) {
        if (se_came_from_func) {
            se_came_from_func = 0;
            if (!se_func_used) {
                se_exit(1);
                return;
            }
            se_func_used = 0;
        }
        se_draw_step_leds();
        return;
    }
    fw_view_leds(view);
}

void se_on_step_tap(uint32_t mask)
{
    if (!se_active) {
        fw_active_tap(mask);
        return;
    }
    for (uint32_t s = 0; s < 16u; s++) {
        if ((mask >> s) & 1u) {
            se_step          = (uint8_t)s;
            se_last_note_idx = 0xFFu;
            se_edit_led_ms   = 0;
            uint8_t n = fw_pat_notes[s];
            if (n & 0x80u) {
                se_last_note = n;
                se_preview_note((int)((n & 0x7Fu) >> 4) - 4, (int)(n & 0x0Fu));
            } else {
                se_stop_preview();
            }
            se_draw_step_leds();
            return;
        }
    }
}

/* ---- 3. FUNC + LPG2 (scale-honouring note) & FUNC + TIME (prob / A:B) ---- */

static uint8_t se_encode_cond(uint32_t val)
{
    if (val < 512u) {
        if (val < 16u)
            return 1u;   /* 0% (never) */
        if (val >= 496u)
            return 0u;   /* 100% (always, 12 o'clock detent) */
        uint32_t pct = ((val - 16u) * 100u) / 480u;
        return (pct >= 100u) ? 0u : (uint8_t)(pct + 1u);
    }
    uint32_t idx = ((val - 512u) * 14u) / 512u;
    if (idx > 13u)
        idx = 13u;
    return (uint8_t)(101u + idx);
}

static void se_show_cond_leds(uint8_t cond)
{
    if (cond == 0u || cond <= 100u) {
        uint32_t pct = (cond == 0u) ? 100u : (uint32_t)(cond - 1u);
        uint32_t n   = (pct * 16u + 50u) / 100u;
        uint16_t bar = (n == 0u) ? 0u : (uint16_t)((1u << n) - 1u);
        fw_led_set_mask(0, 0, bar);
        fw_led_set_mask(2, 0, 0);
        return;
    }
    if (cond <= 114u) {
        uint32_t idx    = (uint32_t)(cond - 101u);
        uint32_t a      = se_ab_table[idx][0];
        uint32_t b      = se_ab_table[idx][1];
        uint16_t b_mask = (uint16_t)(((1u << b) - 1u) << 8);
        uint16_t a_mask = (uint16_t)(1u << (a - 1u));
        fw_led_set_mask(0, 0, b_mask);
        fw_led_set_mask(2, 0, a_mask);
    }
}

void se_knob_set_param(int id, uint32_t val, int send_cc)
{
    int k = (id == FW_PARAM_TIME) ? 0 : (id == FW_PARAM_LPG2 ? 1 : -1);
    if (k >= 0) {
        if (se_active && (fw_btn_held & FW_BTN_MEM) == 0u) {
            if (!se_catch_locked[k]) {
                se_catch_locked[k] = 1u;
                se_catch_target[k] = (uint16_t)(fw_param_val(id) & 0x3FFu);
            }
            int d = (int)val - (int)se_catch_target[k];
            se_catch_side[k] = (int8_t)((d > 0) - (d < 0));

            if (fw_btn_held & FW_BTN_FUNC) {
                se_func_used   = 1;
                se_edit_led_ms = 0;
            } else {
                se_edit_led_ms = 900u;
            }

            if (id == FW_PARAM_LPG2) {
                uint32_t scale = fw_scale;
                uint32_t slen  = (scale < 14u) ? fw_scale_lens[scale] : 12u;
                if (slen == 0u || slen > 12u)
                    slen = 12u;

                /* 3 octaves (-1, 0, +1) strictly across the active scale's degrees */
                uint32_t total = slen * 3u;
                uint32_t idx   = (val * total) >> 10;
                if (idx >= total)
                    idx = total - 1u;

                int oct      = (int)(idx / slen) - 1;
                int key      = 3 + (int)(idx % slen);
                uint8_t note = (uint8_t)(0x80u | ((uint32_t)(oct + 4) << 4) | ((uint32_t)key & 0x0Fu));
                uint32_t s   = se_step & 0x0Fu;
                uint16_t bit = (uint16_t)(1u << s);

                fw_pat_notes[s]  = note;
                fw_ties_fwd     &= (uint16_t)~bit;
                fw_ties_rev     &= (uint16_t)~bit;
                se_last_note     = note;

                if (idx != se_last_note_idx) {
                    se_last_note_idx = (uint8_t)idx;
                    se_preview_note(oct, key);
                }
                /* Visual feedback: LEDs 1..3 = octave (-1/0/+1), blinking LED 4..15 = scale key */
                fw_led_set_mask(0, 0, (uint16_t)(1u << (uint32_t)(oct + 1)));
                fw_led_set_mask(2, 0, (uint16_t)(1u << (uint32_t)key));
                se_flush_if_chained();
                return;
            }

            uint8_t cond = se_encode_cond(val);
            fw_step_cond[se_step & 0x0Fu] = cond;
            se_show_cond_leds(cond);
            se_flush_if_chained();
            return;
        }

        if (se_catch_locked[k]) {
            uint16_t live = (uint16_t)(fw_param_val(id) & 0x3FFu);
            if (live != se_catch_target[k]) {
                se_catch_target[k] = live;
                se_catch_side[k]   = 0;
            }
            int d  = (int)val - (int)se_catch_target[k];
            int ad = (d < 0) ? -d : d;
            int s  = (d > 0) - (d < 0);
            if (ad <= 10 || (se_catch_side[k] != 0 && s != se_catch_side[k])) {
                se_catch_locked[k] = 0u;
            } else {
                if (se_catch_side[k] == 0)
                    se_catch_side[k] = (int8_t)s;
                return;
            }
        }
    }

    se_next_knob_set_param(id, val, send_cc);
}

/* ---- 4. Loop counter & playback probability / A:B condition engine ---- */

void se_pre_step(void)
{
    se_preview_ms  = 0;
    se_old_first   = fw_seq_first_step;
    se_old_mstep   = fw_motion_step;
    se_old_bdir    = fw_bounce_dir;
    se_pat_wrapped = 0;
    if (se_old_first != 0)
        se_loop_cnt = 0;
    se_next_pre_step();
}

void se_chain_load_pat(uint32_t pat)
{
    if (fw_pending_pat != 0xFFu) {
        /* Brand-new pattern chain queued while playing: restart loop counter */
        se_loop_cnt = 0;
    } else {
        se_flush_if_chained();
        if (fw_chain_mask != 0 && pat == fw_chain_first)
            se_loop_cnt++;
    }
    se_pat_wrapped = 1;
    se_next_load_pat(pat);
    if (se_active && fw_ui_view == SE_VIEW_CODE)
        se_draw_step_leds();
}

void se_post_step(int layer, uint32_t step, int on)
{
    se_next_post_step(layer, step, on);
    if (!se_old_first && !se_pat_wrapped && fw_chain_mask == 0) {
        if ((fw_seq_flags & (FW_SEQ_BOUNCE | FW_SEQ_STOCH)) == FW_SEQ_BOUNCE) {
            if (se_old_bdir != 0 && fw_bounce_dir == 0)
                se_loop_cnt++;
        } else if (fw_motion_step <= se_old_mstep) {
            se_loop_cnt++;
        }
    }
    if (se_active && fw_cur_pat != se_shown_pat && fw_ui_view == SE_VIEW_CODE)
        se_draw_step_leds();
}

static int se_eval_cond(uint8_t cond)
{
    if (cond == 0u || cond > 114u)
        return 1;
    if (cond <= 100u) {
        uint32_t pct = (uint32_t)(cond - 1u);
        if (pct == 0u)
            return 0;
        return fw_rand(100u) < pct;
    }
    uint32_t idx = (uint32_t)(cond - 101u);
    uint32_t a   = se_ab_table[idx][0];
    uint32_t b   = se_ab_table[idx][1];
    return (se_loop_cnt % b) == (a - 1u);
}

void se_play_step(void)
{
    uint32_t step = fw_cur_step;
    if (fw_step_rec == 0 && step < 16u) {
        uint8_t note = fw_pat_notes[step];
        if ((note & 0x80u) != 0 && !se_eval_cond(fw_step_cond[step])) {
            fw_pat_notes[step] = 0u;
            fw_play_step();
            if (fw_pat_notes[step] == 0u)
                fw_pat_notes[step] = note;
            return;
        }
    }
    fw_play_step();
}

void se_ms_tick(void)
{
    fw_ms_tick();
    if (se_edit_led_ms != 0u && --se_edit_led_ms == 0u) {
        if (se_active && fw_ui_view == SE_VIEW_CODE &&
            (fw_btn_held & (FW_BTN_FUNC | FW_BTN_MEM)) == 0u) {
            se_draw_step_leds();
        }
    }
    if (se_preview_ms != 0 && --se_preview_ms == 0) {
        if (fw_playing == 0) {
            fw_gate_release();
            if (fw_last_midi_note != 0xFFu) {
                fw_midi_note_off(fw_last_midi_note);
                fw_last_midi_note = 0xFFu;
            }
        }
    }
}

void se_clear_all(void)
{
    se_next_clear_all();
    for (uint32_t i = 0; i < 16u; i++)
        fw_step_cond[i] = 0u;
    if (se_active && !(fw_btn_held & FW_BTN_FUNC))
        se_draw_step_leds();
}
