/* Host-side simulation of patches/bounce_stoch.c.
 * Build & run:
 *   gcc -O1 -Wall -Wextra -Werror -o /tmp/test_bs patches/test/test_bounce_stoch.c && /tmp/test_bs
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ---- stub firmware interface (prevents patches/fw.h from being used) ---- */
#define FW_H

#define FW_BTN_FUNC   0x80u
#define FW_SEQ_BOUNCE 0x0400u
#define FW_SEQ_STOCH  0x0800u
#define FW_PARAM_LPG2 8

static uint8_t  fw_btn_held;
static uint16_t fw_func_leds;
static uint8_t  fw_cur_step;
static uint8_t  fw_step_rec;
static uint8_t  fw_bounce_dir;
static uint8_t  fw_stoch_th0 = 100;
static uint8_t  fw_stoch_th1 = 165;
static uint8_t  fw_stoch_th2 = 210;
static uint8_t  fw_seq_first_step;
static uint16_t fw_active_steps = 0xFFFFu;
static uint16_t fw_seq_flags;
static uint8_t  fw_scale;
static uint8_t  fw_tonic;

/* Exact scale tables extracted from firmware 1.08 (0x0801ac5e) */
static const uint8_t fw_scale_lens[14] = {
    12, 7, 7, 7, 7, 7, 7, 7, 7, 6, 5, 5, 5, 12
};
static const uint8_t fw_scale_offs[14] = {
    0, 12, 19, 26, 33, 40, 47, 54, 61, 68, 74, 79, 84, 89
};
static const int8_t fw_scale_notes[] = {
    /* 0: Chromatic (12) */
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
    /* 1: Major (7) */
    0, 2, 4, 5, 7, 9, 11,
    /* 2: Minor (7) */
    0, 2, 3, 5, 7, 8, 10,
    /* 3: Harmonic minor (7) */
    0, 2, 3, 5, 7, 8, 11,
    /* 4: Melodic minor (7) */
    0, 2, 3, 5, 7, 9, 11,
    /* 5: Dorian (7) */
    0, 2, 3, 5, 7, 9, 10,
    /* 6: Phrygian (7) */
    0, 1, 3, 5, 7, 8, 10,
    /* 7: Lydian (7) */
    0, 2, 4, 6, 7, 9, 11,
    /* 8: Exotic1 (7) */
    0, 1, 3, 6, 7, 8, 11,
    /* 9: Exotic2 / Whole tone (6) */
    0, 2, 4, 6, 8, 10,
    /* 10: Japanese (5) */
    0, 1, 5, 7, 8,
    /* 11: Minor penta (5) */
    0, 3, 5, 7, 10,
    /* 12: Major penta (5) */
    0, 2, 4, 7, 9,
    /* 13: Chromatic Reverse (12) */
    0, -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11,
};

/* Stock firmware xorshift128 (FUN_080144d0 / FUN_08014504) */
static uint32_t rng_x = 0x075bcd15u;
static uint32_t rng_y = 0x159a55e5u;
static uint32_t rng_z = 0x1f123bb5u;
static uint32_t rng_w = 0x05491333u;

static int      rng_override_cnt;
static uint32_t rng_override_vals[8];

static uint32_t fw_rand(uint32_t range)
{
    uint32_t r;
    if (rng_override_cnt > 0) {
        r = rng_override_vals[0];
        memmove(&rng_override_vals[0], &rng_override_vals[1],
                (size_t)(--rng_override_cnt) * sizeof(uint32_t));
    } else {
        uint32_t t = rng_x ^ (rng_x << 11);
        rng_x = rng_y;
        rng_y = rng_z;
        rng_z = rng_w;
        rng_w = rng_w ^ (rng_w >> 19) ^ t ^ (t >> 8);
        r = rng_w;
    }
    return range ? (r % range) : r;
}

static uint32_t last_led_step;
static int      led_calls;
static int      pre_step_calls;
static int      load_pat_calls;
static int      param_calls;
static int      last_param_id;
static uint32_t last_param_val;
static int      note_calls;
static int      last_note_oct;
static int      last_note_key;

static void fw_led_set(int layer, uint32_t led, int on)
{
    (void)layer; (void)on;
    last_led_step = led;
    led_calls++;
}
void bs_next_pre_step(void) { pre_step_calls++; }
void bs_next_load_pat(uint32_t pat) { (void)pat; load_pat_calls++; }

void bs_next_knob_set_param(int id, uint32_t val, int send_cc)
{
    (void)send_cc;
    param_calls++;
    last_param_id  = id;
    last_param_val = val;
}

void bs_next_set_note(int oct, int key, int send_midi, uint32_t r3)
{
    (void)send_midi; (void)r3;
    note_calls++;
    last_note_oct = oct;
    last_note_key = key;
}

/* Compute exact MIDI pitch produced by stock FUN_080127f0(oct, key) */
static int compute_midi(int oct, int key)
{
    int slen = (int)fw_scale_lens[fw_scale];
    if (key < 3) {
        key += slen;
        oct -= 1;
    }
    int q = (key - 3) / slen;
    oct += q;
    int deg = (key - 3) - slen * q;
    int semi = (int)fw_scale_notes[deg + (int)fw_scale_offs[fw_scale]];
    if (fw_scale == 13u)
        oct = -oct;
    return oct * 12 + (int)fw_tonic + semi + 60;
}

#include "../bounce_stoch.c"

static void test_toggle_coexistence(void)
{
    /* STOCH is ON, user enables BOUNCE -> stock clears STOCH LED bit then calls bs_keep_stoch */
    fw_seq_flags = FW_SEQ_STOCH;
    fw_func_leds = FW_SEQ_STOCH;
    fw_func_leds &= (uint16_t)~FW_SEQ_STOCH;
    bs_keep_stoch(0);
    assert(fw_func_leds == FW_SEQ_STOCH);
    assert(fw_seq_flags == FW_SEQ_STOCH);

    /* BOUNCE is ON, user enables STOCH -> stock clears BOUNCE LED bit then calls bs_keep_bounce */
    fw_seq_flags = FW_SEQ_BOUNCE;
    fw_func_leds = FW_SEQ_BOUNCE;
    fw_func_leds &= (uint16_t)~FW_SEQ_BOUNCE;
    bs_keep_bounce(0);
    assert(fw_func_leds == FW_SEQ_BOUNCE);
    assert(fw_seq_flags == FW_SEQ_BOUNCE);

    /* Neither is ON -> keep helpers leave LEDs cleared */
    fw_seq_flags = 0;
    fw_func_leds = 0;
    bs_keep_stoch(0);
    bs_keep_bounce(0);
    assert(fw_func_leds == 0);
}

static void test_bounce_stoch_stepping(void)
{
    fw_seq_flags = FW_SEQ_BOTH;
    fw_step_rec  = 0;
    fw_active_steps = 0xFFFFu;
    fw_bounce_dir = 0;

    /* 1. First step after PLAY: keep stock's step (0) */
    fw_cur_step = 15;
    fw_seq_first_step = 1;
    bs_pre_step();
    fw_cur_step = 0;
    fw_seq_first_step = 0;
    bs_post_step(1, 0, 1);
    assert(fw_cur_step == 0 && last_led_step == 0);

    /* 2. Pattern chain load: keep stock's chain-reset step (0) */
    fw_cur_step = 12;
    bs_pre_step();
    bs_chain_load_pat(1);
    fw_cur_step = 0;
    bs_post_step(1, 0, 1);
    assert(fw_cur_step == 0 && last_led_step == 0);

    /* 3. Deterministic wall reflection tests on active steps {2, 5, 9, 13} */
    fw_active_steps = (1u << 2) | (1u << 5) | (1u << 9) | (1u << 13);

    /* At step 13 going forward (+1 roll): reflects to 9 and flips bounce_dir = 1 */
    fw_cur_step = 13; fw_bounce_dir = 0;
    bs_pre_step();
    rng_override_vals[0] = 10; rng_override_cnt = 1; /* < th0 => +1 */
    bs_post_step(1, 2, 1);
    assert(fw_cur_step == 9 && fw_bounce_dir == 1 && last_led_step == 9);

    /* At step 9 going forward (+2 skip): hop1 -> 13, hop2 hits wall -> reflects to 9, dir = 1 */
    fw_cur_step = 9; fw_bounce_dir = 0;
    bs_pre_step();
    rng_override_vals[0] = 120; rng_override_cnt = 1; /* th0..th1 => +2 */
    bs_post_step(1, 2, 1);
    assert(fw_cur_step == 9 && fw_bounce_dir == 1);

    /* At step 2 going backward (+1 in reverse): reflects to 5 and flips bounce_dir = 0 */
    fw_cur_step = 2; fw_bounce_dir = 1;
    bs_pre_step();
    rng_override_vals[0] = 10; rng_override_cnt = 1;
    bs_post_step(1, 13, 1);
    assert(fw_cur_step == 5 && fw_bounce_dir == 0);

    /* Repeat roll stays on current active step */
    fw_cur_step = 5; fw_bounce_dir = 0;
    bs_pre_step();
    rng_override_vals[0] = 180; rng_override_cnt = 1; /* th1..th2 => repeat */
    bs_post_step(1, 9, 1);
    assert(fw_cur_step == 5 && fw_bounce_dir == 0);

    /* Reverse-against-bounce roll (-bdir) at step 5 while going forward -> step 2 */
    fw_cur_step = 5; fw_bounce_dir = 0;
    bs_pre_step();
    rng_override_vals[0] = 240; rng_override_cnt = 1; /* >= th2 => -bdir */
    bs_post_step(1, 9, 1);
    assert(fw_cur_step == 2 && fw_bounce_dir == 0);

    /* 4. Long random walk on sparse mask: never wraps, only hits active steps, flips both ways */
    int flips_to_rev = 0, flips_to_fwd = 0;
    fw_cur_step = 2; fw_bounce_dir = 0;
    for (int i = 0; i < 2000; i++) {
        uint8_t prev = fw_cur_step;
        uint8_t prev_dir = fw_bounce_dir;
        bs_pre_step();
        bs_post_step(1, 0, 1);
        assert((fw_active_steps >> fw_cur_step) & 1u);
        /* On {2,5,9,13}, wrapping 13->2 or 2->13 in 1 step is impossible */
        assert(!(prev == 13 && fw_cur_step == 2));
        assert(!(prev == 2 && fw_cur_step == 13));
        if (prev_dir == 0 && fw_bounce_dir == 1) flips_to_rev++;
        if (prev_dir == 1 && fw_bounce_dir == 0) flips_to_fwd++;
    }
    assert(flips_to_rev > 30 && flips_to_fwd > 30);

    /* 5. Single active step, 0 mask, and inactive current step safety */
    fw_active_steps = (1u << 7);
    fw_cur_step = 7;
    bs_pre_step();
    bs_post_step(1, 7, 1);
    assert(fw_cur_step == 7);

    fw_active_steps = 0; /* stock convention: 0 == all 16 active */
    fw_cur_step = 15; fw_bounce_dir = 0;
    bs_pre_step();
    rng_override_vals[0] = 10; rng_override_cnt = 1;
    bs_post_step(1, 0, 1);
    assert(fw_cur_step == 14 && fw_bounce_dir == 1);

    /* Current step disabled mid-play, repeat rolled -> moves to valid active step */
    fw_active_steps = (1u << 3) | (1u << 11);
    fw_cur_step = 1; fw_bounce_dir = 0;
    bs_pre_step();
    rng_override_vals[0] = 180; rng_override_cnt = 1;
    bs_post_step(1, 0, 1);
    assert(fw_cur_step == 3);

    /* Mode off (STOCH only): does NOT override stock step */
    fw_seq_flags = FW_SEQ_STOCH;
    fw_cur_step = 15;
    bs_pre_step();
    fw_cur_step = 0; /* stock wrapped */
    bs_post_step(1, 0, 1);
    assert(fw_cur_step == 0 && last_led_step == 0);
}

static void test_knob_and_random_octaves(void)
{
    /* FUNC + LPG2 (param 8) is intercepted */
    param_calls = 0;
    fw_btn_held = FW_BTN_FUNC;
    bs_knob_set_param(FW_PARAM_LPG2, 777, 1);
    assert(param_calls == 0);
    assert(bs_oct_amount == 777);

    /* FUNC + other knob (param 7 = LPG1) passes through */
    bs_knob_set_param(7, 333, 1);
    assert(param_calls == 1 && last_param_id == 7 && last_param_val == 333);

    /* LPG2 without FUNC passes through and keeps bs_oct_amount intact */
    fw_btn_held = 0;
    bs_knob_set_param(FW_PARAM_LPG2, 111, 1);
    assert(param_calls == 2 && last_param_id == FW_PARAM_LPG2 && last_param_val == 111);
    assert(bs_oct_amount == 777);

    /* Random octaves off when amount < OCT_DEADZONE */
    fw_seq_flags = FW_SEQ_BOTH;
    fw_step_rec  = 0;
    fw_scale     = 0; /* Chromatic */
    fw_tonic     = 0; /* C */
    bs_oct_amount = 0;
    for (int i = 0; i < 200; i++) {
        bs_seq_note_on(0, 3, 0, 0);
        assert(last_note_oct == 0);
    }

    /* Low amount (200): some jumps, strictly +/-1 octave */
    bs_oct_amount = 200;
    int changed = 0;
    for (int i = 0; i < 1000; i++) {
        bs_seq_note_on(0, 3, 0, 0);
        int d = last_note_oct - 0;
        assert(d >= -1 && d <= 1);
        if (d != 0) changed++;
    }
    assert(changed > 80 && changed < 400);

    /* Mid amount (550): higher probability, strictly within +/-2 octaves */
    bs_oct_amount = 550;
    int saw_two = 0;
    changed = 0;
    for (int i = 0; i < 1000; i++) {
        bs_seq_note_on(0, 3, 0, 0);
        int d = last_note_oct - 0;
        assert(d >= -2 && d <= 2);
        if (d != 0) changed++;
        if (d == 2 || d == -2) saw_two++;
    }
    assert(changed > 400 && changed < 700 && saw_two > 100);

    /* Fully open (1023): hits entire playable range across ALL scales, tonics, keys */
    bs_oct_amount = 1023;
    int seen_oct[10] = {0};
    fw_scale = 0; fw_tonic = 0; /* C4 -> MIDI 36..108 => oct -2..+4 (7 octaves!) */
    for (int i = 0; i < 2000; i++) {
        bs_seq_note_on(0, 3, 0, 0);
        int midi = compute_midi(last_note_oct, 3);
        assert(midi >= 36 && midi <= 108);
        assert((midi - 60) % 12 == 0);
        seen_oct[last_note_oct + 4]++;
    }
    for (int o = -2; o <= 4; o++)
        assert(seen_oct[o + 4] > 150);

    /* Exhaustive bounds check across all 14 scales, 12 tonics, 16 keys, oct -1..+1 */
    for (uint8_t sc = 0; sc < 14; sc++) {
        fw_scale = sc;
        for (uint8_t ton = 0; ton < 12; ton++) {
            fw_tonic = ton;
            for (int key = 0; key < 16; key++) {
                for (int oct = -1; oct <= 1; oct++) {
                    int base_midi = compute_midi(oct, key);
                    for (int rep = 0; rep < 4; rep++) {
                        bs_seq_note_on(oct, key, 0, 0);
                        int midi = compute_midi(last_note_oct, key);
                        assert(midi >= 36 && midi <= 108);
                        /* Must preserve pitch class (exact octave multiple)! */
                        assert(((midi - base_midi) % 12) == 0);
                    }
                }
            }
        }
    }

    /* Inactive when only BOUNCE or only STOCH or step-recording */
    fw_scale = 0; fw_tonic = 0;
    fw_seq_flags = FW_SEQ_BOUNCE;
    bs_seq_note_on(0, 3, 0, 0);
    assert(last_note_oct == 0);

    fw_seq_flags = FW_SEQ_BOTH;
    fw_step_rec  = 1;
    bs_seq_note_on(0, 3, 0, 0);
    assert(last_note_oct == 0);
}

int main(void)
{
    test_toggle_coexistence();
    test_bounce_stoch_stepping();
    test_knob_and_random_octaves();
    printf("bounce_stoch simulation: all checks passed (%d notes, %d steps)\n",
           note_calls, led_calls);
    return 0;
}
