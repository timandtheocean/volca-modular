/* Host-side simulation of patches/step_edit.c.
 * Models the exact firmware modal stack (0x08010bfc/c60/cb0/d48/e00),
 * 14 stock scales, LED layers, preview auto-release, and sequencer step loop.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ---- stub firmware interface ---- */
#define FW_H

#define FW_PAT_SIZE   0x300u
#define FW_BTN_FUNC   0x80u
#define FW_BTN_MEM    0x40u
#define FW_SEQ_BOUNCE 0x0400u
#define FW_SEQ_STOCH  0x0800u
#define FW_PARAM_TIME 6
#define FW_PARAM_LPG1 7
#define FW_PARAM_LPG2 8

static uint8_t  fw_pat_slots[16 * FW_PAT_SIZE];
static uint8_t  fw_cur_pat_buf[FW_PAT_SIZE];
static uint8_t  fw_btn_held;
static uint8_t  fw_ui_view;
static uint16_t fw_func_leds;
static uint8_t  fw_cur_step;
static uint8_t  fw_step_rec;
static uint8_t  fw_bounce_dir;
static uint16_t fw_chain_mask;
static uint8_t  fw_cur_pat;
static uint8_t  fw_pending_pat = 0xFFu;
static uint8_t  fw_last_midi_note = 0xFFu;
static uint8_t  fw_rec_armed;
static uint8_t  fw_playing;
static uint8_t  fw_ui_led_view;
static uint8_t  fw_motion_step;
static uint8_t  fw_seq_first_step;
static uint8_t  fw_chain_first;
static uint32_t fw_param_live[10];

#define fw_param_val(id) (fw_param_live[(uint32_t)(id)])

/* Pattern buffer overlays (exact firmware offsets from 0x2000e0c4) */
#define fw_pat_notes  (fw_cur_pat_buf + 0x18u)                 /* 0x2000e0dc */
#define fw_ties_fwd   (*(uint16_t *)(fw_cur_pat_buf + 0x34u))  /* 0x2000e0f8 */
#define fw_ties_rev   (*(uint16_t *)(fw_cur_pat_buf + 0x36u))  /* 0x2000e0fa */
#define fw_seq_flags  (*(uint16_t *)(fw_cur_pat_buf + 0x38u))  /* 0x2000e0fc */
#define fw_scale      (*(uint8_t  *)(fw_cur_pat_buf + 0x3Cu))  /* 0x2000e100 */
#define fw_tonic      (*(uint8_t  *)(fw_cur_pat_buf + 0x3Du))  /* 0x2000e101 */
#define fw_step_cond  (fw_cur_pat_buf + 0x2E0u)                /* 0x2000e3a4 */

/* Stock 14 volca modular scales (from firmware 1.08) */
static const uint8_t fw_scale_lens[14] = {
    12, 7, 7, 7, 7, 7, 7, 7, 5, 5, 5, 5, 5, 12
};

/* LED state & call counters */
static uint16_t led_mask[4];
static uint8_t  led_rec_blink;
static uint8_t  led_mem_solid;

static int preview_note_calls;
static int last_preview_oct;
static int last_preview_key;
static int gate_trigger_calls;
static int gate_release_calls;
static int vco2_update_calls;
static int midi_note_off_calls;
static int last_midi_note_off = -1;
static int kbd_release_calls;
static int active_tap_calls;
static int func_step_btn_calls;
static int view_leds_calls;
static int next_toggle_rec_calls;
static int next_knob_calls;
static int next_knob_last_id = -1;
static uint32_t next_knob_last_val;
static int next_clear_all_calls;
static int play_step_calls;
static int play_step_sounded;
static int play_step_skipped;
static uint8_t play_step_live_write;

/* Exact model of stock 2-stack modal manager (0x08010bfc/c60/cb0/d48/e00) */
static uint8_t stack1[8];
static uint8_t stack1_len;
static uint8_t stack2[8];
static uint8_t stack2_len;

/* Forward declaration of patch hooks called by stock modal model */
void se_view_led_update(uint32_t view);

static uint8_t stack_remove(uint8_t *arr, uint8_t len, uint8_t val)
{
    for (uint8_t i = 0; i < len; i++) {
        if (arr[i] == val) {
            for (uint8_t j = i; j + 1u < len; j++)
                arr[j] = arr[j + 1u];
            return (uint8_t)(len - 1u);
        }
    }
    return len;
}

static void fw_led_set(int layer, uint32_t led, int on)
{
    if (layer >= 0 && layer < 4 && led < 16u) {
        if (on)
            led_mask[layer] |= (uint16_t)(1u << led);
        else
            led_mask[layer] &= (uint16_t)~(1u << led);
    }
    if (layer == 2 && led == 0x25u)
        led_rec_blink = (uint8_t)(on ? 1 : 0);
    if (layer == 0 && led == 0x26u)
        led_mem_solid = (uint8_t)(on ? 1 : 0);
}

static void fw_led_set_mask(int layer, uint32_t unused, uint16_t mask)
{
    (void)unused;
    if (layer >= 0 && layer < 4)
        led_mask[layer] = mask;
}

static int view_is_kbd(uint32_t v)
{
    return (v == 0u || v == 0x13u || v == 0x27u || v == 0x28u);
}

/* Exact model of 0x08010bfc — including passing top-of-stack2 in r0 when r4 == 0x13! */
static int stock_refresh_view(int req)
{
    uint8_t old_view = fw_ui_view;
    uint8_t top2     = (stack2_len > 0) ? stack2[stack2_len - 1u] : 0u;
    uint8_t new_view;

    if (req == 0xFF)
        new_view = (stack1_len > 0) ? stack1[stack1_len - 1u] : top2;
    else
        new_view = (uint8_t)req;

    if ((fw_btn_held & FW_BTN_FUNC) && new_view == 0x14u)
        new_view = 0x24u;

    fw_ui_view = new_view;
    uint32_t arg_r0 = (new_view == 0x13u) ? (uint32_t)top2 : (uint32_t)new_view;

    /* 0x08010c36 hooked by se_view_led_update */
    se_view_led_update(arg_r0);

    if (!view_is_kbd(old_view) && view_is_kbd(new_view))
        fw_led_set_mask(0, 1, fw_func_leds);

    return (int)new_view;
}

static int fw_view_push(int view)
{
    if (view == 0x13 || view == 0x14 || view == 0x27) {
        stack1_len = stack_remove(stack1, stack1_len, (uint8_t)view);
        stack1[stack1_len++] = (uint8_t)view;
    } else {
        stack2_len = stack_remove(stack2, stack2_len, (uint8_t)view);
        stack2[stack2_len++] = (uint8_t)view;
    }
    return stock_refresh_view(view);
}

static void fw_view_pop(int view)
{
    if (view == 0x13 || view == 0x14 || view == 0x27)
        stack1_len = stack_remove(stack1, stack1_len, (uint8_t)view);
    else
        stack2_len = stack_remove(stack2, stack2_len, (uint8_t)view);
    stock_refresh_view(0xFF);
}

static void fw_close_modals(void)
{
    static const uint8_t modals[] = {0x27, 0x26, 0x28, 0x29, 0x2a, 0x2b};
    for (uint32_t i = 0; i < sizeof(modals); i++)
        stack2_len = stack_remove(stack2, stack2_len, modals[i]);
    if (stack1_len == 0 && stack2_len == 0)
        fw_ui_view = 0;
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
    view_leds_calls++;
    if (fw_ui_led_view == view)
        return;
    if (view == 0u) {
        led_mask[0] = fw_func_leds;
        led_mask[2] = 0;
    } else if (view == 0x14u) {
        led_mask[0] = (uint16_t)(1u << fw_cur_pat);
    }
    fw_ui_led_view = (uint8_t)view;
}

static void fw_memcpy(void *dst, const void *src, uint32_t len) { memcpy(dst, src, len); }
static void fw_func_step_btn(uint32_t mask) { (void)mask; func_step_btn_calls++; }
static void fw_active_tap(uint32_t mask) { (void)mask; active_tap_calls++; }
static void fw_kbd_release(void) { kbd_release_calls++; }
static void fw_gate_trigger(void) { gate_trigger_calls++; }
static void fw_gate_release(void) { gate_release_calls++; }
static void fw_update_vco2(int mod_only) { (void)mod_only; vco2_update_calls++; }
static void fw_ms_tick(void) {}

static void fw_set_note(int oct, int key, int send_midi, uint32_t r3)
{
    (void)r3;
    preview_note_calls++;
    last_preview_oct = oct;
    last_preview_key = key;
    if (send_midi)
        fw_last_midi_note = (uint8_t)(60 + oct * 12 + (key - 3));
}

static void fw_midi_note_off(uint32_t note)
{
    midi_note_off_calls++;
    last_midi_note_off = (int)note;
}

static void fw_play_step(void)
{
    play_step_calls++;
    if (play_step_live_write != 0) {
        fw_pat_notes[fw_cur_step] = play_step_live_write;
        play_step_live_write = 0;
    }
    if (fw_pat_notes[fw_cur_step] & 0x80u)
        play_step_sounded++;
    else
        play_step_skipped++;
}

/* Deterministic xorshift32 PRNG matching firmware fw_rand(range) contract */
static uint32_t rng_state = 0x12345678u;
static uint32_t fw_rand(uint32_t range)
{
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return (range == 0u) ? x : (x % range);
}

/* Chained targets (simulating standalone or combined chain) */
void se_next_toggle_rec(void)
{
    next_toggle_rec_calls++;
    fw_rec_armed = (uint8_t)!fw_rec_armed;
}

void se_next_knob_set_param(int id, uint32_t val, int send_cc)
{
    (void)send_cc;
    next_knob_calls++;
    next_knob_last_id  = id;
    next_knob_last_val = val;
    if ((unsigned)id < 10u)
        fw_param_live[id] = val;
}

void se_next_pre_step(void) {}

void se_next_load_pat(uint32_t pat)
{
    /* Flush current pattern if chained (like chain_rec), then load new slot */
    if (fw_pending_pat == 0xFFu && fw_chain_mask != 0 && fw_cur_pat < 16u &&
        ((fw_chain_mask >> fw_cur_pat) & 1u))
        memcpy(fw_pat_slots + fw_cur_pat * FW_PAT_SIZE, fw_cur_pat_buf, FW_PAT_SIZE);
    if (pat < 16u) {
        memcpy(fw_cur_pat_buf, fw_pat_slots + pat * FW_PAT_SIZE, FW_PAT_SIZE);
        fw_cur_pat = (uint8_t)pat;
    }
    fw_pending_pat = 0xFFu;
}

void se_next_post_step(int layer, uint32_t step, int on)
{
    fw_led_set(layer, step, on);
}

void se_next_clear_all(void)
{
    next_clear_all_calls++;
    memset(fw_pat_notes, 0, 16u);
}

/* Include the real patch under test! */
#include "../step_edit.c"

/* ---- Helpers ---- */
static void reset_all(void)
{
    memset(fw_pat_slots, 0, sizeof(fw_pat_slots));
    memset(fw_cur_pat_buf, 0, sizeof(fw_cur_pat_buf));
    fw_btn_held       = 0;
    fw_ui_view        = 0;
    fw_func_leds      = 0x1000u; /* MOTION LED bit */
    fw_cur_step       = 0;
    fw_step_rec       = 0;
    fw_bounce_dir     = 0;
    fw_chain_mask     = 0;
    fw_cur_pat        = 0;
    fw_pending_pat    = 0xFFu;
    fw_last_midi_note = 0xFFu;
    fw_rec_armed      = 0;
    fw_playing        = 0;
    fw_ui_led_view    = 0;
    fw_motion_step    = 0;
    fw_seq_first_step = 0;
    fw_chain_first    = 0;

    memset(led_mask, 0, sizeof(led_mask));
    led_rec_blink = 0;
    led_mem_solid = 0;
    stack1_len    = 0;
    stack2_len    = 0;

    preview_note_calls   = 0;
    gate_trigger_calls   = 0;
    gate_release_calls   = 0;
    vco2_update_calls    = 0;
    midi_note_off_calls  = 0;
    last_midi_note_off   = -1;
    kbd_release_calls    = 0;
    active_tap_calls     = 0;
    func_step_btn_calls  = 0;
    view_leds_calls      = 0;
    next_toggle_rec_calls = 0;
    next_knob_calls      = 0;
    next_knob_last_id    = -1;
    next_clear_all_calls = 0;
    play_step_calls      = 0;
    play_step_sounded    = 0;
    play_step_skipped    = 0;
    play_step_live_write = 0;

    /* Reset patch .bss */
    se_loop_cnt       = 0;
    se_preview_ms     = 0;
    se_edit_led_ms    = 0;
    memset(se_catch_target, 0, sizeof(se_catch_target));
    memset(se_catch_locked, 0, sizeof(se_catch_locked));
    memset(se_catch_side,   0, sizeof(se_catch_side));
    memset(fw_param_live,   0, sizeof(fw_param_live));
    se_active         = 0;
    se_step           = 0;
    se_func_used      = 0;
    se_came_from_func = 0;
    se_last_note      = 0;
    se_last_note_idx  = 0;
    se_old_first      = 0;
    se_old_mstep      = 0;
    se_old_bdir       = 0;
    se_pat_wrapped    = 0;
    se_shown_pat      = 0;
}

static void press_func(void)
{
    fw_btn_held |= FW_BTN_FUNC;
    se_on_func_press();
    fw_view_push(0x13);
}

static void release_func(void)
{
    fw_btn_held &= (uint8_t)~FW_BTN_FUNC;
    fw_view_pop(0x13);
}

/* ---- Tests ---- */

static void test_entry_exit_and_modals(void)
{
    reset_all();

    /* Normal REC without MEMORY passes straight through */
    se_toggle_rec();
    assert(next_toggle_rec_calls == 1);
    assert(fw_rec_armed == 1);
    assert(se_active == 0);

    /* Put two notes in the pattern */
    fw_pat_notes[0] = 0xC3u;
    fw_pat_notes[4] = 0xC5u;
    fw_cur_step     = 4;

    /* Hold MEMORY + press REC -> enters Step Edit Mode, disarms live REC */
    fw_mem_btn(1, 0);
    assert(fw_btn_held & FW_BTN_MEM);
    se_toggle_rec();
    assert(se_active == 1);
    assert(fw_rec_armed == 0);
    assert((fw_btn_held & FW_BTN_MEM) == 0);
    assert(fw_ui_view == SE_VIEW_CODE);
    assert(se_step == 4);
    assert(led_rec_blink == 1);
    assert(led_mask[0] == ((1u << 0) | (1u << 4)));
    assert(led_mask[2] == (1u << 4));
    assert(stack1_len == 0 && stack2_len == 1 && stack2[0] == SE_VIEW_CODE);
    /* Releasing MEMORY afterwards is a no-op */
    fw_mem_btn(0, 0);
    assert(se_active == 1 && fw_ui_view == SE_VIEW_CODE);

    /* Hold FUNC -> MUST NOT exit Step Edit Mode even though 0x08010bfc passes r0=0x26! */
    press_func();
    assert(se_active == 1);
    assert(fw_ui_view == 0x13u);
    assert(led_mask[2] == 0); /* step blink cleared while FUNC held */
    assert(led_mask[0] == fw_func_leds); /* stock FUNC LEDs shown */

    /* Turn LPG2 while holding FUNC -> marks FUNC used; releasing FUNC stays in Step Edit */
    se_knob_set_param(FW_PARAM_LPG2, 512, 1);
    assert(se_func_used == 1);
    assert(next_knob_calls == 0);
    release_func();
    assert(se_active == 1);
    assert(fw_ui_view == SE_VIEW_CODE);
    assert(led_mask[2] == (1u << 4)); /* Step Edit LEDs restored */

    /* Hold FUNC + tap FUNC+step -> stays in Step Edit on release */
    press_func();
    se_on_func_step(1u << 10);
    assert(func_step_btn_calls == 1);
    release_func();
    assert(se_active == 1 && fw_ui_view == SE_VIEW_CODE);

    /* Clean FUNC tap (no knob turn, no FUNC+step) -> EXITS Step Edit Mode */
    press_func();
    assert(se_active == 1);
    release_func();
    assert(se_active == 0);
    assert(fw_ui_view == 0u);
    assert(led_rec_blink == 0);
    assert(led_mask[2] == 0);
    assert(stack1_len == 0 && stack2_len == 0);

    /* Re-enter and exit via MEMORY + REC */
    fw_mem_btn(1, 0);
    se_toggle_rec();
    assert(se_active == 1 && fw_ui_view == SE_VIEW_CODE);
    fw_mem_btn(0, 0);

    fw_mem_btn(1, 0);
    assert(fw_ui_view == 0x14u && led_mask[2] == 0);
    se_toggle_rec();
    assert(se_active == 0);
    assert(fw_ui_view == 0u);
    assert(led_rec_blink == 0);
    assert(stack1_len == 0 && stack2_len == 0);
    fw_mem_btn(0, 0);

    /* Entering another modal (e.g. WRITE / Active Step / Scale) cleanly exits Step Edit */
    fw_mem_btn(1, 0);
    se_toggle_rec();
    fw_mem_btn(0, 0);
    assert(se_active == 1);
    se_on_close_modals();
    assert(se_active == 0);
    assert(led_rec_blink == 0);
    assert(stack2_len == 0);

    /* Step tap outside Step Edit Mode passes through to fw_active_tap */
    se_on_step_tap(1u << 3);
    assert(active_tap_calls == 1);
}

static void test_step_select_toggle_and_preview(void)
{
    reset_all();
    fw_pat_notes[2] = (uint8_t)(0x80u | (5u << 4) | 6u); /* oct +1, key 6 */
    fw_ties_fwd     = 0xFFFFu;
    fw_ties_rev     = 0xFFFFu;

    /* Enter Step Edit Mode (stopped) */
    fw_mem_btn(1, 0);
    se_toggle_rec();
    fw_mem_btn(0, 0);

    /* Tap step 2 -> selects step 2 and previews note (oct +1, key 6) */
    se_on_step_tap(1u << 2);
    assert(se_step == 2);
    assert(preview_note_calls == 1);
    assert(last_preview_oct == 1 && last_preview_key == 6);
    assert(gate_trigger_calls == 1 && vco2_update_calls == 1);
    assert(fw_last_midi_note != 0xFFu);
    assert(led_mask[2] == (1u << 2));

    /* 139 ms ticks -> still sounding; 140th tick -> auto-releases gate + MIDI Note Off */
    for (int i = 0; i < 139; i++)
        se_ms_tick();
    assert(gate_release_calls == 0 && midi_note_off_calls == 0);
    se_ms_tick();
    assert(gate_release_calls == 1 && midi_note_off_calls == 1);
    assert(fw_last_midi_note == 0xFFu);

    /* Tap empty step 5 -> stops preview without triggering a new note */
    se_on_step_tap(1u << 2);
    assert(se_preview_ms == SE_PREVIEW_MS);
    se_on_step_tap(1u << 5);
    assert(se_step == 5);
    assert(se_preview_ms == 0);
    assert(gate_release_calls == 2);

    /* Press REC on empty step 5 -> inserts remembered note (oct +1, key 6), clears ties, NO preview */
    se_toggle_rec();
    assert(fw_pat_notes[5] == (uint8_t)(0x80u | (5u << 4) | 6u));
    assert((fw_ties_fwd & (1u << 5)) == 0);
    assert((fw_ties_rev & (1u << 5)) == 0);
    assert(led_mask[0] == ((1u << 2) | (1u << 5)));
    assert(preview_note_calls == 2); /* no audition note on REC press */

    /* Press REC again on step 5 -> removes note (rest), stops preview */
    se_toggle_rec();
    assert(fw_pat_notes[5] == 0u);
    assert(led_mask[0] == (1u << 2));
    assert(se_preview_ms == 0);

    /* While playing, tapping a step does NOT trigger preview */
    fw_playing = 1;
    int prev_before = preview_note_calls;
    se_on_step_tap(1u << 2);
    assert(se_step == 2);
    assert(preview_note_calls == prev_before);
}

static void test_func_lpg2_scales(void)
{
    reset_all();
    fw_param_live[FW_PARAM_LPG2] = 200u;
    fw_mem_btn(1, 0);
    se_toggle_rec();
    fw_mem_btn(0, 0);
    se_on_step_tap(1u << 7);

    /* Without FUNC held in Step Edit Mode, LPG2 directly edits step 7 pitch (Catch-locked!) */
    se_knob_set_param(FW_PARAM_LPG2, 400, 1);
    assert(next_knob_calls == 0);
    assert(fw_pat_notes[7] & 0x80u);

    /* After 900 ms ticks, step LEDs auto-restore to notes + blinking selected step */
    for (int i = 0; i < 900; i++)
        se_ms_tick();
    assert(led_mask[0] == (1u << 7) && led_mask[2] == (1u << 7));

    /* Sweep all 14 scales */
    for (uint8_t sc = 0; sc < 14u; sc++) {
        fw_scale = sc;
        uint32_t slen  = fw_scale_lens[sc];
        uint32_t total = slen * 3u;
        uint8_t  seen[36];
        memset(seen, 0, sizeof(seen));

        se_last_note_idx = 0xFFu;
        int prev_count_before = preview_note_calls;
        int last_idx = -1;

        for (uint32_t v = 0; v < 1024u; v++) {
            se_knob_set_param(FW_PARAM_LPG2, v, 1);
            uint8_t n = fw_pat_notes[7];
            assert(n & 0x80u);
            int oct = (int)((n & 0x7Fu) >> 4) - 4;
            int key = (int)(n & 0x0Fu);
            assert(oct >= -1 && oct <= 1);
            assert(key >= 3 && key < 3 + (int)slen);
            int idx = (oct + 1) * (int)slen + (key - 3);
            assert(idx >= last_idx); /* strictly monotonic */
            last_idx = idx;
            seen[idx] = 1;
            /* Check LED visual feedback */
            assert(led_mask[0] == (uint16_t)(1u << (oct + 1)));
            assert(led_mask[2] == (uint16_t)(1u << key));
        }

        /* Every single scale degree across all 3 octaves must be reachable */
        for (uint32_t i = 0; i < total; i++)
            assert(seen[i] == 1);
        /* Preview triggered exactly once per bucket change (not on every ADC step!) */
        assert(preview_note_calls - prev_count_before == (int)total);
        assert(next_knob_calls == 0); /* never leaked to synth */
    }

    /* Exit Step Edit Mode -> LPG2 stays Catch-locked until crossing real value 200 */
    press_func();
    release_func();
    assert(se_active == 0);
    se_knob_set_param(FW_PARAM_LPG2, 777, 1);
    assert(next_knob_calls == 0);
    se_knob_set_param(FW_PARAM_LPG2, 200, 1);
    assert(next_knob_calls == 1 && next_knob_last_id == FW_PARAM_LPG2 && next_knob_last_val == 200);
}

static void test_func_time_prob_and_ab_encoding(void)
{
    reset_all();
    fw_param_live[FW_PARAM_TIME] = 333u;
    fw_mem_btn(1, 0);
    se_toggle_rec();
    fw_mem_btn(0, 0);
    se_on_step_tap(1u << 3);

    /* Without FUNC held in Step Edit Mode, TIME directly edits step 3 prob/A:B (Catch-locked!) */
    /* 0..15 -> 0% (cond=1), bar = 0 */
    for (uint32_t v = 0; v < 16u; v++) {
        se_knob_set_param(FW_PARAM_TIME, v, 1);
        assert(fw_step_cond[3] == 1u);
        assert(led_mask[0] == 0u && led_mask[2] == 0u);
    }

    /* Midpoint ~50% */
    se_knob_set_param(FW_PARAM_TIME, 256u, 1);
    assert(fw_step_cond[3] == 51u); /* pct = 50 -> cond 51 */
    assert(led_mask[0] == 0x00FFu && led_mask[2] == 0u); /* 8 solid LEDs */

    /* 12 o'clock detent 496..511 -> 100% always (cond=0), all 16 solid LEDs */
    for (uint32_t v = 496u; v < 512u; v++) {
        se_knob_set_param(FW_PARAM_TIME, v, 1);
        assert(fw_step_cond[3] == 0u);
        assert(led_mask[0] == 0xFFFFu && led_mask[2] == 0u);
    }

    /* Second half 512..1023 -> all 14 A:B conditions 101..114 */
    uint8_t ab_seen[14] = {0};
    for (uint32_t v = 512u; v < 1024u; v++) {
        se_knob_set_param(FW_PARAM_TIME, v, 1);
        uint8_t c = fw_step_cond[3];
        assert(c >= 101u && c <= 114u);
        uint32_t idx = (uint32_t)(c - 101u);
        ab_seen[idx] = 1;
        uint32_t a = se_ab_table[idx][0];
        uint32_t b = se_ab_table[idx][1];
        uint16_t exp_b = (uint16_t)(((1u << b) - 1u) << 8);
        uint16_t exp_a = (uint16_t)(1u << (a - 1u));
        assert(led_mask[0] == exp_b);
        assert(led_mask[2] == exp_a);
    }
    for (int i = 0; i < 14; i++)
        assert(ab_seen[i] == 1);

    assert(next_knob_calls == 0); /* never leaked to EG2 TIME */
    for (int i = 0; i < 900; i++)
        se_ms_tick();
    assert(se_active == 1 && led_mask[2] == (1u << 3));
}

static void test_playback_prob_and_skip_safety(void)
{
    reset_all();
    fw_playing = 1;
    fw_cur_step = 0;
    fw_pat_notes[0] = 0xC3u;

    /* 100% (cond=0): triggers 1000/1000 */
    fw_step_cond[0] = 0u;
    for (int i = 0; i < 1000; i++)
        se_play_step();
    assert(play_step_sounded == 1000 && play_step_skipped == 0);
    assert(fw_pat_notes[0] == 0xC3u);

    /* 0% (cond=1): triggers 0/1000 and preserves note byte */
    play_step_sounded = play_step_skipped = 0;
    fw_step_cond[0] = 1u;
    for (int i = 0; i < 1000; i++)
        se_play_step();
    assert(play_step_sounded == 0 && play_step_skipped == 1000);
    assert(fw_pat_notes[0] == 0xC3u);

    /* Live-recorded overwrite during a skipped step is NOT clobbered */
    play_step_live_write = 0xD5u;
    se_play_step();
    assert(fw_pat_notes[0] == 0xD5u);
    fw_pat_notes[0] = 0xC3u;

    /* 50% (cond=51): statistically ~50% over 2000 trials */
    play_step_sounded = play_step_skipped = 0;
    fw_step_cond[0] = 51u;
    for (int i = 0; i < 2000; i++)
        se_play_step();
    assert(play_step_sounded > 850 && play_step_sounded < 1150);
    assert(play_step_sounded + play_step_skipped == 2000);
    assert(fw_pat_notes[0] == 0xC3u);
}

static void test_ab_conditions_all_sequencer_modes(void)
{
    /* 1. Normal mode: 16 steps x 16 loops */
    reset_all();
    fw_playing = 1;
    for (uint32_t s = 0; s < 16u; s++)
        fw_pat_notes[s] = 0xC3u;
    fw_step_cond[0]  = 101u; /* 1:2 */
    fw_step_cond[1]  = 102u; /* 2:2 */
    fw_step_cond[2]  = 103u; /* 1:4 */
    fw_step_cond[3]  = 106u; /* 4:4 */
    fw_step_cond[4]  = 107u; /* 1:8 */
    fw_step_cond[5]  = 114u; /* 8:8 */

    fw_seq_first_step = 1;
    fw_cur_step       = 15;
    fw_motion_step    = 15;

    for (uint32_t loop = 0; loop < 16u; loop++) {
        for (uint32_t step = 0; step < 16u; step++) {
            se_pre_step();
            fw_cur_step       = (uint8_t)step;
            fw_motion_step    = (uint8_t)step;
            fw_seq_first_step = 0;
            se_post_step(1, step, 1);
            assert(se_loop_cnt == loop);

            int before = play_step_sounded;
            se_play_step();
            int fired = play_step_sounded - before;

            if (step == 0) assert(fired == ((loop % 2u) == 0u));
            if (step == 1) assert(fired == ((loop % 2u) == 1u));
            if (step == 2) assert(fired == ((loop % 4u) == 0u));
            if (step == 3) assert(fired == ((loop % 4u) == 3u));
            if (step == 4) assert(fired == ((loop % 8u) == 0u));
            if (step == 5) assert(fired == ((loop % 8u) == 7u));
            if (step >= 6) assert(fired == 1);
        }
    }

    /* 2. Single-step Active Step (only step 4 active) -> wraps every tick */
    reset_all();
    fw_playing = 1;
    fw_pat_notes[4]   = 0xC3u;
    fw_step_cond[4]   = 102u; /* 2:2 */
    fw_seq_first_step = 1;
    fw_cur_step       = 15;
    fw_motion_step    = 15;
    for (uint32_t loop = 0; loop < 8u; loop++) {
        se_pre_step();
        fw_cur_step       = 4;
        fw_motion_step    = 4;
        fw_seq_first_step = 0;
        se_post_step(1, 4, 1);
        assert(se_loop_cnt == loop);
        int before = play_step_sounded;
        se_play_step();
        assert((play_step_sounded - before) == (int)((loop % 2u) == 1u));
    }

    /* 3. Pure Bounce mode: forward (0..3) + backward (3..0) = 1 loop */
    reset_all();
    fw_playing   = 1;
    fw_seq_flags = FW_SEQ_BOUNCE;
    fw_seq_first_step = 1;
    fw_bounce_dir     = 0;
    fw_cur_step       = 3;
    fw_motion_step    = 3;
    for (uint32_t loop = 0; loop < 4u; loop++) {
        for (uint32_t s = 0; s < 4u; s++) {
            se_pre_step();
            fw_cur_step       = (uint8_t)s;
            fw_motion_step    = (uint8_t)s;
            fw_bounce_dir     = 0;
            fw_seq_first_step = 0;
            se_post_step(1, s, 1);
            assert(se_loop_cnt == loop);
        }
        for (int s = 3; s >= 0; s--) {
            se_pre_step();
            fw_cur_step    = (uint8_t)s;
            fw_motion_step = (uint8_t)s;
            fw_bounce_dir  = 1;
            se_post_step(1, (uint32_t)s, 1);
            assert(se_loop_cnt == loop);
        }
    }

    /* 4. 4-pattern Chain (slots 0..3): loop increments ONLY when wrapping back to slot 0 */
    reset_all();
    fw_playing     = 1;
    fw_chain_mask  = 0x000Fu;
    fw_chain_first = 0;
    fw_cur_pat     = 0;
    fw_pending_pat = 0xFFu;
    for (uint32_t p = 0; p < 4u; p++) {
        fw_pat_slots[p * FW_PAT_SIZE + 0x18u + 0]   = 0xC3u;
        fw_pat_slots[p * FW_PAT_SIZE + 0x2E0u + 0]  = (uint8_t)(103u + p); /* 1:4, 2:4, 3:4, 4:4 */
    }
    memcpy(fw_cur_pat_buf, fw_pat_slots, FW_PAT_SIZE);

    /* Enter Step Edit Mode during playback to also test chain LED auto-refresh + flush */
    fw_mem_btn(1, 0);
    se_toggle_rec();
    fw_mem_btn(0, 0);

    fw_seq_first_step = 1;
    fw_cur_step       = 15;
    fw_motion_step    = 15;

    for (uint32_t loop = 0; loop < 8u; loop++) {
        for (uint32_t p = 0; p < 4u; p++) {
            for (uint32_t s = 0; s < 16u; s++) {
                se_pre_step();
                if (s == 0 && !(loop == 0 && p == 0))
                    se_chain_load_pat(p);
                fw_cur_step       = (uint8_t)s;
                fw_motion_step    = (uint8_t)s;
                fw_seq_first_step = 0;
                se_post_step(1, s, 1);
                assert(se_loop_cnt == loop);
                if (s == 0) {
                    int before = play_step_sounded;
                    se_play_step();
                    assert((play_step_sounded - before) == (int)((loop % 4u) == p));
                }
            }
        }
    }

    /* Queuing a brand-new chain while playing resets se_loop_cnt to 0 */
    assert(se_loop_cnt == 7u);
    fw_pending_pat = 0u;
    se_chain_load_pat(0u);
    assert(se_loop_cnt == 0u);

    /* Editing a step in a chained pattern flushes to fw_pat_slots[fw_cur_pat] */
    fw_cur_pat = 2u;
    memcpy(fw_cur_pat_buf, fw_pat_slots + 2u * FW_PAT_SIZE, FW_PAT_SIZE);
    se_on_step_tap(1u << 9);
    se_toggle_rec(); /* insert note on step 9 of pattern 2 */
    assert(fw_pat_slots[2u * FW_PAT_SIZE + 0x18u + 9] & 0x80u);

    /* Press FUNC + TIME on step 9, then hold MEMORY -> flushes condition to slot 2 */
    press_func();
    se_knob_set_param(FW_PARAM_TIME, 1020u, 1); /* 8:8 = cond 114 */
    release_func();
    fw_mem_btn(1, 0);
    assert(fw_pat_slots[2u * FW_PAT_SIZE + 0x2E0u + 9] == 114u);
    fw_mem_btn(0, 0);

    /* CLEAR ALL zeroes fw_step_cond[0..15] */
    se_clear_all();
    assert(next_clear_all_calls == 1);
    for (int i = 0; i < 16; i++)
        assert(fw_step_cond[i] == 0u);
}

int main(void)
{
    test_entry_exit_and_modals();
    test_step_select_toggle_and_preview();
    test_func_lpg2_scales();
    test_func_time_prob_and_ab_encoding();
    test_playback_prob_and_skip_safety();
    test_ab_conditions_all_sequencer_modes();
    printf("test_step_edit: ALL PASSED (scales=14, conds=100%%+14 A:B, normal/active/bounce/chain)\n");
    return 0;
}
