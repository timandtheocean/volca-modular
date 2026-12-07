/* Host-side simulation of patches/chain_rec.c.
 * Build & run:
 *   gcc -O1 -Wall -Wextra -Werror -o /tmp/test_cr patches/test/test_chain_rec.c && /tmp/test_cr
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ---- stub firmware interface ---- */
#define FW_H

#define FW_PAT_SIZE 0x300u

static uint8_t  fw_pat_slots[16 * FW_PAT_SIZE];
static uint8_t  fw_cur_pat_buf[FW_PAT_SIZE];
static uint8_t  fw_cur_step;
static uint8_t  fw_step_rec;
static uint8_t  fw_prev_step;
static uint16_t fw_chain_mask;
static uint8_t  fw_cur_pat;
static uint8_t  fw_pending_pat = 0xFFu;
static uint8_t  fw_note_source;
static uint8_t  fw_rec_armed;
static uint8_t  fw_motion_step;
static uint8_t  fw_chain_first;
static uint16_t fw_dirty_flash;
static uint8_t  fw_motion_base[10 * 0x24u];
static uint16_t fw_motion_steps;

#define fw_motion_data (fw_cur_pat_buf + 0x60u) /* 0x2000e124 - 0x2000e0c4 = 0x60 */

static int led_flash_mask;
static int mem_led_calls;
static int single_save_slot = -1;
static int single_clear_calls;
static int motion_restore_calls;
static int step_rec_adv_stock_calls;

static void fw_memcpy(void *dst, const void *src, uint32_t len)
{
    memcpy(dst, src, len);
}

static void fw_led_set(int layer, uint32_t led, int on)
{
    (void)layer; (void)led; (void)on;
}

static void fw_led_flash(uint32_t led, int count)
{
    (void)count;
    led_flash_mask |= (1 << led);
}

static void fw_pre_step_hook(void) {}
static void fw_write_step(void) {}
static void fw_play_step(void) {}
static void fw_update_mem_led(int mode) { (void)mode; mem_led_calls++; }

static void fw_init_empty_pat(uint32_t pat)
{
    uint8_t *slot = fw_pat_slots + pat * FW_PAT_SIZE;
    memset(slot, 0, FW_PAT_SIZE);
    memcpy(slot, "PTHD", 4);
    memcpy(slot + 0x2FC, "PTFT", 4);
    *(uint16_t *)(slot + 0x30) = 0xFFFFu;
    slot[0x3B] = 0xFFu;
}

static void fw_clear_all(void) { single_clear_calls++; }

static void fw_toggle_rec(void)
{
    if (fw_rec_armed == 0) {
        if (fw_pending_pat == 0xFFu && fw_chain_mask == 0)
            fw_rec_armed = 1;
    } else {
        fw_rec_armed = 0;
    }
}

static void fw_step_rec_enter(void)
{
    fw_prev_step = 0xFFu;
    fw_step_rec  = 1;
    fw_cur_step  = 0;
}

static void fw_step_rec_exit(void)
{
    fw_step_rec = 0;
}

static void fw_step_rec_adv(int play_or_tie)
{
    (void)play_or_tie;
    step_rec_adv_stock_calls++;
    fw_prev_step = fw_cur_step;
    fw_cur_step  = (uint8_t)((fw_cur_step + 1u) & 0x0Fu);
}

static void fw_load_pattern(uint32_t pat)
{
    if (pat < 16u) {
        memcpy(fw_cur_pat_buf, fw_pat_slots + pat * FW_PAT_SIZE, FW_PAT_SIZE);
        fw_cur_pat = (uint8_t)pat;
    }
    fw_pending_pat = 0xFFu;
}

static void fw_save_pattern(uint32_t pat)
{
    memcpy(fw_pat_slots + pat * FW_PAT_SIZE, fw_cur_pat_buf, FW_PAT_SIZE);
    fw_cur_pat      = (uint8_t)pat;
    fw_dirty_flash |= (uint16_t)(1u << pat);
    fw_pending_pat  = 0xFFu;
    single_save_slot = (int)pat;
}

static void fw_motion_stop(void)
{
    for (uint32_t p = 0; p < 10u; p++)
        fw_motion_base[p * 0x24u] = 0;
    fw_motion_steps = 0;
}

/* Faithful model of stock FUN_080142fc(prev_step, cur_step, rev) */
static int fw_motion_end(int prev_step, uint32_t cur_step, int rev)
{
    int done = ((fw_motion_steps >> cur_step) & 1u) != 0;
    if (done)
        fw_motion_steps = 0;

    for (uint32_t p = 0; p < 10u; p++) {
        uint8_t *m = fw_motion_base + p * 0x24u;
        uint32_t val = *(uint32_t *)(m + 4u);
        if (m[0] == 2u) {
            if (prev_step >= 0) {
                uint32_t sub = (m[3] == 0u) ? 3u : 0u;
                fw_motion_data[(prev_step + (int)p * 16) * 4 + (int)sub] = (uint8_t)(val >> 2);
                m[0] = 1u;
            }
            if (done) {
                m[0] = 0u;
            } else {
                /* Start recording cur_step */
                for (int s = 0; s < 4; s++)
                    fw_motion_data[(cur_step + p * 16u) * 4u + (uint32_t)s] = (uint8_t)(val >> 2);
                m[0] = 2u;
                m[3] = (uint8_t)(rev != 0);
            }
        } else {
            if (done) {
                m[0] = 0u;
            } else if (m[0] == 1u) {
                for (int s = 0; s < 4; s++)
                    fw_motion_data[(cur_step + p * 16u) * 4u + (uint32_t)s] = (uint8_t)(val >> 2);
                m[0] = 2u;
                m[3] = (uint8_t)(rev != 0);
            }
        }
    }
    return done;
}

static void fw_motion_restore(void) { motion_restore_calls++; }

#include "../chain_rec.c"

static void init_all_patterns(void)
{
    for (uint32_t p = 0; p < 16u; p++) {
        fw_init_empty_pat(p);
        *(uint16_t *)(fw_pat_slots + p * FW_PAT_SIZE + 0x38u) = 0x1000u;
        /* Tag pattern slot 15 with sentinel marker to verify never clobbered */
        if (p == 15u)
            fw_pat_slots[p * FW_PAT_SIZE + 0x18u] = 0xAAu;
    }
    fw_dirty_flash = 0;
    fw_rec_armed   = 0;
    fw_step_rec    = 0;
    fw_pending_pat = 0xFFu;
    fw_motion_stop();
}

static void test_live_chain_recording(void)
{
    init_all_patterns();

    /* Chain patterns 0..3 (4 patterns = 64 steps) */
    fw_chain_mask  = 0x000Fu;
    fw_chain_first = 0;
    fw_load_pattern(0);

    /* Unlock check */
    assert(cr_allow_edit() == 0);

    /* Arm REC while chained (stock would refuse!) */
    cr_toggle_rec();
    assert(fw_rec_armed == 1 && fw_chain_mask == 0x000Fu);

    /* Simulate recording 64 steps (4 patterns x 16 steps) */
    for (uint32_t pat = 0; pat < 4u; pat++) {
        for (uint32_t step = 0; step < 16u; step++) {
            fw_motion_step = (uint8_t)step;
            cr_pre_step();
            /* Write unique note byte into active working buffer */
            fw_cur_pat_buf[0x18u + step] = (uint8_t)(0x80u | (pat << 4) | step);
            assert(cr_motion_step_end((int)step - 1, step, 0) == 0);
        }
        if (pat < 3u) {
            /* Chain advances to next pattern */
            cr_chain_load_pat(pat + 1u);
            assert(fw_cur_pat == pat + 1u);
        }
    }

    /* Stop playback while on pattern 3 -> flushes pattern 3! */
    cr_seq_stop_flush();
    cr_toggle_rec();
    assert(fw_rec_armed == 0);

    /* Press PLAY again -> restarts at pattern 0 without losing pattern 3 */
    cr_play_load_pat(0);
    assert(fw_cur_pat == 0);

    /* Verify all 4 patterns in SRAM contain all 64 recorded notes! */
    for (uint32_t pat = 0; pat < 4u; pat++) {
        for (uint32_t step = 0; step < 16u; step++) {
            uint8_t expected = (uint8_t)(0x80u | (pat << 4) | step);
            assert(fw_pat_slots[pat * FW_PAT_SIZE + 0x18u + step] == expected);
        }
    }

    /* Sentinel safety: newly queued chain while playing (fw_pending_pat != 0xFF,
     * stock temporarily sets fw_cur_pat = 15) must NOT clobber slot 15! */
    fw_cur_pat_buf[0x18u] = 0x55u;
    fw_cur_pat            = 15u;
    fw_pending_pat        = 0u;
    fw_chain_mask         = 0xFFFFu; /* even if slot 15 is in chain! */
    cr_chain_load_pat(0);
    assert(fw_pat_slots[15u * FW_PAT_SIZE + 0x18u] == 0xAAu);
}

static void test_full_chain_motion_recording(void)
{
    init_all_patterns();
    fw_chain_mask  = 0x000Fu;
    fw_chain_first = 0;
    fw_load_pattern(0);
    cr_toggle_rec();
    assert(fw_rec_armed == 1);

    /* Start twisting param 2 on Pattern 0, step 4 */
    uint32_t pat  = 0;
    uint32_t step = 4;
    fw_motion_base[2 * 0x24u + 0] = 2u;
    fw_motion_base[2 * 0x24u + 3] = 0u;
    *(uint32_t *)(fw_motion_base + 2 * 0x24u + 4) = 100u << 2;
    fw_motion_steps = (uint16_t)(1u << 4);
    for (int s = 0; s < 4; s++)
        fw_motion_data[(4u + 2u * 16u) * 4u + (uint32_t)s] = 100u;

    /* Walk 64 steps across patterns 0 -> 1 -> 2 -> 3 -> 0 back to step 4 */
    int stopped_at = -1;
    for (int tick = 1; tick <= 64; tick++) {
        uint32_t prev_step = step;
        fw_motion_step = (uint8_t)prev_step;
        cr_pre_step();

        /* Update knob value steadily per tick */
        uint32_t v = (uint32_t)(100 + tick);
        *(uint32_t *)(fw_motion_base + 2 * 0x24u + 4) = v << 2;

        step = (step + 1u) & 0x0Fu;
        if (step == 0) {
            pat = (pat + 1u) & 3u;
            cr_chain_load_pat(pat);
        }
        int res = cr_motion_step_end((int)prev_step, step, 0);
        if (res != 0) {
            stopped_at = tick;
            cr_stop_rec_flush();
            break;
        }
    }

    /* Must complete exactly 1 full 64-step chain cycle (not 16 steps!) */
    assert(stopped_at == 64);
    assert(fw_rec_armed == 0);
    assert(cr_motion_active == 0);

    /* Verify Pattern 0 step 15 trailing sub-step got Pattern 0's value (tick 12 -> 112),
     * and Pattern 1 step 15 was NOT overwritten by Pattern 0's step 15! */
    uint8_t p0_s15_sub3 = fw_pat_slots[0 * FW_PAT_SIZE + 0x60u + (15u + 2u * 16u) * 4u + 3u];
    uint8_t p1_s0_sub0  = fw_pat_slots[1 * FW_PAT_SIZE + 0x60u + (0u  + 2u * 16u) * 4u + 0u];
    uint8_t p1_s15_sub3 = fw_pat_slots[1 * FW_PAT_SIZE + 0x60u + (15u + 2u * 16u) * 4u + 3u];
    assert(p0_s15_sub3 == 112u);
    assert(p1_s0_sub0  == 112u);
    assert(p1_s15_sub3 == 128u);
}

static void test_step_rec_clear_and_save(void)
{
    init_all_patterns();
    fw_chain_mask  = 0x000Fu;
    fw_chain_first = 0;

    /* Put old notes in slots 0..4 (4 is outside the chain) */
    for (uint32_t p = 0; p < 5u; p++)
        fw_pat_slots[p * FW_PAT_SIZE + 0x18u] = (uint8_t)(0x90u + p);
    fw_load_pattern(2);

    /* CLEAR ALL while chained clears slots 0..3, leaves slot 4 untouched! */
    cr_clear_all();
    for (uint32_t p = 0; p < 4u; p++) {
        assert(fw_pat_slots[p * FW_PAT_SIZE + 0x18u] == 0u);
        assert(*(uint16_t *)(fw_pat_slots + p * FW_PAT_SIZE + 0x30u) == 0xFFFFu);
        assert(*(uint16_t *)(fw_pat_slots + p * FW_PAT_SIZE + 0x38u) == 0x1000u);
    }
    assert(fw_pat_slots[4 * FW_PAT_SIZE + 0x18u] == 0x94u);

    /* Enter Step Rec from pattern 2 -> jumps to chain first (pattern 0) */
    cr_step_rec_enter();
    assert(fw_step_rec == 1 && fw_cur_pat == 0 && fw_cur_step == 0);

    /* Step-record 64 notes across all 4 chained patterns */
    led_flash_mask = 0;
    for (uint32_t idx = 0; idx < 64u; idx++) {
        uint32_t pat  = idx / 16u;
        uint32_t step = idx % 16u;
        assert(fw_cur_pat == pat && fw_cur_step == step);
        fw_cur_pat_buf[0x18u + step] = (uint8_t)(0xC0u + idx);
        cr_step_rec_adv(0);
    }
    /* Wrapped cleanly back to pattern 0, step 0, flashing pattern LEDs 0..3 */
    assert(fw_cur_pat == 0 && fw_cur_step == 0);
    assert(led_flash_mask == 0x000Fu);

    /* Edit pattern 0 step 0 and exit Step Rec -> flushes pattern 0 */
    fw_cur_pat_buf[0x18u + 0] = 0xEEu;
    cr_step_rec_exit();
    assert(fw_step_rec == 0);
    assert(fw_pat_slots[0 * FW_PAT_SIZE + 0x18u + 0] == 0xEEu);
    assert(fw_pat_slots[3 * FW_PAT_SIZE + 0x18u + 15] == (uint8_t)(0xC0u + 63u));

    /* Whole-chain WRITE: tapping slot 0 (inside chain) marks slots 0..3 dirty */
    led_flash_mask = 0;
    fw_dirty_flash = 0;
    fw_cur_pat_buf[0x18u + 1] = 0xEFu;
    cr_save_pat(0);
    assert(fw_dirty_flash == 0x000Fu);
    assert(fw_pat_slots[0 * FW_PAT_SIZE + 0x18u + 1] == 0xEFu);
    assert(led_flash_mask == 0x000Eu); /* slots 1, 2, 3 flashed (stock flashes 0) */
    assert(fw_chain_mask == 0x000Fu);  /* chain stays active! */

    /* Tapping slot 7 (outside chain) does single-pattern save to slot 7 */
    single_save_slot = -1;
    cr_save_pat(7);
    assert(single_save_slot == 7);
    assert((fw_dirty_flash & (1u << 7)) != 0);
}

int main(void)
{
    test_live_chain_recording();
    test_full_chain_motion_recording();
    test_step_rec_clear_and_save();
    printf("chain_rec simulation: all checks passed (live, 64-step motion, step-rec, clear, save)\n");
    return 0;
}
