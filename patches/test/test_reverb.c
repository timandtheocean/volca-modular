/*
 * Host test for patches/reverb.c (Beads / Dattorro Stereo Algorithmic Reverb).
 *
 * Build & run:
 *   cc -O2 -Wall -Wextra -Werror -Ipatches patches/test/test_reverb.c patches/reverb.c -lm -o /tmp/test_reverb && /tmp/test_reverb
 */
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "reverb.h"

static int near_f(float a, float b, float eps)
{
    return fabsf(a - b) <= eps;
}

static void test_sram_fit_and_init(void)
{
    /* Must fit inside lower 32 KiB of SRAM (0x20000000..0x20008000) below pattern RAM */
    assert(sizeof(vm_reverb_t) <= 0x8000u);

    vm_reverb_t r;
    memset(&r, 0xA5, sizeof(r));
    vm_reverb_init(&r);

    assert(r.quality == VM_RVB_Q_HIFI);
    assert(near_f(r.lfo1_c, 1.0f, 1e-6f));
    assert(near_f(r.lfo2_c, 1.0f, 1e-6f));
    assert(near_f(r.dry_gain, 1.0f, 1e-6f));
    assert(near_f(r.wet_gain, 0.0f, 1e-6f));
}

static void test_quality_modes_and_curves(void)
{
    vm_reverb_t r;
    vm_reverb_init(&r);

    /* Zero knob */
    vm_reverb_set_param(&r, 0);
    assert(near_f(r.wet_target, 0.0f, 1e-6f));
    assert(near_f(r.krt, 0.35f, 1e-5f));

    /* Mid knob (512 -> 0.5f) */
    vm_reverb_set_param(&r, 512 << 22);
    assert(near_f(r.wet_target, 0.625f * 0.01f, 1e-5f));
    assert(r.krt > 0.75f && r.krt < 0.85f);

    /* Full knob (1.0f) across all 4 Quality Modes */
    vm_reverb_set_amount(&r, 1.0f);
    assert(near_f(r.wet_target, 0.01f, 1e-5f));
    assert(near_f(r.krt, 0.95f, 1e-5f));

    float lp_prev  = 1.0f;
    float sat_prev = -1.0f;
    for (uint8_t q = 0; q < 4; q++) {
        vm_reverb_set_quality(&r, q);
        assert(r.quality == q);
        /* Bandwidth narrows and saturation increases from Hi-Fi (0) -> Cassette (3) */
        assert(r.in_lp < lp_prev);
        assert(r.tank_sat > sat_prev);
        lp_prev  = r.in_lp;
        sat_prev = r.tank_sat;
    }
}

static void test_dsp_all_qualities_and_stability(void)
{
    int32_t zero_in[16] = {0};
    int32_t burst_in[16];
    int32_t out[32];

    for (int i = 0; i < 16; i++)
        burst_in[i] = (i & 2) ? 0x30000000 : -0x30000000;

    for (uint8_t q = 0; q < 4; q++) {
        vm_reverb_t r;
        vm_reverb_init(&r);
        vm_reverb_set_quality(&r, q);
        vm_reverb_set_amount(&r, 0.92f);

        /* Converge wet/dry smoother */
        for (int b = 0; b < 300; b++)
            vm_reverb_process(&r, out, zero_in, 16);
        assert(r.wet_gain > 0.75f);

        /* Drive the tank hard with a burst */
        for (int b = 0; b < 16; b++)
            vm_reverb_process(&r, out, burst_in, 16);

        /* Verify lush stereo tail and bounded passivity ceiling */
        double energy_l = 0.0, energy_r = 0.0, diff_lr = 0.0;
        for (int b = 0; b < 250; b++) {
            vm_reverb_process(&r, out, zero_in, 16);
            for (int i = 0; i < 16; i++) {
                double l    = (double)out[2 * i + 0] / 2147483648.0;
                double r_ch = (double)out[2 * i + 1] / 2147483648.0;
                assert(isfinite(l) && isfinite(r_ch));
                assert(fabs(l) <= 1.0001 && fabs(r_ch) <= 1.0001);
                energy_l += l * l;
                energy_r += r_ch * r_ch;
                diff_lr  += fabs(l - r_ch);
            }
        }
        assert(energy_l > 1e-4 && energy_r > 1e-4);
        assert(diff_lr > 1e-2);
    }

    /* Verify float convenience wrapper */
    vm_reverb_t r;
    vm_reverb_init(&r);
    vm_reverb_set_quality(&r, VM_RVB_Q_CLOUDS);
    vm_reverb_set_amount(&r, 0.75f);
    float f_in[32] = {0.5f, -0.5f, 0.25f, -0.25f};
    float f_out[64] = {0};
    vm_reverb_process_f32(&r, f_out, f_in, 32);
    double f_energy = 0.0;
    for (int i = 0; i < 64; i++)
        f_energy += (double)f_out[i] * (double)f_out[i];
    assert(f_energy > 1e-5);
}

int main(void)
{
    test_sram_fit_and_init();
    test_quality_modes_and_curves();
    test_dsp_all_qualities_and_stability();
    printf("test_reverb: all checks passed (sizeof(vm_reverb_t) = %zu B)\n", sizeof(vm_reverb_t));
    return 0;
}
