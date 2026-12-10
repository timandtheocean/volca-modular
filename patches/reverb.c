/*
 * Korg Volca Modular "SPACE OUT" — Beads / Dattorro Stereo Algorithmic Reverb
 *
 * Ported from SoundTracker (src/core/fx/st-fx-reverb.c).
 *
 * Builds both as:
 *   1. A portable C module for any standalone C/C++ audio app:
 *        cc -O2 -c patches/reverb.c
 *   2. An in-place Volca Modular firmware replacement via tools/patch.py:
 *        python3 tools/patch.py reverb
 *
 * Panel control on Volca Modular:
 *   - SPACE OUT knob + CV : Reverb Wet/Dry + Decay Time + Damping macro
 *   - [MEMORY] + SPACE OUT: Select Beads Quality Mode 1-4 (lights Step LED 1-4:
 *                           1=Hi-Fi, 2=Clouds, 3=Tape, 4=Cassette), Catch-protected
 *                           and saved per pattern in fw_cs_flags bits 6-7.
 *
 * Hooks when built into firmware (see tools/patch.py):
 *   0x08014cf6  bl FUN_08015dc4  -> reverb_init
 *   0x0801405e  bl FUN_08016652  -> reverb_set_param
 *   0x0801013c  .word 0x08016041 -> reverb_process (DMA1_Stream4_IRQHandler)
 *   0x08010828  bl fw_set_param  -> rvb_knob_set_param -> rvb_next_knob_set_param
 */
#include "reverb.h"

#ifdef __ARM_EABI__
#include "fw.h"
#define REVERB_SECT   __attribute__((section(".text.reverb")))
#define REVERB_RODATA __attribute__((section(".rodata.reverb")))
#define VM_RVB_API    static
#define VM_HW_REVERB  ((vm_reverb_t *)0x20000000u)
#else
#define REVERB_SECT
#define REVERB_RODATA
#define VM_RVB_API
#endif

/* Compile-time check that state + 12 Dattorro delay buffers fit inside 0x20000000..0x20008000 */
typedef char vm_reverb_sram_fit_check[(sizeof(vm_reverb_t) <= 0x8000u) ? 1 : -1];

/* Per-Quality-Mode voicing tables (0=Hi-Fi, 1=Clouds, 2=Tape, 3=Cassette) */
static const float REVERB_RODATA rvb_q_in_lp[4]     = { 0.88f, 0.68f, 0.50f, 0.34f };
static const float REVERB_RODATA rvb_q_damp_bias[4] = { 0.00f, 0.14f, 0.26f, 0.40f };
static const float REVERB_RODATA rvb_q_tank_sat[4]  = { 0.00f, 0.18f, 0.35f, 0.58f };
static const float REVERB_RODATA rvb_q_mod_amp[4]   = { 4.50f, 6.00f, 7.50f, 9.50f };
static const float REVERB_RODATA rvb_q_tone_max[4]  = { 0.85f, 0.65f, 0.42f, 0.18f };

/* Clamp float to [-1.0f, 1.0f] */
static inline float reverb_clamp1(float x)
{
    if (x >= 1.0f)
        return 1.0f;
    if (x <= -1.0f)
        return -1.0f;
    return x;
}

/* Clamp float to [lo, hi] */
static inline float reverb_clamp(float x, float lo, float hi)
{
    if (x >= hi)
        return hi;
    return (x > lo) ? x : lo;
}

static inline float reverb_fabsf(float x)
{
    return __builtin_fabsf(x);
}

/* Rational Pade tanh approximation used in st-fx-reverb.c */
static float REVERB_SECT rvb_fast_tanh(float x)
{
    if (x > 3.0f)
        return 1.0f;
    if (x < -3.0f)
        return -1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

/* Smooth passivity ceiling inside the Figure-8 feedback loop (st-fx-reverb.c) */
static float REVERB_SECT rvb_fb_soft_limit(float x)
{
    float ax = reverb_fabsf(x);
    if (ax <= 0.85f)
        return x;
    float e = (ax - 0.85f) * (1.0f / 0.30f);
    float y = 0.85f + 0.30f * rvb_fast_tanh(e);
    return (x < 0.0f) ? -y : y;
}

/* Convert float in [-1.0f, 1.0f] to signed 32-bit PCM with saturation */
static inline int32_t reverb_f2s32(float x)
{
    float scaled = x * 2147483648.0f; /* 0x4f000000 = 2^31 */
#ifdef __ARM_EABI__
    return (int32_t)scaled;
#else
    if (scaled >= 2147483648.0f)
        return (int32_t)0x7FFFFFFF;
    if (scaled < -2147483648.0f)
        return (int32_t)0x80000000u;
    return (int32_t)scaled;
#endif
}

/* Zero 32-bit words */
static void REVERB_SECT reverb_zero32(void *dst, uint32_t count)
{
    uint32_t *p = (uint32_t *)dst;
    while (count--)
        *p++ = 0;
}

/* Symmetric-numerator 2nd-order lowpass biquad (anti-aliasing / reconstruction) */
static float REVERB_SECT reverb_biquad(const float coeffs[4], float state[4], float x)
{
    float x1 = state[0];
    float x2 = state[1];
    float y1 = state[2];
    float y2 = state[3];
    float b0 = coeffs[0];
    float y  = b0 * x + x1 * coeffs[1] + b0 * x2 + y1 * coeffs[2] + coeffs[3] * y2;
    state[0] = x;
    state[1] = x1;
    state[2] = y;
    state[3] = y1;
    return y;
}

/* Standard Schroeder / Dattorro all-pass filter (st-fx-reverb.c) */
static float REVERB_SECT rvb_allpass(float *buf, uint32_t len, uint16_t *pos, float in, float coeff)
{
    uint32_t p = *pos;
    float d = buf[p];
    float v = in + d * coeff;
    buf[p] = v;
    if (++p >= len)
        p = 0u;
    *pos = (uint16_t)p;
    return d - v * coeff;
}

/* LFO-modulated fractional all-pass filter in tank (st-fx-reverb.c) */
static float REVERB_SECT rvb_allpass_mod(float *buf, uint32_t len, uint16_t *pos,
                                         float in, float coeff, float mod_offset)
{
    uint32_t w = *pos;
    float rpos = (float)w - ((float)(len - 12u) + mod_offset);
    if (rpos < 0.0f)
        rpos += (float)len;
    else if (rpos >= (float)len)
        rpos -= (float)len;
    uint32_t i0 = (uint32_t)rpos;
    float frac  = rpos - (float)i0;
    if (i0 >= len)
        i0 -= len;
    uint32_t i1 = i0 + 1u;
    if (i1 >= len)
        i1 = 0u;
    float d = buf[i0] + frac * (buf[i1] - buf[i0]);

    float v = in + d * coeff;
    buf[w] = v;
    if (++w >= len)
        w = 0u;
    *pos = (uint16_t)w;
    return d - v * coeff;
}

/* Read fixed tap from circular delay line (st-fx-reverb.c) */
static float REVERB_SECT rvb_delay_tap(const float *buf, uint32_t len, uint32_t wpos, uint32_t tap)
{
    uint32_t r = (wpos >= tap) ? (wpos - tap) : (wpos + len - tap);
    return buf[r];
}

/* Recompute Dattorro/Beads parameters from r->amount and r->quality */
static __attribute__((noinline)) void rvb_recalc_params(vm_reverb_t *r)
{
    float x = reverb_clamp(r->amount, 0.0f, 1.0f);
    uint32_t q = r->quality & 3u;

    /* Piecewise wet target curve (scaled by 0.01 for the 0.99 block smoother) */
    float w;
    if (x < 0.25f)
        w = reverb_clamp(x + x, 0.0f, 0.5f);
    else if (x < 0.75f)
        w = x * 0.5f + 0.375f;
    else
        w = x * 1.75f - 0.75f;
    r->wet_target = w * 0.01f;

    /* Lush Beads/Dattorro decay curve: 0.35 (tight room) .. 0.95 (infinite cloud) */
    float xs = x * (2.0f - x); /* concave response like x^0.65 */
    r->krt   = 0.35f + 0.60f * xs;

    /* Input & tank diffusion (clouds/beads signature smear) */
    float diff = 0.65f + 0.25f * x;
    r->diff1 = 0.30f + 0.45f * diff;
    r->diff2 = 0.25f + 0.38f * diff;

    /* Quality-dependent bandwidth, loop damping, saturation, and LFO depth */
    r->in_lp    = rvb_q_in_lp[q];
    float d_amt = reverb_clamp((1.0f - x * 0.65f) * 0.45f + rvb_q_damp_bias[q], 0.05f, 0.85f);
    r->damp_c   = 1.0f - d_amt * 0.82f;
    r->tank_sat = rvb_q_tank_sat[q];
    r->mod_amp  = (0.35f + 0.65f * x) * rvb_q_mod_amp[q];

    r->stereo_width = reverb_clamp1(x * 1.8f + 0.2f);

    /* Decimation / reconstruction biquad cutoff tracks quality & amount */
    float t     = reverb_clamp(x * rvb_q_tone_max[q], 0.0f, 1.0f);
    float inv_t = 1.0f - t;
    r->bq_coeffs[0] = t * 0.911580026f  + inv_t * 0.689279974f;
    r->bq_coeffs[1] = t * 1.82319999f   + inv_t * 1.37860000f;
    r->bq_coeffs[2] = t * -1.81529999f  + inv_t * -1.27960002f;
    r->bq_coeffs[3] = t * -0.830980003f + inv_t * -0.477530003f;
}

/* Initialize Beads/Dattorro reverb state (FUN_08015dc4) */
void REVERB_SECT vm_reverb_init(vm_reverb_t *r)
{
    reverb_zero32(r, sizeof(vm_reverb_t) / sizeof(uint32_t));
    r->lfo1_c         = 1.0f;
    r->lfo2_c         = 1.0f;
    r->dry_gain       = 1.0f;
    r->last_raw_param = -1;
    r->quality        = VM_RVB_Q_HIFI;
    rvb_recalc_params(r);
}

/* Set Beads Quality Mode (0=Hi-Fi, 1=Clouds, 2=Tape, 3=Cassette) */
void REVERB_SECT vm_reverb_set_quality(vm_reverb_t *r, uint8_t quality)
{
    uint8_t q = quality & 3u;
    if (r->quality != q) {
        r->quality = q;
        rvb_recalc_params(r);
    }
}

/* Set SPACE OUT reverb amount from normalized float in [0.0f, 1.0f] */
void REVERB_SECT vm_reverb_set_amount(vm_reverb_t *r, float amount)
{
    r->amount = reverb_clamp(amount, 0.0f, 1.0f);
    rvb_recalc_params(r);
}

/* Set SPACE OUT reverb amount from raw Volca parameter (u10 << 22, FUN_08016652) */
void REVERB_SECT vm_reverb_set_param(vm_reverb_t *r, int32_t raw_param)
{
#ifdef __ARM_EABI__
    uint8_t pat_q = (fw_cs_flags >> 6) & 3u;
    int32_t key   = (raw_param & (int32_t)0xFFFFFC00u) | (int32_t)pat_q;
    if (r->last_raw_param == key)
        return;
    r->last_raw_param = key;
    r->quality        = pat_q;
#else
    if (r->last_raw_param == raw_param)
        return;
    r->last_raw_param = raw_param;
#endif
    float norm = (float)(uint32_t)raw_param * 2.3283064365386963e-10f;
    vm_reverb_set_amount(r, norm);
}

/* Block-rate update: sync pattern quality mode, renormalize LFOs, smooth wet/dry */
void REVERB_SECT vm_reverb_update_block(vm_reverb_t *r)
{
#ifdef __ARM_EABI__
    uint8_t pat_q = (fw_cs_flags >> 6) & 3u;
    if (pat_q != r->quality)
        vm_reverb_set_quality(r, pat_q);
#endif
    /* Periodic quadrature LFO renormalization (1st-order Taylor 1/sqrt) */
    float n1 = r->lfo1_s * r->lfo1_s + r->lfo1_c * r->lfo1_c;
    if (n1 > 0.25f) {
        float g1 = 1.5f - 0.5f * n1;
        r->lfo1_s *= g1;
        r->lfo1_c *= g1;
    } else {
        r->lfo1_s = 0.0f;
        r->lfo1_c = 1.0f;
    }

    float n2 = r->lfo2_s * r->lfo2_s + r->lfo2_c * r->lfo2_c;
    if (n2 > 0.25f) {
        float g2 = 1.5f - 0.5f * n2;
        r->lfo2_s *= g2;
        r->lfo2_c *= g2;
    } else {
        r->lfo2_s = 0.0f;
        r->lfo2_c = 1.0f;
    }

    float wet = r->wet_target + r->wet_gain * 0.99000001f;
    r->wet_gain = wet;
    r->dry_gain = 1.0f - wet;
}

/* Single Figure-8 stereo tank branch (used for both Branch A and Branch B) */
static __attribute__((noinline)) float REVERB_SECT rvb_tank_branch(
    float d, float fb_in, float *dc_state,
    float *dap_mod_buf, uint32_t dap_mod_len, uint16_t *p_dap_mod,
    float *del_a_buf,   uint32_t del_a_len,   uint16_t *p_del_a,
    float *damp_state,
    float *dap_buf,     uint32_t dap_len,     uint16_t *p_dap,
    float *del_b_buf,   uint32_t del_b_len,   uint16_t *p_del_b,
    float mod_ofs, const vm_reverb_t *r)
{
    *dc_state += 0.0047f * (fb_in - *dc_state);
    float fb = rvb_fb_soft_limit(fb_in - *dc_state);
    float a  = d + fb * r->krt;
    float sat = r->tank_sat;
    if (sat > 0.01f) {
        a = a * (1.0f - sat * 0.5f) + rvb_fast_tanh(a * (1.0f + sat)) * (sat * 0.5f);
    }
    a = rvb_allpass_mod(dap_mod_buf, dap_mod_len, p_dap_mod, a, -r->diff1, mod_ofs);

    uint32_t pa = *p_del_a;
    del_a_buf[pa] = a;
    float da_out = rvb_delay_tap(del_a_buf, del_a_len, pa, del_a_len - 4u);
    if (++pa >= del_a_len)
        pa = 0u;
    *p_del_a = (uint16_t)pa;

    *damp_state += r->damp_c * (da_out - *damp_state);
    float a2 = rvb_allpass(dap_buf, dap_len, p_dap, (*damp_state) * r->krt, r->diff2);

    uint32_t pb = *p_del_b;
    del_b_buf[pb] = a2;
    float db_out = rvb_delay_tap(del_b_buf, del_b_len, pb, del_b_len - 4u);
    if (++pb >= del_b_len)
        pb = 0u;
    *p_del_b = (uint16_t)pb;
    return db_out;
}

/* Process a block of mono 32-bit PCM samples into stereo 32-bit PCM (FUN_08016040) */
void REVERB_SECT vm_reverb_process(vm_reverb_t *r, int32_t *out_stereo, const int32_t *in_mono, int n_in)
{
    vm_reverb_update_block(r);

    const float s32_to_f32 = 4.65661287e-10f; /* 2^-31 */
    const float lfo1_inc   = 0.00013875f;     /* 0.53 Hz at 24 kHz tank rate */
    const float lfo2_inc   = 0.00020682f;     /* 0.79 Hz at 24 kHz tank rate */

    float diff1    = r->diff1;
    float diff2    = r->diff2;
    float in_lp    = r->in_lp;
    float mod_amp  = r->mod_amp;
    float width    = r->stereo_width;
    float dry_g    = r->dry_gain;
    float wet_g    = r->wet_gain;

    for (int i = 0; i < n_in; i += 2) {
        float dry0 = (float)in_mono[i]     * s32_to_f32;
        float dry1 = (float)in_mono[i + 1] * s32_to_f32;

        /* 1. 2x decimation lowpass biquad + input bandwidth lowpass */
        float x = reverb_biquad(r->bq_coeffs, r->in_bq_state, 0.5f * (dry0 + dry1));
        r->lp_in += in_lp * (x - r->lp_in);

        /* 2. 4-Stage All-Pass Input Diffuser (Clouds/Beads smear) */
        float d = rvb_allpass(r->ap1, VM_RVB_AP1_LEN, &r->p_ap1, r->lp_in, diff1);
        d       = rvb_allpass(r->ap2, VM_RVB_AP2_LEN, &r->p_ap2, d,        diff1);
        d       = rvb_allpass(r->ap3, VM_RVB_AP3_LEN, &r->p_ap3, d,        diff2);
        d       = rvb_allpass(r->ap4, VM_RVB_AP4_LEN, &r->p_ap4, d,        diff2);

        /* 3. Quadrature LFO step */
        float s1 = r->lfo1_s + lfo1_inc * r->lfo1_c;
        float c1 = r->lfo1_c - lfo1_inc * s1;
        r->lfo1_s = s1;
        r->lfo1_c = c1;

        float s2 = r->lfo2_s + lfo2_inc * r->lfo2_c;
        float c2 = r->lfo2_c - lfo2_inc * s2;
        r->lfo2_s = s2;
        r->lfo2_c = c2;

        /* 4-5. Figure-8 Stereo Tank — Branch A (Right->Left) & Branch B (Left->Right) */
        float prev_tank_l = r->tank_l;
        float prev_tank_r = r->tank_r;

        r->tank_l = rvb_tank_branch(
            d, prev_tank_r, &r->dc_r,
            r->dap1, VM_RVB_DAP1_LEN, &r->p_dap1,
            r->del1, VM_RVB_DEL1_LEN, &r->p_del1,
            &r->damp1,
            r->dap2, VM_RVB_DAP2_LEN, &r->p_dap2,
            r->del2, VM_RVB_DEL2_LEN, &r->p_del2,
            s1 * mod_amp, r);

        r->tank_r = rvb_tank_branch(
            d, prev_tank_l, &r->dc_l,
            r->dap3, VM_RVB_DAP3_LEN, &r->p_dap3,
            r->del3, VM_RVB_DEL3_LEN, &r->p_del3,
            &r->damp2,
            r->dap4, VM_RVB_DAP4_LEN, &r->p_dap4,
            r->del4, VM_RVB_DEL4_LEN, &r->p_del4,
            s2 * mod_amp, r);

        uint32_t p_del1 = r->p_del1;
        uint32_t p_del2 = r->p_del2;
        uint32_t p_del3 = r->p_del3;
        uint32_t p_del4 = r->p_del4;

        /* 6. 12-tap decorrelated stereo output (st-fx-reverb.c scaled taps) */
        float wet_l = 0.42f * rvb_delay_tap(r->del3, VM_RVB_DEL3_LEN, p_del3, 123u)
                    + 0.36f * rvb_delay_tap(r->del3, VM_RVB_DEL3_LEN, p_del3, 929u)
                    - 0.30f * rvb_delay_tap(r->dap4, VM_RVB_DAP4_LEN, r->p_dap4, 598u)
                    + 0.32f * rvb_delay_tap(r->del4, VM_RVB_DEL4_LEN, p_del4, 624u)
                    - 0.24f * rvb_delay_tap(r->del1, VM_RVB_DEL1_LEN, p_del1, 622u)
                    - 0.22f * rvb_delay_tap(r->del2, VM_RVB_DEL2_LEN, p_del2, 333u);

        float wet_r = 0.42f * rvb_delay_tap(r->del1, VM_RVB_DEL1_LEN, p_del1, 110u)
                    + 0.36f * rvb_delay_tap(r->del1, VM_RVB_DEL1_LEN, p_del1, 1133u)
                    - 0.30f * rvb_delay_tap(r->dap2, VM_RVB_DAP2_LEN, r->p_dap2, 384u)
                    + 0.32f * rvb_delay_tap(r->del2, VM_RVB_DEL2_LEN, p_del2, 835u)
                    - 0.24f * rvb_delay_tap(r->del3, VM_RVB_DEL3_LEN, p_del3, 660u)
                    - 0.22f * rvb_delay_tap(r->del4, VM_RVB_DEL4_LEN, p_del4, 381u);

        /* 7. 2x zero-stuffed upsampling through output reconstruction biquads */
        float wl0 = reverb_biquad(r->bq_coeffs, r->out_l_bq_state, wet_l) * 1.5f;
        float wr0 = reverb_biquad(r->bq_coeffs, r->out_r_bq_state, wet_r) * 1.5f;
        float wl1 = reverb_biquad(r->bq_coeffs, r->out_l_bq_state, 0.0f)  * 1.5f;
        float wr1 = reverb_biquad(r->bq_coeffs, r->out_r_bq_state, 0.0f)  * 1.5f;

        /* 8. Mid/Side stereo width & Dry/Wet mix */
        float mid0  = (wl0 + wr0) * 0.5f;
        float side0 = (wr0 - wl0) * width;
        float mid1  = (wl1 + wr1) * 0.5f;
        float side1 = (wr1 - wl1) * width;

        float out_l0 = reverb_clamp1(dry_g * dry0 + wet_g * (mid0 - side0));
        float out_r0 = reverb_clamp1(dry_g * dry0 + wet_g * (mid0 + side0));
        float out_l1 = reverb_clamp1(dry_g * dry1 + wet_g * (mid1 - side1));
        float out_r1 = reverb_clamp1(dry_g * dry1 + wet_g * (mid1 + side1));

        out_stereo[2 * i + 0] = reverb_f2s32(-out_l0);
        out_stereo[2 * i + 1] = reverb_f2s32(-out_r0);
        out_stereo[2 * i + 2] = reverb_f2s32(-out_l1);
        out_stereo[2 * i + 3] = reverb_f2s32(-out_r1);
    }
}

#ifndef __ARM_EABI__
/* Convenience float wrapper for standalone C/C++ host applications */
void vm_reverb_process_f32(vm_reverb_t *r, float *out_stereo, const float *in_mono, int n_frames)
{
    int32_t in_buf[16];
    int32_t out_buf[32];
    const float s32_to_f32 = 4.65661287e-10f;

    int pos = 0;
    while (pos < n_frames) {
        int chunk = n_frames - pos;
        if (chunk > 16)
            chunk = 16;
        chunk &= ~1;
        if (chunk <= 0)
            break;
        for (int i = 0; i < chunk; i++)
            in_buf[i] = reverb_f2s32(reverb_clamp1(in_mono[pos + i]));
        vm_reverb_process(r, out_buf, in_buf, chunk);
        for (int i = 0; i < chunk * 2; i++)
            out_stereo[pos * 2 + i] = -(float)out_buf[i] * s32_to_f32;
        pos += chunk;
    }
}
#endif

#ifdef __ARM_EABI__
extern void rvb_next_knob_set_param(int id, uint32_t val, int send_cc);

/* ---- Firmware entry points (operate on SRAM at 0x20000000) ---- */
void REVERB_SECT reverb_init(void)
{
    vm_reverb_init(VM_HW_REVERB);
    FW_U32(0x2000d608) = 0x3d4ccccdu; /* 0.05f */
}

void REVERB_SECT reverb_set_param(int32_t raw_param)
{
    vm_reverb_set_param(VM_HW_REVERB, raw_param);
}

void REVERB_SECT reverb_process(int32_t *out_stereo, const int32_t *in_mono, int n_in)
{
    vm_reverb_process(VM_HW_REVERB, out_stereo, in_mono, n_in);
}

/*
 * [MEMORY] + SPACE OUT knob handler (when reverb is built standalone without custom_seq;
 * when custom_seq is also built, custom_seq handles [MEMORY] + SPACE OUT first).
 */
void REVERB_SECT rvb_knob_set_param(int id, uint32_t val, int send_cc)
{
    if (id == FW_PARAM_SPACE) {
        vm_reverb_t *r = VM_HW_REVERB;
        if ((fw_btn_held & (FW_BTN_MEM | FW_BTN_FUNC)) == FW_BTN_MEM) {
            if (!r->catch_locked) {
                r->catch_locked = 1u;
                r->catch_target = (uint16_t)(fw_param_val(FW_PARAM_SPACE) & 0x3FFu);
            }
            int d = (int)val - (int)r->catch_target;
            r->catch_side = (int8_t)((d > 10) ? 1 : (d < -10 ? -1 : 0));

            uint8_t q = (uint8_t)((val >> 8) & 3u);
            fw_cs_flags = (uint8_t)((fw_cs_flags & 0x3Fu) | (q << 6));
            vm_reverb_set_quality(r, q);
            fw_led_set_mask(0, 0, (uint16_t)(1u << q));
            fw_led_set_mask(2, 0, 0);
            return;
        }
        if (r->catch_locked) {
            uint16_t live = (uint16_t)(fw_param_val(FW_PARAM_SPACE) & 0x3FFu);
            if (live != r->catch_target) {
                r->catch_target = live;
                r->catch_side   = 0;
            }
            int d  = (int)val - (int)r->catch_target;
            int ad = (d < 0) ? -d : d;
            int s  = (d > 0) - (d < 0);
            if (ad <= 10 || (r->catch_side != 0 && s != r->catch_side)) {
                r->catch_locked = 0u;
            } else {
                if (r->catch_side == 0)
                    r->catch_side = (int8_t)s;
                return;
            }
        }
    }
    rvb_next_knob_set_param(id, val, send_cc);
}
#endif
