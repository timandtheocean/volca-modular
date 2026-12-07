/*
 * Combined Bounce + Stochastic sequencer mode with random octave control.
 *
 * Engaged when BOTH BOUNCE (FUNC + step 11) and STOCH. (FUNC + step 12) are
 * active at the same time (stock 1.08 makes them mutually exclusive in
 * FUN_080111bc, even though both are independent bits in DAT_2000e0fc and
 * saved/restored per pattern).
 *
 * Behaviour when both BOUNCE (0x0400) and STOCH (0x0800) are enabled:
 *   - Step movement uses stock STOCH's rolled probability weights
 *     (DAT_2000d3ba/bb/bc: +1 forward, +2 skip, 0 repeat, -1 back) relative to
 *     the current bounce direction (DAT_2000d366: 0=forward, 1=reverse).
 *   - Reaching the first or last active step reflects cleanly instead of
 *     wrapping around, flipping the bounce direction (DAT_2000d366).
 *   - Holding FUNC and turning LPG2 CUTOFF (param 8 / CC 48) sets the random
 *     octave amount (0..1023) without changing LPG2 cutoff or sending CC 48:
 *       * fully closed (< 24)    : off (recorded octave)
 *       * low  (24..359)         : rising probability, +/-1 octave
 *       * mid  (360..699)        : rising probability, +/-1..2 octaves
 *       * high (700..991)        : high probability, full VCO octave range
 *       * fully open (>= 992)    : 100% full-range random octave switches
 *     All randomized octaves are bounded to the VCO's playable 0..6V / MIDI
 *     36..108 range for the active scale and tonic, and forwarded through
 *     seq_midi_out when both patches are built together.
 *
 * Hooks (see tools/patch.py):
 *   0x08011278  bl FUN_08012de8 -> bs_keep_stoch      (FUNC+11 keeps STOCH)
 *   0x0801128c  bl FUN_08012db4 -> bs_keep_bounce     (FUNC+12 keeps BOUNCE)
 *   0x08013860  bl FUN_080115e4 -> bs_pre_step        (snapshot step before advance)
 *   0x0801390a  bl FUN_08013768 -> bs_chain_load_pat  (detect chain pattern load)
 *   0x08013992  bl FUN_080013c8 -> bs_post_step       (Bounce+Stoch step override)
 *   0x08010828  bl FUN_080140d8 -> bs_knob_set_param  (chained: FUNC+LPG2 -> rand oct)
 *   0x080129c4  bl FUN_080127f0 -> bs_seq_note_on     (chained: randomize octave)
 */
#include "fw.h"

#define FW_SEQ_BOTH   (FW_SEQ_BOUNCE | FW_SEQ_STOCH)
#define OCT_DEADZONE  24u
#define OCT_LOW_END   360u
#define OCT_MID_END   700u
#define OCT_FULL      992u

/* Resolved by tools/patch.py via --defsym to either the next enabled patch's
 * hook on the same call site (e.g. knob_set_param / seq_note_on) or directly
 * to the stock firmware function. */
extern void bs_next_pre_step(void);
extern void bs_next_load_pat(uint32_t pat);
extern void bs_next_knob_set_param(int id, uint32_t val, int send_cc);
extern void bs_next_set_note(int oct, int key, int send_midi, uint32_t r3);

/* Zero-initialized .bss state in PRAM (cleared by Reset_Handler). */
static uint16_t bs_oct_amount;
static uint8_t  bs_old_step;
static uint8_t  bs_old_first;
static uint8_t  bs_chain_loaded;
static uint8_t  bs_step_pending;

static int bs_is_active(void)
{
    return (fw_step_rec == 0) && ((fw_seq_flags & FW_SEQ_BOTH) == FW_SEQ_BOTH);
}

/* ---- 1. Allow BOUNCE and STOCH to be selected simultaneously ---- */

void bs_keep_stoch(int enable)
{
    (void)enable;
    if (fw_seq_flags & FW_SEQ_STOCH)
        fw_func_leds |= FW_SEQ_STOCH;
}

void bs_keep_bounce(int enable)
{
    (void)enable;
    if (fw_seq_flags & FW_SEQ_BOUNCE)
        fw_func_leds |= FW_SEQ_BOUNCE;
}

/* ---- 2. Bounce + Stochastic step advancement ---- */

void bs_pre_step(void)
{
    bs_next_pre_step();
    bs_old_step     = fw_cur_step;
    bs_old_first    = fw_seq_first_step;
    bs_chain_loaded = 0;
    bs_step_pending = 1;
}

void bs_chain_load_pat(uint32_t pat)
{
    bs_chain_loaded = 1;
    bs_next_load_pat(pat);
}

static int next_active(int pos, int dir, uint16_t mask)
{
    for (int p = pos + dir; p >= 0 && p < 16; p += dir) {
        if ((mask >> p) & 1u)
            return p;
    }
    return -1;
}

static uint8_t bs_advance_step(uint8_t cur)
{
    uint16_t mask = fw_active_steps;
    if (mask == 0)
        mask = 0xFFFFu;

    int first_act = -1;
    int last_act  = -1;
    for (int i = 0; i < 16; i++) {
        if ((mask >> i) & 1u) {
            if (first_act < 0)
                first_act = i;
            last_act = i;
        }
    }
    if (first_act == last_act) {
        fw_cur_step = (uint8_t)first_act;
        return (uint8_t)first_act;
    }

    int bdir = fw_bounce_dir ? -1 : 1;
    uint8_t r = (uint8_t)fw_rand(0);
    int steps;
    int move_dir;

    if (r < fw_stoch_th0) {
        steps = 1;
        move_dir = bdir;
    } else if (r < fw_stoch_th1) {
        steps = 2;
        move_dir = bdir;
    } else if (r < fw_stoch_th2) {
        if (cur < 16 && ((mask >> cur) & 1u)) {
            fw_cur_step = cur;
            return cur;
        }
        steps = 1;
        move_dir = bdir;
    } else {
        steps = 1;
        move_dir = -bdir;
    }

    int pos = (int)cur;
    for (int k = 0; k < steps; k++) {
        int nxt = next_active(pos, move_dir, mask);
        if (nxt < 0) {
            /* Hit the boundary of the active-step range: reflect and flip bounce dir */
            fw_bounce_dir = (move_dir > 0) ? 1u : 0u;
            move_dir = -move_dir;
            nxt = next_active(pos, move_dir, mask);
            if (nxt < 0)
                nxt = first_act;
        }
        pos = nxt;
    }

    fw_cur_step = (uint8_t)pos;
    return (uint8_t)pos;
}

void bs_post_step(int layer, uint32_t step, int on)
{
    if (bs_step_pending) {
        bs_step_pending = 0;
        if (bs_is_active() && !bs_old_first && !bs_chain_loaded)
            step = bs_advance_step(bs_old_step);
    }
    fw_led_set(layer, step, on);
}

/* ---- 3. FUNC + LPG2 CUTOFF -> random octave amount ---- */

void bs_knob_set_param(int id, uint32_t val, int send_cc)
{
    if (id == FW_PARAM_LPG2 && (fw_btn_held & FW_BTN_FUNC)) {
        bs_oct_amount = (uint16_t)val;
        return;
    }
    bs_next_knob_set_param(id, val, send_cc);
}

/* ---- 4. Random octave selection on sequencer note output ---- */

static int bs_randomize_oct(int oct, int key)
{
    uint32_t amt = bs_oct_amount;
    if (amt < OCT_DEADZONE)
        return oct;

    uint32_t prob;
    if (amt >= OCT_FULL) {
        prob = 256u;
    } else {
        prob = ((amt - OCT_DEADZONE) * 256u) / (OCT_FULL - OCT_DEADZONE);
    }
    if ((uint32_t)(uint8_t)fw_rand(0) >= prob)
        return oct;

    uint32_t scale = fw_scale;
    if (scale >= 14u)
        return oct;
    int slen = (int)fw_scale_lens[scale];
    if (slen <= 0)
        return oct;

    /* Mirror FUN_080127f0 pitch math to find the exact playable octave bounds
     * keeping total semitones in [-24, +48] (0..6V VCO DAC, MIDI 36..108). */
    int k = key;
    int k_oct = 0;
    if (k < 3) {
        k += slen;
        k_oct = -1;
    }
    int q = (k - 3) / slen;
    k_oct += q;
    int deg = (k - 3) - slen * q;
    int semi = (int)fw_scale_notes[deg + (int)fw_scale_offs[scale]] + (int)fw_tonic;

    int min_eff = -4;
    while (min_eff * 12 + semi < -24)
        min_eff++;
    int max_eff = 4;
    while (max_eff * 12 + semi > 48)
        max_eff--;
    if (min_eff >= max_eff)
        return oct;

    int cur_eff = (scale == 13u) ? -(oct + k_oct) : (oct + k_oct);
    int new_eff;

    if (amt < OCT_LOW_END) {
        int delta = (fw_rand(0) & 1u) ? 1 : -1;
        new_eff = cur_eff + delta;
        if (new_eff < min_eff || new_eff > max_eff)
            new_eff = cur_eff - delta;
        if (new_eff < min_eff)
            new_eff = min_eff;
        else if (new_eff > max_eff)
            new_eff = max_eff;
    } else if (amt < OCT_MID_END) {
        int lo = cur_eff - 2;
        if (lo < min_eff) lo = min_eff;
        int hi = cur_eff + 2;
        if (hi > max_eff) hi = max_eff;
        if (cur_eff >= lo && cur_eff <= hi) {
            int span = hi - lo;
            if (span <= 0)
                return oct;
            new_eff = lo + (int)fw_rand((uint32_t)span);
            if (new_eff >= cur_eff)
                new_eff++;
        } else {
            new_eff = lo + (int)fw_rand((uint32_t)(hi - lo + 1));
        }
    } else {
        /* Full playable octave range (6+ octaves) */
        new_eff = min_eff + (int)fw_rand((uint32_t)(max_eff - min_eff + 1));
    }

    return (scale == 13u) ? (-new_eff - k_oct) : (new_eff - k_oct);
}

void bs_seq_note_on(int oct, int key, int send_midi, uint32_t r3)
{
    if (bs_is_active())
        oct = bs_randomize_oct(oct, key);
    bs_next_set_note(oct, key, send_midi, r3);
}
