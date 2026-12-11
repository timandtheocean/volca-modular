/*
 * Host test for patches/reverb.c (16-Preset Stereo Delay + Dattorro / Beads Reverb).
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

    assert(r.quality == VM_RVB_Q_CLEAN);
    assert(near_f(r.drive, 0.0f, 1e-6f));
    assert(near_f(r.tank_sat, 0.0f, 1e-6f));
    assert(near_f(r.in_lp, 1.0f, 1e-6f));
    assert(near_f(r.lfo1_c, 1.0f, 1e-6f));
    assert(near_f(r.lfo2_c, 1.0f, 1e-6f));
    assert(near_f(r.dry_gain, 1.0f, 1e-6f));
    assert(near_f(r.wet_gain, 0.0f, 1e-6f));
}

static void test_presets_decay_drive_and_cv(void)
{
    vm_reverb_t r;
    vm_reverb_init(&r);

    /* Dry/Wet curve tracks SPACE OUT knob amount only */
    vm_reverb_set_param(&r, 0);
    assert(near_f(r.wet_target, 0.0f, 1e-6f));

    vm_reverb_set_param(&r, 512 << 22);
    assert(near_f(r.wet_target, 0.625f * 0.01f, 1e-5f));

    vm_reverb_set_amount(&r, 1.0f);
    assert(near_f(r.wet_target, 0.01f, 1e-5f));

    /* [MEM] + TIME (Decay): sweeps krt monotonically */
    vm_reverb_set_preset(&r, 0u); /* Preset 1: Tight Room */
    vm_reverb_set_cv(&r, 0.0f);
    vm_reverb_set_decay(&r, 0.0f);
    float krt0 = r.krt;
    vm_reverb_set_decay(&r, 0.5f);
    float krt5 = r.krt;
    vm_reverb_set_decay(&r, 1.0f);
    float krt1 = r.krt;
    assert(krt0 < krt5 && krt5 < krt1);

    /* [MEM] + LPG2 (Drive): 0 = Clean (no quality DSP), >0 = Mode 4 [TAPE] */
    vm_reverb_set_drive(&r, 0.0f);
    assert(r.quality == VM_RVB_Q_CLEAN);
    assert(near_f(r.in_lp, 1.0f, 1e-6f));
    assert(near_f(r.tank_sat, 0.0f, 1e-6f));

    float lp_prev  = r.in_lp;
    float sat_prev = r.tank_sat;
    for (int step = 1; step <= 4; step++) {
        vm_reverb_set_drive(&r, (float)step * 0.25f);
        assert(r.quality == VM_RVB_Q_TAPE);
        assert(r.in_lp < lp_prev);
        assert(r.tank_sat > sat_prev);
        lp_prev  = r.in_lp;
        sat_prev = r.tank_sat;
    }

    /* Presets 1-8 (Reverb): CV controls Reverb Decay without altering wet_target */
    for (uint8_t p = 0; p < 8u; p++) {
        vm_reverb_set_preset(&r, p);
        vm_reverb_set_amount(&r, 0.5f);
        vm_reverb_set_decay(&r, 0.25f);
        vm_reverb_set_cv(&r, 0.0f);
        float wet_before = r.wet_target;
        float krt_low    = r.krt;
        assert(near_f(r.dly_mix, 0.0f, 1e-6f));

        vm_reverb_set_cv(&r, 0.8f);
        assert(near_f(r.wet_target, wet_before, 1e-6f)); /* CV never changes Dry/Wet! */
        assert(r.krt > krt_low);                         /* CV increases Reverb Decay! */
    }

    /* Presets 9-16 (Delay & Delay->Reverb): CV controls Delay Time without altering wet_target */
    for (uint8_t p = 8u; p < 16u; p++) {
        vm_reverb_set_preset(&r, p);
        vm_reverb_set_amount(&r, 0.5f);
        vm_reverb_set_cv(&r, 0.0f);
        float wet_before = r.wet_target;
        float dly_low    = r.dly_target;
        assert(r.dly_mix > 0.5f);

        vm_reverb_set_cv(&r, 0.5f);
        assert(near_f(r.wet_target, wet_before, 1e-6f)); /* CV never changes Dry/Wet! */
        assert(r.dly_target > dly_low);                  /* CV increases Delay Time! */
    }
}

static void test_dsp_all_16_presets_and_clipping(void)
{
    int32_t zero_in[16] = {0};
    int32_t hot_in[16];
    int32_t out[32];

    /* Full-scale hot input burst to stress-test tank & output soft-clipping */
    for (int i = 0; i < 16; i++)
        hot_in[i] = (i & 2) ? 0x70000000 : -0x70000000;

    for (uint8_t p = 0; p < VM_RVB_NUM_PRESETS; p++) {
        vm_reverb_t r;
        vm_reverb_init(&r);
        vm_reverb_set_preset(&r, p);
        vm_reverb_set_amount(&r, 0.95f);
        vm_reverb_set_decay(&r, 0.95f);
        /* Test both Clean (even presets) and heavy Tape Drive (odd presets) */
        vm_reverb_set_drive(&r, (p & 1u) ? 0.90f : 0.0f);

        for (int b = 0; b < 250; b++)
            vm_reverb_process(&r, out, zero_in, 16);
        assert(r.wet_gain > 0.75f);

        for (int b = 0; b < 20; b++)
            vm_reverb_process(&r, out, hot_in, 16);

        double energy_l = 0.0, energy_r = 0.0, diff_lr = 0.0;
        for (int b = 0; b < 240; b++) {
            vm_reverb_process(&r, out, zero_in, 16);
            for (int i = 0; i < 16; i++) {
                double l    = (double)out[2 * i + 0] / 2147483648.0;
                double r_ch = (double)out[2 * i + 1] / 2147483648.0;
                assert(isfinite(l) && isfinite(r_ch));
                /* Soft-knee output limiter guarantees strict [-1.0, +1.0] bounds */
                assert(fabs(l) <= 1.0 && fabs(r_ch) <= 1.0);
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
    vm_reverb_set_preset(&r, 11u); /* Vintage Tape Echo */
    vm_reverb_set_amount(&r, 0.75f);
    float f_in[32]  = {0.5f, -0.5f, 0.25f, -0.25f};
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
    test_presets_decay_drive_and_cv();
    test_dsp_all_16_presets_and_clipping();
    printf("test_reverb: all checks passed (sizeof(vm_reverb_t) = %zu B)\n", sizeof(vm_reverb_t));
    return 0;
}
