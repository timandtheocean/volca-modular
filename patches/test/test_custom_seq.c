/* Host-side simulation of patches/custom_seq.c.
 * Tests UI cycle (Normal -> Step Edit -> Mode Picker -> Normal), REC & MEMORY
 * blink LEDs, hold-step p-locks, Catch Mode soft-takeover on LPG2 & SPACE OUT,
 * and ALL 16 generative playback modes (including Krell timing & Ratchet bursts).
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ---- stub firmware interface ---- */
#define FW_H

#define FW_PAT_SIZE    0x300u
#define FW_BTN_FUNC    0x80u
#define FW_BTN_MEM     0x40u
#define FW_SEQ_BOUNCE  0x0400u
#define FW_SEQ_STOCH   0x0800u
#define FW_PARAM_TIME  6
#define FW_PARAM_LPG1  7
#define FW_PARAM_LPG2  8
#define FW_PARAM_SPACE 9

static uint8_t  fw_pat_slots[16 * FW_PAT_SIZE];
static uint8_t  fw_cur_pat_buf[FW_PAT_SIZE];
static uint8_t  fw_btn_held;
static uint8_t  fw_ui_view;
static uint16_t fw_func_leds;
static uint16_t fw_touch_held;
static uint8_t  fw_cur_step;
static uint8_t  fw_step_rec;
static uint8_t  fw_bounce_dir;
static uint16_t fw_chain_mask;
static uint8_t  fw_cur_pat;
static uint8_t  fw_pending_pat = 0xFFu;
static uint8_t  fw_last_midi_note = 0xFFu;
static uint8_t  fw_note_source;
static uint8_t  fw_rec_armed;
static uint8_t  fw_playing;
static uint8_t  fw_subtick;
static uint8_t  fw_ui_led_view;
static uint8_t  fw_motion_step;
static uint8_t  fw_seq_first_step;
static uint8_t  fw_step_len = 72u;
static uint8_t  fw_chain_first;
static uint32_t fw_param_live[10];

#define fw_param_val(id)  (fw_param_live[(uint32_t)(id)])
#define fw_pat_notes      (fw_cur_pat_buf + 0x18u)
#define fw_rvb_preset     (*(uint8_t  *)(fw_cur_pat_buf + 0x28u))
#define fw_rvb_decay      (*(uint8_t  *)(fw_cur_pat_buf + 0x29u))
#define fw_rvb_drive      (*(uint8_t  *)(fw_cur_pat_buf + 0x2Au))
#define fw_rvb_flags      (*(uint8_t  *)(fw_cur_pat_buf + 0x2Bu))
#define fw_active_steps   (*(uint16_t *)(fw_cur_pat_buf + 0x30u))
#define fw_ties_fwd       (*(uint16_t *)(fw_cur_pat_buf + 0x34u))
#define fw_ties_rev       (*(uint16_t *)(fw_cur_pat_buf + 0x36u))
#define fw_seq_flags      (*(uint16_t *)(fw_cur_pat_buf + 0x38u))
#define fw_scale          (*(uint8_t  *)(fw_cur_pat_buf + 0x3Cu))
#define fw_tonic          (*(uint8_t  *)(fw_cur_pat_buf + 0x3Du))
#define fw_step_cond      (fw_cur_pat_buf + 0x2E0u)
#define fw_cs_mode        (*(uint8_t  *)(fw_cur_pat_buf + 0x2F0u))
#define fw_cs_mod1        (*(uint8_t  *)(fw_cur_pat_buf + 0x2F1u))
#define fw_cs_mod2        (*(uint8_t  *)(fw_cur_pat_buf + 0x2F2u))
#define fw_cs_flags       (*(uint8_t  *)(fw_cur_pat_buf + 0x2F3u))

/* For cs_clear_all's 32-bit word save/restore */
#define FW_U32(addr) (*(uint32_t *)(fw_cur_pat_buf + ((addr) - 0x2000e0c4u)))

static const uint8_t fw_scale_lens[14] = {
    12, 7, 7, 7, 7, 7, 7, 7, 5, 5, 5, 5, 5, 12
};

/* LEDs & call trackers */
static uint16_t led_mask[4];
static uint8_t  led_rec_blink;
static uint8_t  led_mem_blink;
static uint8_t  led_mem_solid;

static int gate_trig_calls;
static int gate_rel_calls;
static int midi_on_calls;
static int midi_off_calls;
static int next_knob_calls;
static int next_knob_id;
static uint32_t next_knob_val;
static int next_rec_calls;
static int next_clear_calls;
static int note_on_calls;
static int last_note_oct;
static int last_note_key;
static int step_sounded;
static int step_skipped;

/* Exact model of stock 2-stack modal manager */
static uint8_t stack1[8], stack1_len;
static uint8_t stack2[8], stack2_len;

void cs_view_led_update(uint32_t view);
void cs_seq_note_on(int oct, int key, int send_midi, uint32_t r3);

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
        if (on) led_mask[layer] |= (uint16_t)(1u << led);
        else    led_mask[layer] &= (uint16_t)~(1u << led);
    }
    if (layer == 2 && led == 0x25u) led_rec_blink = (uint8_t)(on ? 1 : 0);
    if (layer == 2 && led == 0x26u) led_mem_blink = (uint8_t)(on ? 1 : 0);
    if (layer == 0 && led == 0x26u) led_mem_solid = (uint8_t)(on ? 1 : 0);
}

static void fw_led_set_mask(int layer, uint32_t unused, uint16_t mask)
{
    (void)unused;
    if (layer >= 0 && layer < 4) led_mask[layer] = mask;
}

static int view_is_kbd(uint32_t v) { return (v == 0u || v == 0x13u || v == 0x27u || v == 0x28u); }

static int stock_refresh_view(int req)
{
    uint8_t old_v = fw_ui_view;
    uint8_t top2  = stack2_len ? stack2[stack2_len - 1u] : 0u;
    uint8_t new_v = (req == 0xFF) ? (stack1_len ? stack1[stack1_len - 1u] : top2) : (uint8_t)req;
    if ((fw_btn_held & FW_BTN_FUNC) && new_v == 0x14u) new_v = 0x24u;
    fw_ui_view = new_v;
    uint32_t r0 = (new_v == 0x13u) ? (uint32_t)top2 : (uint32_t)new_v;
    cs_view_led_update(r0);
    if (!view_is_kbd(old_v) && view_is_kbd(new_v))
        fw_led_set_mask(0, 1, fw_func_leds);
    return new_v;
}

static int fw_view_push(int view)
{
    if (view == 0x13 || view == 0x14 || view == 0x27) {
        stack1_len = stack_rm(stack1, stack1_len, (uint8_t)view);
        stack1[stack1_len++] = (uint8_t)view;
    } else {
        stack2_len = stack_rm(stack2, stack2_len, (uint8_t)view);
        stack2[stack2_len++] = (uint8_t)view;
    }
    return stock_refresh_view(view);
}

static void fw_view_pop(int view)
{
    if (view == 0x13 || view == 0x14 || view == 0x27)
        stack1_len = stack_rm(stack1, stack1_len, (uint8_t)view);
    else
        stack2_len = stack_rm(stack2, stack2_len, (uint8_t)view);
    stock_refresh_view(0xFF);
}

static void fw_close_modals(void)
{
    static const uint8_t m[] = {0x27, 0x26, 0x28, 0x29, 0x2a, 0x2b};
    for (uint32_t i = 0; i < sizeof(m); i++) stack2_len = stack_rm(stack2, stack2_len, m[i]);
    if (stack1_len == 0 && stack2_len == 0) fw_ui_view = 0;
}

static void fw_mem_btn(int press, int cancel)
{
    (void)cancel;
    if (press) {
        fw_btn_held |= FW_BTN_MEM;
        fw_led_set(0, 0x26u, 1);
        fw_view_push(0x14);
    } else if (fw_btn_held & FW_BTN_MEM) {
        fw_btn_held &= (uint8_t)~FW_BTN_MEM;
        fw_led_set(0, 0x26u, 0);
        fw_view_pop(0x14);
    }
}

static void fw_view_leds(uint32_t view)
{
    if (fw_ui_led_view == view) return;
    if (view == 0u)    { led_mask[0] = fw_func_leds; led_mask[2] = 0; }
    if (view == 0x14u) { led_mask[0] = (uint16_t)(1u << fw_cur_pat); }
    fw_ui_led_view = (uint8_t)view;
}

static void fw_memcpy(void *d, const void *s, uint32_t n) { memcpy(d, s, n); }
static void fw_func_step_btn(uint32_t m) { (void)m; }
static void fw_active_tap(uint32_t m) { (void)m; }
static void fw_kbd_release(void) {}
static void fw_gate_trigger(void) { gate_trig_calls++; }
static void fw_gate_release(void) { gate_rel_calls++; }
static void fw_update_vco2(int m) { (void)m; }
static void fw_motion_interp(void) {}
static void fw_ms_tick(void) {}

static void fw_midi_note_on(uint32_t n)  { (void)n; midi_on_calls++; }
static void fw_midi_note_off(uint32_t n) { (void)n; midi_off_calls++; }

static void fw_set_note(int oct, int key, int send_midi, uint32_t r3)
{
    (void)r3;
    note_on_calls++;
    last_note_oct = oct;
    last_note_key = key;
    if (send_midi) {
        fw_last_midi_note = (uint8_t)(60 + oct * 12 + (key - 3));
        midi_on_calls++;
    }
}

static void fw_play_step(void)
{
    uint8_t n = fw_pat_notes[fw_cur_step];
    if (n & 0x80u) {
        step_sounded++;
        int oct = (int)((n & 0x7Fu) >> 4) - 4;
        int key = (int)(n & 0x0Fu);
        cs_seq_note_on(oct, key, 1, 0); /* includes seq_midi_out */
        fw_gate_trigger();
        fw_note_source = 1u;
    } else {
        step_skipped++;
        if (fw_note_source == 1u) {
            fw_gate_release();
            fw_note_source = 0u;
        }
    }
}

static uint32_t rng = 0xCAFEBABEu;
static uint32_t fw_rand(uint32_t range)
{
    uint32_t x = rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    rng = x;
    return range ? (x % range) : x;
}

void cs_next_toggle_rec(void) { next_rec_calls++; fw_rec_armed = (uint8_t)!fw_rec_armed; }
uint32_t cs_next_func_play(void) { return 0u; }
uint32_t cs_next_func_rec(void) { return 0u; }
void cs_next_save_pat(uint32_t pat) { (void)pat; }
void cs_next_knob_set_param(int id, uint32_t val, int send_cc)
{
    (void)send_cc;
    next_knob_calls++;
    next_knob_id  = id;
    next_knob_val = val;
    if ((unsigned)id < 10u) fw_param_live[id] = val;
}
void cs_next_pre_step(void) {}
void cs_next_load_pat(uint32_t pat)
{
    if (pat < 16u) {
        memcpy(fw_cur_pat_buf, fw_pat_slots + pat * FW_PAT_SIZE, FW_PAT_SIZE);
        fw_cur_pat = (uint8_t)pat;
    }
    fw_pending_pat = 0xFFu;
}
void cs_next_set_note(int oct, int key, int send_midi, uint32_t r3)
{
    fw_set_note(oct, key, send_midi, r3);
}
void cs_next_clear_all(void)
{
    next_clear_calls++;
    memset(fw_cur_pat_buf, 0, FW_PAT_SIZE);
}

/* Include the real patch under test */
#include "../custom_seq.c"

/* ---- Helpers ---- */
static uint8_t pack_note(int oct, int key)
{
    return (uint8_t)(0x80u | ((uint32_t)(oct + 4) << 4) | ((uint32_t)key & 0x0Fu));
}

static void reset_all(void)
{
    memset(fw_pat_slots, 0, sizeof(fw_pat_slots));
    memset(fw_cur_pat_buf, 0, sizeof(fw_cur_pat_buf));
    memset(fw_param_live, 0, sizeof(fw_param_live));
    memset(&cs, 0, sizeof(cs));
    fw_btn_held = 0; fw_ui_view = 0; fw_func_leds = 0x1000u; fw_touch_held = 0;
    fw_cur_step = 0; fw_step_rec = 0; fw_bounce_dir = 0; fw_chain_mask = 0;
    fw_cur_pat = 0; fw_pending_pat = 0xFFu; fw_last_midi_note = 0xFFu;
    fw_note_source = 0; fw_rec_armed = 0; fw_playing = 0; fw_subtick = 0;
    fw_ui_led_view = 0; fw_motion_step = 0; fw_seq_first_step = 0;
    fw_step_len = 72u; fw_chain_first = 0;
    memset(led_mask, 0, sizeof(led_mask));
    led_rec_blink = led_mem_blink = led_mem_solid = 0;
    stack1_len = stack2_len = 0;
    gate_trig_calls = gate_rel_calls = midi_on_calls = midi_off_calls = 0;
    next_knob_calls = next_rec_calls = next_clear_calls = note_on_calls = 0;
    step_sounded = step_skipped = 0;
    rng = 0xCAFEBABEu;
}

static void press_func(void)   { fw_btn_held |= FW_BTN_FUNC; cs_on_func_press(); fw_view_push(0x13); }
static void release_func(void) { fw_btn_held &= (uint8_t)~FW_BTN_FUNC; fw_view_pop(0x13); }
static void mem_rec(void)      { fw_mem_btn(1, 0); cs_toggle_rec(); fw_mem_btn(0, 0); }

static void fill_scale_pat(uint8_t sc)
{
    fw_scale = sc;
    uint32_t sl = fw_scale_lens[sc];
    for (uint32_t i = 0; i < 16u; i++)
        fw_pat_notes[i] = pack_note((int)(i / sl) - 1, 3 + (int)(i % sl));
}

/* Simulate one sequencer step tick (normal linear stock pre-calculation + cs hooks) */
static void run_step(uint32_t stock_lin_step, int first)
{
    fw_seq_first_step = (uint8_t)first;
    cs_pre_step();
    fw_cur_step       = (uint8_t)stock_lin_step;
    fw_motion_step    = (uint8_t)stock_lin_step;
    fw_seq_first_step = 0;
    cs_post_step(1, stock_lin_step, 1);
    cs_play_step();
}

/* ---- 1. UI cycle, REC & MEMORY LEDs, Direct Step Edit Knobs, [MEM] Space Out, Catch Mode ---- */
static void test_ui_plocks_and_catch_mode(void)
{
    reset_all();
    fw_pat_notes[0] = pack_note(0, 3);
    fw_pat_notes[4] = pack_note(0, 5);
    fw_param_live[FW_PARAM_TIME]  = 300u; /* real TIME sound = 300 */
    fw_param_live[FW_PARAM_LPG2]  = 200u; /* real LPG2 sound = 200 */
    fw_param_live[FW_PARAM_SPACE] = 100u; /* real Reverb sound = 100 (10%) */

    /* 1st MEMORY+REC -> Step Edit: REC blinks, MEMORY OFF */
    mem_rec();
    assert(cs.ui_mode == CS_UI_STEP_EDIT);
    assert(led_rec_blink == 1 && led_mem_blink == 0 && led_mem_solid == 0);
    assert(led_mask[0] == ((1u << 0) | (1u << 4)));

    /* Tap step 6 to select it (NO hold-step and NO FUNC needed!) */
    cs_on_step_tap(1u << 6);
    assert(cs.step == 6);
    assert(fw_touch_held == 0 && fw_btn_held == 0);

    /* Turn LPG2 directly -> sets step 6 pitch, LPG2 sound UNTOUCHED! */
    fw_scale = 1u; /* Major (7 notes) */
    cs_knob_set_param(FW_PARAM_LPG2, 512u, 1);
    assert(fw_pat_notes[6] & 0x80u);
    assert(next_knob_calls == 0); /* LPG2 sound UNTOUCHED */
    assert(fw_param_live[FW_PARAM_LPG2] == 200u);

    /* Turn SPACE OUT directly to 950 -> sets step 6 A:B condition, REVERB UNTOUCHED! */
    cs_knob_set_param(FW_PARAM_SPACE, 950u, 1);
    assert(fw_step_cond[6] >= 101u && fw_step_cond[6] <= 114u);
    assert(next_knob_calls == 0); /* REVERB UNTOUCHED! */
    assert(fw_param_live[FW_PARAM_SPACE] == 100u);

    /* After 900 ms without turning knobs, Step Edit LEDs auto-restore (Layer 3 asymmetric cursor)! */
    for (int i = 0; i < 900; i++) cs_ms_tick();
    assert(led_mask[0] == ((1u << 0) | (1u << 4) | (1u << 6)));
    assert(led_mask[2] == 0u && led_mask[3] == (1u << 6));

    /* Pressing REC removes a step silently; visiting another step and returning recovers
     * step 6's ORIGINAL note and previews it when stopped! */
    uint8_t orig_step6 = fw_pat_notes[6];
    int trig_before = gate_trig_calls;
    cs_toggle_rec();
    assert(fw_pat_notes[6] == 0u);
    assert(gate_trig_calls == trig_before);
    assert((led_mask[0] & (1u << 6)) == 0u && led_mask[3] == (1u << 6));

    /* Tap step 4 (different note, updates cs.last_note), then tap back to empty step 6 */
    cs_on_step_tap(1u << 4);
    assert(fw_pat_notes[4] != orig_step6);
    cs_on_step_tap(1u << 6);
    int trig_recover = gate_trig_calls;
    cs_toggle_rec();
    assert(fw_pat_notes[6] == orig_step6);
    assert(gate_trig_calls == trig_recover + 1); /* previews recovered note when stopped */
    assert((led_mask[0] & (1u << 6)) != 0u && led_mask[3] == (1u << 6));

    /* Pressing REC on a never-occupied empty step adds a note and clears 0%-prob trap */
    fw_step_cond[9] = 1u; /* 0% prob */
    cs_on_step_tap(1u << 9);
    assert(fw_pat_notes[9] == 0u);
    cs_toggle_rec();
    assert((fw_pat_notes[9] & 0x80u) != 0u && fw_step_cond[9] == 0u);
    cs_toggle_rec(); /* remove step 9 again so later checks stay clean */
    assert(fw_pat_notes[9] == 0u);

    /* 2nd MEMORY+REC -> Mode Picker: BOTH REC AND MEMORY BLINK! */
    mem_rec();
    assert(cs.ui_mode == CS_UI_MODE_PICK);
    assert(led_rec_blink == 1 && led_mem_blink == 1 && led_mem_solid == 0);
    assert(led_mask[0] == 0u && led_mask[2] == (1u << 0)); /* Mode 1 active */

    /* Tap step 6 (index 5 = Mode 6 Euclidean) -> sets Mode 6 + sweet-spot defaults */
    cs_on_step_tap(1u << 5);
    assert(fw_cs_mode == MODE_EUCLID);
    assert(fw_cs_mod1 == cs_mode_def[MODE_EUCLID][0]);
    assert(led_mask[2] == (1u << 5));

    /* Holding MEMORY inside Mode Picker hides MEMORY blink cleanly, releasing restores it */
    fw_mem_btn(1, 0);
    assert(led_mem_blink == 0 && led_mem_solid == 1);
    fw_mem_btn(0, 0);
    assert(led_mem_blink == 1 && led_mem_solid == 0 && cs.ui_mode == CS_UI_MODE_PICK);

    /* Press REC in Mode Picker -> jumps back to Step Edit; MEMORY+REC returns to Mode Picker */
    cs_toggle_rec();
    assert(cs.ui_mode == CS_UI_STEP_EDIT && led_rec_blink == 1 && led_mem_blink == 0);
    mem_rec();
    assert(cs.ui_mode == CS_UI_MODE_PICK && led_rec_blink == 1 && led_mem_blink == 1);

    /* 3rd MEMORY+REC -> Normal Mode: both REC & MEMORY blinks OFF, stacks empty */
    mem_rec();
    assert(cs.ui_mode == CS_UI_NORMAL);
    assert(led_rec_blink == 0 && led_mem_blink == 0 && stack1_len == 0 && stack2_len == 0);

    /* Catch Mode test AFTER leaving Step Edit!
     * SPACE OUT was left at 950 while real Reverb is 100 -> bumping/sweeping MUST NOT jump reverb! */
    cs_knob_set_param(FW_PARAM_SPACE, 940u, 1);
    cs_knob_set_param(FW_PARAM_SPACE, 600u, 1);
    cs_knob_set_param(FW_PARAM_SPACE, 200u, 1);
    cs_knob_set_param(FW_PARAM_SPACE, 115u, 1);
    assert(next_knob_calls == 0);
    assert(fw_param_live[FW_PARAM_SPACE] == 100u); /* STILL 100 — ZERO REVERB BLAST! */

    /* Sweep into pickup zone (105, within ±10 of 100) -> smoothly catches! */
    cs_knob_set_param(FW_PARAM_SPACE, 105u, 1);
    assert(next_knob_calls == 1 && next_knob_id == FW_PARAM_SPACE && next_knob_val == 105u);
    assert(fw_param_live[FW_PARAM_SPACE] == 105u);

    /* Same Catch Mode test for LPG2 (was turned to 512 while real LPG2 is 200) */
    cs_knob_set_param(FW_PARAM_LPG2, 480u, 1);
    cs_knob_set_param(FW_PARAM_LPG2, 250u, 1);
    assert(next_knob_calls == 1); /* still locked! */
    /* Cross past 200 to 180 -> catches on crossing! */
    cs_knob_set_param(FW_PARAM_LPG2, 180u, 1);
    assert(next_knob_calls == 2 && next_knob_id == FW_PARAM_LPG2 && next_knob_val == 180u);

    /* Test [MEMORY] + SPACE OUT (16 Presets), LPG1 (CV Target 1-8), TIME (Decay), LPG2 (Drive) */
    fw_param_live[FW_PARAM_LPG1] = 250u;
    fw_mem_btn(1, 0);
    cs_knob_set_param(FW_PARAM_LPG1, 1u << 7, 1); /* CV Target 2 = Preset Scan (index 1) */
    assert((fw_rvb_flags >> 4) == 1u);
    assert(led_mask[0] == (1u << 1) && led_mask[2] == 0u && led_mask[3] == 0u);

    cs_knob_set_param(FW_PARAM_SPACE, 11u << 6, 1); /* Preset 12 (index 11) preserves CV target! */
    assert(fw_rvb_preset == 11u && (fw_rvb_flags & 0x0Fu) == 0u && (fw_rvb_flags >> 4) == 1u);
    assert(led_mask[0] == (1u << 11) && led_mask[2] == 0u);

    cs_knob_set_param(FW_PARAM_TIME, 800u, 1); /* Decay = 200 */
    assert(fw_rvb_decay == 200u && (fw_rvb_flags & 1u) != 0u);

    cs_knob_set_param(FW_PARAM_LPG2, 0u, 1); /* Drive = 0 -> Clean (0 LEDs) */
    assert(fw_rvb_drive == 0u && (fw_rvb_flags & 2u) != 0u);
    assert(led_mask[0] == 0u);

    cs_knob_set_param(FW_PARAM_LPG2, 600u, 1); /* Drive = 150 -> Mode 4 [TAPE] */
    assert(fw_rvb_drive == 150u);
    assert(led_mask[0] != 0u);
    fw_mem_btn(0, 0);

    /* Verify LPG1 is Catch-protected after [MEM] + LPG1! */
    cs_knob_set_param(FW_PARAM_LPG1, 160u, 1);
    assert(next_knob_calls == 2); /* LPG1 still locked at 250! */
    cs_knob_set_param(FW_PARAM_LPG1, 252u, 1);
    assert(next_knob_calls == 3 && next_knob_id == FW_PARAM_LPG1 && next_knob_val == 252u);

    /* Verify TIME is Catch-protected after [MEM] + TIME! */
    cs_knob_set_param(FW_PARAM_TIME, 750u, 1);
    assert(next_knob_calls == 3); /* TIME still locked at 300! */
    cs_knob_set_param(FW_PARAM_TIME, 295u, 1);
    assert(next_knob_calls == 4 && next_knob_id == FW_PARAM_TIME && next_knob_val == 295u);

    /* Unlock LPG2 and SPACE OUT as well */
    cs_knob_set_param(FW_PARAM_LPG2, 180u, 1);
    cs_knob_set_param(FW_PARAM_SPACE, 105u, 1);
    int calls_after_unlock = next_knob_calls;

    /* Normal mode FUNC + SPACE OUT shows Euclidean LED mask and restores Normal LEDs on release */
    press_func();
    cs_knob_set_param(FW_PARAM_SPACE, 256u, 1);
    assert(cs.mod_leds == 1 && next_knob_calls == calls_after_unlock); /* reverb untouched! */
    release_func();
    assert(cs.mod_leds == 0 && fw_ui_led_view == 0u && led_mask[0] == fw_func_leds);

    /* Clean FUNC tap exits Mode Picker straight to Normal */
    mem_rec(); mem_rec();
    assert(cs.ui_mode == CS_UI_MODE_PICK);
    press_func();
    release_func();
    assert(cs.ui_mode == CS_UI_NORMAL && led_rec_blink == 0 && led_mem_blink == 0);

    /* CLEAR ALL zeroes step conditions while PRESERVING selected mode, mods & Space Out preset */
    fw_step_cond[6] = 105u;
    cs_clear_all();
    assert(fw_step_cond[6] == 0u);
    assert(fw_cs_mode == MODE_EUCLID);
    assert(fw_rvb_preset == 11u && fw_rvb_decay == 200u && fw_rvb_drive == 150u);
}

/* ---- 2. Exhaustive verification of ALL 16 Modes ---- */
static void test_all_16_modes(void)
{
    /* Mode 1: Normal + Step Cond + Mod1 Oct + Mod2 Gate Dropout + Stock BOUNCE+STOCH compat */
    reset_all();
    fill_scale_pat(1u);
    fw_playing = 1;
    fw_cs_mode = MODE_NORMAL; fw_cs_mod1 = 0; fw_cs_mod2 = 0;
    fw_step_cond[0] = 101u; /* 1:2 */
    fw_step_cond[1] = 102u; /* 2:2 */
    for (uint32_t l = 0; l < 4u; l++) {
        for (uint32_t s = 0; s < 16u; s++) {
            int b = step_sounded;
            run_step(s, (l == 0 && s == 0));
            if (s == 0) assert((step_sounded - b) == (int)((l % 2u) == 0u));
            if (s == 1) assert((step_sounded - b) == (int)((l % 2u) == 1u));
        }
    }
    /* Stock BOUNCE+STOCH in Mode 1 engages Mode 2 automatically */
    fw_seq_flags = FW_SEQ_BOUNCE | FW_SEQ_STOCH;
    assert(cs_active_mode() == MODE_BOUNCE_S);

    /* Mode 2: Bounce + Stoch (respects Active Step walls & chaos Mod 2) */
    reset_all();
    fill_scale_pat(0u);
    fw_playing = 1; fw_active_steps = 0x00F0u; /* steps 4,5,6,7 only */
    fw_cs_mode = MODE_BOUNCE_S; fw_cs_mod1 = 255u; fw_cs_mod2 = 128u;
    int oct_changed = 0;
    for (int i = 0; i < 200; i++) {
        run_step(4u, i == 0);
        assert(fw_cur_step >= 4u && fw_cur_step <= 7u);
        if (last_note_oct != -1) oct_changed = 1;
    }
    assert(oct_changed);

    /* Mode 3: Turing Machine (0% lock repeats identically; 12 o'clock flips; high mutates) */
    reset_all();
    fill_scale_pat(1u); /* Major */
    fw_playing = 1; fw_cs_mode = MODE_TURING; fw_cs_mod1 = 0u; fw_cs_mod2 = 96u; /* len = 4 */
    int seq_a[4], seq_b[4];
    for (int i = 0; i < 8; i++) {
        run_step((uint32_t)(i & 15), i == 0);
        int d = cs_to_deg(last_note_oct, last_note_key, 7);
        if (i < 4) seq_a[i] = d; else seq_b[i - 4] = d;
    }
    for (int i = 0; i < 4; i++) assert(seq_a[i] == seq_b[i]); /* 100% locked! */
    /* High mutation changes notes while staying strictly in scale */
    fw_cs_mod1 = 240u;
    int mutated = 0;
    for (int i = 0; i < 32; i++) {
        run_step((uint32_t)(i & 15), 0);
        assert(last_note_key >= 3 && last_note_key < 10);
        if (cs_to_deg(last_note_oct, last_note_key, 7) != seq_a[i & 3]) mutated = 1;
    }
    assert(mutated);

    /* Mode 4: Brownian / Drunk Walk (stays in active bounds, bias works) */
    reset_all();
    fill_scale_pat(0u);
    fw_playing = 1; fw_cs_mode = MODE_BROWNIAN; fw_cs_mod1 = 64u; fw_cs_mod2 = 128u;
    uint8_t prev_s = 0;
    for (int i = 0; i < 100; i++) {
        run_step((uint32_t)(i & 15), i == 0);
        if (i > 0) {
            int diff = (int)fw_cur_step - (int)prev_s;
            assert(diff >= -1 && diff <= 1); /* smooth ±1 when mod1 < 128 */
        }
        prev_s = fw_cur_step;
    }

    /* Mode 5: Pendulum + Fold & Prob (exact 0,1,2,3,2,1,0 ping-pong + upward fold) */
    reset_all();
    fill_scale_pat(0u);
    fw_playing = 1; fw_active_steps = 0x000Fu; /* steps 0..3 */
    fw_cs_mode = MODE_PENDULUM; fw_cs_mod1 = 250u; fw_cs_mod2 = 0u; /* strong +oct fold, 100% play */
    const uint8_t exp_pend[9] = {0, 1, 2, 3, 2, 1, 0, 1, 2};
    int up_folds = 0;
    for (int i = 0; i < 9; i++) {
        run_step(0u, i == 0);
        assert(fw_cur_step == exp_pend[i]);
        if (last_note_oct > -1) up_folds++;
    }
    assert(up_folds >= 6);

    /* Mode 6: Euclidean Trigger Mask E(5,16) + rotation */
    reset_all();
    fill_scale_pat(0u);
    fw_playing = 1; fw_cs_mode = MODE_EUCLID; fw_cs_mod1 = 70u; fw_cs_mod2 = 0u; /* 1 + (70*16>>8) = 5 hits */
    uint16_t fired_mask = 0;
    int hits = 0;
    for (uint32_t s = 0; s < 16u; s++) {
        int b = step_sounded;
        run_step(s, s == 0);
        if (step_sounded > b) { fired_mask |= (uint16_t)(1u << s); hits++; }
    }
    assert(hits == 5);
    assert(fired_mask == cs_euclid_mask(70u, 0u, 0));
    /* Rotating changes fired positions while preserving exact hit count 5 */
    fw_cs_mod2 = 64u;
    uint16_t rot_mask = 0; hits = 0;
    for (uint32_t s = 0; s < 16u; s++) {
        int b = step_sounded;
        run_step(s, 0);
        if (step_sounded > b) { rot_mask |= (uint16_t)(1u << s); hits++; }
    }
    assert(hits == 5 && rot_mask != fired_mask);

    /* Mode 7: Polyrhythmic Stride (k=3 -> 0,3,6,9,12,15,2,5,...) */
    reset_all();
    fill_scale_pat(0u);
    fw_playing = 1; fw_cs_mode = MODE_STRIDE; fw_cs_mod1 = 64u; fw_cs_mod2 = 255u; /* idx 2 -> stride 3 */
    const uint8_t exp_str[8] = {0, 3, 6, 9, 12, 15, 2, 5};
    for (int i = 0; i < 8; i++) {
        run_step(0u, i == 0);
        assert(fw_cur_step == exp_str[i]);
    }

    /* Mode 8: Woggle (0% = exact stored melody, 100% = wandering in-scale) */
    reset_all();
    fill_scale_pat(8u); /* 5-note pentatonic */
    fw_playing = 1; fw_cs_mode = MODE_WOGGLE; fw_cs_mod1 = 0u; fw_cs_mod2 = 128u;
    run_step(0u, 1);
    assert(last_note_oct == -1 && last_note_key == 3); /* exact stored note */
    fw_cs_mod1 = 255u;
    int changed = 0;
    for (uint32_t s = 0; s < 32u; s++) {
        run_step(s & 15u, 0);
        assert(last_note_key >= 3 && last_note_key < 8); /* strictly pentatonic! */
        if (last_note_key != 3) changed = 1;
    }
    assert(changed);

    /* Mode 9: Krell (high pitch -> shorter fw_step_len, low pitch -> longer, invert polarity, early gate) */
    reset_all();
    fw_scale = 0u;
    fw_pat_notes[0] = pack_note(-1, 3); /* low */
    fw_pat_notes[1] = pack_note( 1, 14); /* high */
    fw_playing = 1; fw_cs_mode = MODE_KRELL; fw_cs_mod1 = 255u; fw_cs_mod2 = 24u;
    run_step(0u, 1);
    uint8_t low_len = fw_step_len;
    run_step(1u, 0);
    uint8_t high_len = fw_step_len;
    assert(low_len > 72u && high_len < 72u && high_len >= 24u && low_len <= 216u);
    /* Inverted polarity (mod1 = 0 -> low = fast, high = slow!) */
    fw_cs_mod1 = 0u;
    run_step(0u, 0); uint8_t inv_low  = fw_step_len;
    run_step(1u, 0); uint8_t inv_high = fw_step_len;
    assert(inv_low < 72u && inv_high > 72u);
    /* Krell early gate release fires in cs_subtick */
    int rel_before = gate_rel_calls;
    assert(cs.krell_gate >= 8u && cs.krell_gate <= 56u);
    fw_subtick = cs.krell_gate;
    cs_subtick();
    assert(gate_rel_calls == rel_before + 1);
    /* Switching back to Mode 1 restores fw_step_len = 72 */
    fw_cs_mode = MODE_NORMAL;
    run_step(0u, 0);
    assert(fw_step_len == 72u);

    /* Mode 10: Ratchet / Bouncing Ball (sub-tick re-triggers + MIDI + clean STOP release) */
    reset_all();
    fill_scale_pat(0u);
    fw_playing = 1; fw_cs_mode = MODE_RATCHET; fw_cs_mod1 = 255u; fw_cs_mod2 = 20u; /* 8x bouncing ball */
    run_step(0u, 1);
    assert(cs.ratch_cnt >= 6u && cs.ratch_cnt <= 8u);
    assert(fw_note_source == 0u); /* cs_subtick owns gate releases */
    int trigs_before = gate_trig_calls;
    int midi_before  = midi_on_calls;
    for (uint8_t st = 1; st < 72u; st++) {
        fw_subtick = st;
        cs_subtick();
    }
    assert(gate_trig_calls - trigs_before == (int)(cs.ratch_cnt - 1u));
    assert(midi_on_calls - midi_before == (int)(cs.ratch_cnt - 1u));
    /* STOP mid-ratchet releases gate via cs_ms_tick */
    run_step(1u, 0);
    assert(cs.ratch_cnt > 1u);
    fw_playing = 0;
    int rel_b = gate_rel_calls;
    cs_ms_tick();
    assert(cs.ratch_cnt == 0u && gate_rel_calls == rel_b + 1);

    /* Mode 11: Call & Response (0..7 forward, 8..15 mirrored when mod1=255) */
    reset_all();
    fill_scale_pat(1u);
    fw_playing = 1; fw_cs_mode = MODE_CALLRESP; fw_cs_mod1 = 255u; fw_cs_mod2 = 128u; /* 8+8 */
    run_step(2u, 1); assert(fw_cur_step == 2u);
    run_step(8u, 0); assert(fw_cur_step == 15u); /* mirrored! */
    run_step(9u, 0); assert(fw_cur_step == 14u);

    /* Mode 12: Gravity Wells (mod1=255 locks strictly onto 4/4 anchors 0,4,8,12) */
    reset_all();
    fill_scale_pat(0u);
    fw_playing = 1; fw_cs_mode = MODE_GRAVITY; fw_cs_mod1 = 255u; fw_cs_mod2 = 0u; /* 4/4 */
    for (int i = 0; i < 32; i++) {
        run_step((uint32_t)(i & 15), i == 0);
        assert((fw_cur_step & 3u) == 0u); /* strictly 0, 4, 8, or 12! */
    }

    /* Mode 13: Pitch-Sort Arp (sorts scrambled notes strictly ascending) */
    reset_all();
    fw_scale = 0u;
    fw_pat_notes[0] = pack_note( 1, 7); /* highest */
    fw_pat_notes[1] = pack_note(-1, 3); /* lowest */
    fw_pat_notes[2] = pack_note( 0, 5); /* middle */
    fw_playing = 1; fw_cs_mode = MODE_ARP; fw_cs_mod1 = 0u; fw_cs_mod2 = 0u; /* Up, 1 oct */
    run_step(0u, 1); assert(fw_cur_step == 1u);
    run_step(1u, 0); assert(fw_cur_step == 2u);
    run_step(2u, 0); assert(fw_cur_step == 0u);
    run_step(3u, 0); assert(fw_cur_step == 1u);

    /* Mode 14: Micro-Loop / Stutter (locked 3-step slice 0,1,2 when mod2=0) */
    reset_all();
    fill_scale_pat(0u);
    fw_playing = 1; fw_cs_mode = MODE_MICRO; fw_cs_mod1 = 64u; fw_cs_mod2 = 0u; /* idx 2 -> len 3 */
    const uint8_t exp_m[7] = {0, 1, 2, 0, 1, 2, 0};
    for (int i = 0; i < 7; i++) {
        run_step((uint32_t)(i & 15), i == 0);
        assert(fw_cur_step == exp_m[i]);
    }

    /* Mode 15: Markov / Interval Echo (tracks cumulative intervals in-scale) */
    reset_all();
    fw_scale = 1u; /* Major */
    fw_pat_notes[0] = pack_note(0, 3); /* deg 0 */
    fw_pat_notes[1] = pack_note(0, 5); /* deg +2 (diff +2) */
    fw_pat_notes[2] = pack_note(0, 6); /* deg +3 (diff +1) */
    fw_playing = 1; fw_cs_mode = MODE_MARKOV; fw_cs_mod1 = 0u; fw_cs_mod2 = 0u;
    run_step(0u, 1); assert(cs_to_deg(last_note_oct, last_note_key, 7) == 0);
    run_step(1u, 0); assert(cs_to_deg(last_note_oct, last_note_key, 7) == 2);
    run_step(2u, 0); assert(cs_to_deg(last_note_oct, last_note_key, 7) == 3);

    /* Mode 16: Dual Cursor (strict A/B alternating hocket at mod2=128) */
    reset_all();
    fill_scale_pat(0u);
    fw_playing = 1; fw_cs_mode = MODE_DUAL; fw_cs_mod1 = 0u; fw_cs_mod2 = 128u; /* B=-1, 50/50 */
    /* Step 0: init (step 0, tick_idx 0->1); step 1: tick_idx=1 -> B (14); step 2: tick_idx=2 -> A (2) */
    run_step(0u, 1); assert(fw_cur_step == 0u);
    run_step(1u, 0); assert(fw_cur_step == 14u);
    run_step(2u, 0); assert(fw_cur_step == 2u);
    run_step(3u, 0); assert(fw_cur_step == 12u);
}

static void test_reverb_quality_mem_space_knob(void)
{
    reset_all();
    fw_param_live[FW_PARAM_TIME]  = 250u;
    fw_param_live[FW_PARAM_LPG2]  = 300u;
    fw_param_live[FW_PARAM_SPACE] = 200u;

    /* Hold MEMORY and sweep SPACE OUT across all 16 Space Out presets (0..15) */
    fw_mem_btn(1, 0);
    for (uint32_t p = 0; p < 16u; p++) {
        uint32_t val = (p << 6) + 16u;
        cs_knob_set_param(FW_PARAM_SPACE, val, 1);
        assert((fw_rvb_preset & 0x0Fu) == p);
        assert(led_mask[0] == (uint16_t)(1u << p));
        assert(led_mask[2] == 0u);
        assert(fw_param_live[FW_PARAM_SPACE] == 200u); /* real sound unchanged */
    }
    /* Adjust Decay ([MEM]+TIME) and Tape Drive ([MEM]+LPG2) */
    cs_knob_set_param(FW_PARAM_TIME, 768u, 1);
    assert(fw_rvb_decay == 192u && (fw_rvb_flags & 1u) != 0u);
    assert(fw_param_live[FW_PARAM_TIME] == 250u);

    cs_knob_set_param(FW_PARAM_LPG2, 0u, 1); /* 0 = Clean */
    assert(fw_rvb_drive == 0u && (fw_rvb_flags & 2u) != 0u && led_mask[0] == 0u);
    cs_knob_set_param(FW_PARAM_LPG2, 512u, 1); /* >0 = Mode 4 [TAPE] */
    assert(fw_rvb_drive == 128u && led_mask[0] == 0x00FFu);
    assert(fw_param_live[FW_PARAM_LPG2] == 300u);
    fw_mem_btn(0, 0);

    /* Catch Mode must stay locked until knob crosses real value (200) */
    cs_knob_set_param(FW_PARAM_SPACE, 800u, 1);
    assert(fw_param_live[FW_PARAM_SPACE] == 200u);
    cs_knob_set_param(FW_PARAM_SPACE, 195u, 1);
    assert(fw_param_live[FW_PARAM_SPACE] == 195u);

    /* Switching sequencer mode preserves pattern Space Out preset (p=15), decay & drive */
    fw_mem_btn(1, 0); cs_toggle_rec(); fw_mem_btn(0, 0); /* Step Edit */
    fw_mem_btn(1, 0); cs_toggle_rec(); fw_mem_btn(0, 0); /* Mode Picker */
    cs_on_step_tap(1u << MODE_EUCLID);
    assert(fw_cs_mode == MODE_EUCLID);
    assert((fw_rvb_preset & 0x0Fu) == 15u);
    assert(fw_rvb_decay == 192u && fw_rvb_drive == 128u);
}

int main(void)
{
    test_ui_plocks_and_catch_mode();
    test_all_16_modes();
    test_reverb_quality_mem_space_knob();
    printf("test_custom_seq: ALL PASSED (UI cycle, hold-step p-locks, catch mode, all 16 modes)\n");
    return 0;
}
