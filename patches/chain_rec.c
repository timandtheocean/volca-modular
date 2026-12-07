/*
 * Pattern-chain recording (live REC, motion REC, step REC, chain clear & save).
 *
 * Stock 1.08 keeps all 16 patterns in SRAM (0x20008000, 16 x 0x300 bytes) and
 * edits the active pattern in a 0x300-byte working buffer (0x2000e0c4). It
 * refuses to record or edit whenever a pattern chain is active (DAT_2000d372
 * != 0), and overwrites 0x2000e0c4 on every chain transition without writing
 * edits back to the departing slot.
 *
 * New behaviour when a pattern chain is active (MEMORY + first & last step):
 *   - Live recording (REC + PLAY, or REC while playing) works continuously
 *     across every pattern in the chain (e.g. 4 chained patterns = 64 steps).
 *   - Motion recording spans the entire chain and auto-stops cleanly after one
 *     full chain cycle instead of stopping after 16 steps or bleeding across
 *     pattern boundaries.
 *   - Step recording (FUNC + REC) starts on the first pattern of the chain and
 *     automatically advances from step 16 into step 1 of the next chained
 *     pattern (flashing that pattern's step LED as feedback).
 *   - FUNC + step edits (Active Step, Randomize, Bounce/Stoch, Scale, ...) are
 *     unlocked while chained, and changes persist in RAM across chain loops.
 *   - FUNC + step 16 (CLEAR ALL) clears every pattern in the active chain into
 *     a blank multi-bar canvas (single-pattern undo still works when unchained).
 *   - FUNC + MEMORY (WRITE) -> tap any step in the chain flushes the current
 *     pattern and marks ALL chained slots dirty for flash persistence at
 *     power-off (blinking all saved chain LEDs), keeping the chain active.
 *     Tapping a slot outside the chain saves just the current pattern there.
 */
#include "fw.h"

static uint8_t cr_prev_motion_step;
static uint8_t cr_just_switched_pat;
static uint8_t cr_motion_active;
static uint8_t cr_motion_start_pat;

/* Copy the working pattern buffer back into its SRAM slot when chained. */
static void cr_flush_cur_pat(void)
{
    uint32_t cur = fw_cur_pat;
    if (fw_chain_mask != 0 && cur < 16u && ((fw_chain_mask >> cur) & 1u))
        fw_memcpy(fw_pat_slots + cur * FW_PAT_SIZE, fw_cur_pat_buf, FW_PAT_SIZE);
}

static uint32_t cr_next_chain_pat(uint32_t cur)
{
    uint16_t mask = fw_chain_mask;
    for (uint32_t p = cur + 1u; p < 16u; p++) {
        if ((mask >> p) & 1u)
            return p;
    }
    for (uint32_t p = 0; p <= cur && p < 16u; p++) {
        if ((mask >> p) & 1u)
            return p;
    }
    return fw_chain_first;
}

/* ---- 1. Unlock FUNC + REC / PLAY / MEMORY / step edits while chained ---- */

uint32_t cr_allow_edit(void)
{
    return 0;
}

/* ---- 2. Live REC arm/disarm & flush on stop / PLAY restart ---- */

void cr_toggle_rec(void)
{
    if (fw_rec_armed == 0) {
        if (fw_pending_pat == 0xFFu) {
            uint16_t saved = fw_chain_mask;
            fw_chain_mask = 0;
            fw_toggle_rec();
            fw_chain_mask = saved;
            cr_motion_active = 0;
            return;
        }
        fw_toggle_rec();
        return;
    }
    cr_flush_cur_pat();
    cr_motion_active = 0;
    fw_toggle_rec();
}

void cr_stop_rec_flush(void)
{
    cr_flush_cur_pat();
    cr_motion_active = 0;
    fw_toggle_rec();
}

void cr_seq_stop_flush(void)
{
    cr_flush_cur_pat();
    cr_motion_active     = 0;
    cr_just_switched_pat = 0;
    fw_motion_restore();
}

void cr_play_load_pat(uint32_t pat)
{
    cr_flush_cur_pat();
    cr_motion_active     = 0;
    cr_just_switched_pat = 0;
    fw_load_pattern(pat);
}

/* ---- 3. Playback chain transitions & full-chain motion recording ---- */

void cr_pre_step(void)
{
    fw_pre_step_hook();
    cr_prev_motion_step  = fw_motion_step;
    cr_just_switched_pat = 0;
}

void cr_chain_load_pat(uint32_t pat)
{
    /* When fw_pending_pat != 0xFF, stock set fw_cur_pat = 0x0F as a sentinel
     * before loading the first pattern of a newly selected chain: do NOT flush. */
    if (fw_pending_pat == 0xFFu) {
        if (fw_rec_armed != 0) {
            if (fw_motion_steps != 0 && !cr_motion_active) {
                cr_motion_active    = 1;
                cr_motion_start_pat = fw_cur_pat;
            }
            if (cr_prev_motion_step < 16u) {
                for (uint32_t p = 0; p < 10u; p++) {
                    volatile uint8_t *m = fw_motion_base + p * 0x24u;
                    if (m[0] == 2u) {
                        uint32_t sub = (m[3] == 0u) ? 3u : 0u;
                        uint32_t val = *(volatile uint32_t *)(m + 4u);
                        fw_motion_data[(cr_prev_motion_step + p * 16u) * 4u + sub] =
                            (uint8_t)(val >> 2);
                        /* Re-arm so FUN_080142fc starts recording on new pat step 0 */
                        m[0] = 1u;
                    }
                }
            }
        }
        cr_flush_cur_pat();
    } else {
        cr_motion_active = 0;
    }
    cr_just_switched_pat = 1;
    fw_load_pattern(pat);
}

int cr_motion_step_end(int prev_step, uint32_t cur_step, int rev)
{
    if (cr_just_switched_pat) {
        cr_just_switched_pat = 0;
        prev_step = -1;
    }

    if (fw_chain_mask == 0) {
        cr_motion_active = 0;
        return fw_motion_end(prev_step, cur_step, rev);
    }

    if (fw_motion_steps != 0 && !cr_motion_active) {
        cr_motion_active    = 1;
        cr_motion_start_pat = fw_cur_pat;
    }

    if (cr_motion_active && fw_cur_pat != cr_motion_start_pat) {
        uint16_t bit = fw_motion_steps & (uint16_t)(1u << (cur_step & 0x0Fu));
        fw_motion_steps &= (uint16_t)~bit;
        int res = fw_motion_end(prev_step, cur_step, rev);
        fw_motion_steps |= bit;
        return res;
    }

    int res = fw_motion_end(prev_step, cur_step, rev);
    if (res != 0)
        cr_motion_active = 0;
    return res;
}

/* ---- 4. Multi-pattern Step Recording (FUNC + REC) ---- */

void cr_step_rec_enter(void)
{
    if (fw_chain_mask != 0 && fw_cur_pat != fw_chain_first) {
        cr_flush_cur_pat();
        fw_load_pattern(fw_chain_first);
    }
    fw_step_rec_enter();
}

void cr_step_rec_exit(void)
{
    cr_flush_cur_pat();
    fw_step_rec_exit();
}

void cr_step_rec_adv(int play_or_tie)
{
    if (fw_step_rec == 0 || fw_chain_mask == 0 || fw_cur_step != 15u) {
        fw_step_rec_adv(play_or_tie);
        return;
    }

    if (play_or_tie != 0 && fw_note_source < 0x10u)
        fw_play_step();
    fw_led_set(2, 15u, 0);
    cr_flush_cur_pat();

    uint32_t next = cr_next_chain_pat(fw_cur_pat);
    fw_load_pattern(next);
    fw_prev_step = 0xFFu;
    fw_cur_step  = 0u;
    fw_led_set(2, 0u, 1);
    fw_led_flash(next, 2);

    if (play_or_tie != 0 && fw_note_source >= 0x10u)
        fw_write_step();
}

/* ---- 5. Whole-chain WRITE (FUNC + MEMORY) & CLEAR ALL (FUNC + 16) ---- */

void cr_save_pat(uint32_t slot)
{
    if (fw_chain_mask != 0 && slot < 16u && ((fw_chain_mask >> slot) & 1u)) {
        cr_flush_cur_pat();
        fw_dirty_flash |= fw_chain_mask;
        fw_pending_pat  = 0xFFu;
        for (uint32_t p = 0; p < 16u; p++) {
            if (p != slot && ((fw_chain_mask >> p) & 1u))
                fw_led_flash(p, 4);
        }
        fw_update_mem_led(1);
        return;
    }
    fw_save_pattern(slot);
}

void cr_clear_all(void)
{
    if (fw_chain_mask == 0) {
        fw_clear_all();
        return;
    }
    uint16_t mask = fw_chain_mask;
    for (uint32_t p = 0; p < 16u; p++) {
        if ((mask >> p) & 1u) {
            fw_init_empty_pat(p);
            *(volatile uint16_t *)(fw_pat_slots + p * FW_PAT_SIZE + 0x38u) = 0x1000u;
        }
    }
    fw_load_pattern(fw_cur_pat);
    fw_motion_stop();
    fw_motion_restore();
    cr_motion_active = 0;
}
