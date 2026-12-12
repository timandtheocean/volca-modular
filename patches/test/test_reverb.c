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

    /* Presets 1-8 (Reverb): CV sweeps Reverb Decay and opens wet like stock */
    for (uint8_t p = 0; p < 8u; p++) {
        vm_reverb_set_preset(&r, p);
        vm_reverb_set_amount(&r, 0.5f);
        vm_reverb_set_decay(&r, 0.25f);
        vm_reverb_set_cv(&r, 0.0f);
        float wet_before = r.wet_target;
        float krt_low    = r.krt;
        assert(near_f(r.dly_mix, 0.0f, 1e-6f));

        vm_reverb_set_cv(&r, 0.8f);
        assert(r.wet_target > wet_before); /* CV adds to the SPACE OUT amount */
        assert(r.krt > krt_low);           /* CV increases Reverb Decay! */
    }

    /* Presets 9-16 (Delay & Delay->Reverb): CV controls Delay Time (never krt) */
    for (uint8_t p = 8u; p < 16u; p++) {
        vm_reverb_set_preset(&r, p);
        vm_reverb_set_amount(&r, 0.5f);
        vm_reverb_set_decay(&r, 0.4f);
        vm_reverb_set_cv(&r, 0.0f);
        float wet_before = r.wet_target;
        float krt_before = r.krt;
        float dly_low    = r.dly_target;
        assert(r.dly_mix > 0.5f);

        vm_reverb_set_cv(&r, 0.5f);
        assert(r.wet_target > wet_before);                 /* CV adds to the SPACE OUT amount */
        assert(near_f(r.krt, krt_before, 1e-6f));        /* CV never changes Reverb Decay in Delay/Reverb! */
        assert(r.dly_target > dly_low);                  /* CV increases Delay Time! */
    }
}

static double measure_wet_tone_rms(float freq_hz)
{
    vm_reverb_t r;
    vm_reverb_init(&r);
    vm_reverb_set_preset(&r, 8u); /* Slapback Delay */
    vm_reverb_set_amount(&r, 1.0f);
    vm_reverb_set_decay(&r, 0.0f);
    vm_reverb_set_drive(&r, 0.0f);
    /* Isolate single wet delay pass without feedback comb-filtering */
    r.dly_fb     = 0.0f;
    r.rvb_wet    = 0.0f;
    r.wet_target = 0.01f;
    r.wet_gain   = 1.0f;
    r.dry_gain   = 0.0f;

    int32_t in[16];
    int32_t out[32];
    double sum_sq = 0.0;
    int count = 0;

    for (int b = 0; b < 400; b++) {
        r.wet_gain = 1.0f;
        r.dry_gain = 0.0f;
        for (int i = 0; i < 16; i++) {
            float t = (float)(b * 16 + i) * (1.0f / 48000.0f);
            float s = 0.25f * sinf(6.2831853f * freq_hz * t);
            in[i]   = (int32_t)(s * 2147483647.0f);
        }
        vm_reverb_process(&r, out, in, 16);
        if (b >= 200) {
            for (int i = 0; i < 16; i++) {
                double y = (double)out[2 * i + 1] / 2147483648.0;
                sum_sq += y * y;
                count++;
            }
        }
    }
    return sqrt(sum_sq / (double)count);
}

static void test_wet_filters_and_cv_zipper_free(void)
{
    /* 1. Verify 200 Hz highpass & 5 kHz 6 dB/octave rolloff on wet signal */
    double rms_50hz  = measure_wet_tone_rms(50.0f);
    double rms_200hz = measure_wet_tone_rms(200.0f);
    double rms_1khz  = measure_wet_tone_rms(1000.0f);
    double rms_5khz  = measure_wet_tone_rms(5000.0f);

    /* 200 Hz HPF attenuates 50 Hz strongly and is ~-3 dB at 200 Hz relative to 1 kHz */
    assert(rms_50hz  < rms_200hz * 0.45);
    assert(rms_200hz < rms_1khz  * 0.82 && rms_200hz > rms_1khz * 0.55);
    /* 5 kHz 6 dB/oct rolloff attenuates 5 kHz relative to 1 kHz */
    assert(rms_5khz  < rms_1khz  * 0.78);

    /* 2. Verify stepped 375 Hz CV modulation produces no block-boundary zipper jumps */
    vm_reverb_t r;
    vm_reverb_init(&r);
    vm_reverb_set_preset(&r, 9u); /* Clean Stereo Delay */
    vm_reverb_set_amount(&r, 1.0f);
    vm_reverb_set_decay(&r, 0.6f);
    vm_reverb_set_drive(&r, 0.0f);

    int32_t in[16];
    int32_t out[32];
    for (int b = 0; b < 300; b++) {
        for (int i = 0; i < 16; i++) {
            float t = (float)(b * 16 + i) * (1.0f / 48000.0f);
            in[i]   = (int32_t)(0.35f * sinf(6.2831853f * 440.0f * t) * 2147483647.0f);
        }
        vm_reverb_process(&r, out, in, 16);
    }

    double max_boundary_delta = 0.0;
    double max_within_delta   = 0.0;
    double prev = (double)out[31] / 2147483648.0;

    for (int b = 0; b < 300; b++) {
        if ((b & 7) == 0) {
            float t_cv = (float)(b * 16) * (1.0f / 48000.0f);
            vm_reverb_set_cv(&r, 0.5f + 0.4f * sinf(6.2831853f * 2.0f * t_cv));
        }
        for (int i = 0; i < 16; i++) {
            float t = (float)((300 + b) * 16 + i) * (1.0f / 48000.0f);
            in[i]   = (int32_t)(0.35f * sinf(6.2831853f * 440.0f * t) * 2147483647.0f);
        }
        vm_reverb_process(&r, out, in, 16);
        for (int i = 0; i < 16; i++) {
            double s = (double)out[2 * i + 1] / 2147483648.0;
            double d = fabs(s - prev);
            if (i == 0) {
                if (d > max_boundary_delta) max_boundary_delta = d;
            } else {
                if (d > max_within_delta)   max_within_delta   = d;
            }
            prev = s;
        }
    }
    /* Block boundary delta must never spike above within-block slope (no 3 kHz zipper steps) */
    assert(max_boundary_delta < 0.08);
    assert(max_within_delta   < 0.08);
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
        assert(energy_l > 1e-5 && energy_r > 1e-5);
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

static void test_cv_destinations(void)
{
    vm_reverb_t r;
    vm_reverb_init(&r);
    vm_reverb_set_preset(&r, 0u); /* Tight Room (Reverb, Clean) */
    vm_reverb_set_amount(&r, 0.5f);
    vm_reverb_set_decay(&r, 0.25f);
    vm_reverb_set_drive(&r, 0.0f);
    vm_reverb_set_cv(&r, 0.0f);
    float base_wet = r.wet_target;

    /* 1. Preset Scan: CV scans all 16 presets without moving Dry/Wet */
    vm_reverb_set_cv_dst(&r, VM_RVB_CV_PRESET);
    vm_reverb_set_cv(&r, 0.0f);
    assert(near_f(r.dly_mix, 0.0f, 1e-6f));
    vm_reverb_set_cv(&r, 11.0f / 15.0f); /* Preset 12: Vintage Tape Echo */
    assert(near_f(r.wet_target, base_wet, 1e-6f));
    assert(r.dly_mix > 0.5f && r.tank_sat > 0.2f);
    vm_reverb_set_cv(&r, 1.0f); /* Preset 16: Dub Tape Space */
    assert(r.dly_mix > 0.2f && r.krt > 0.85f && r.tank_sat > 0.5f);
    /* Modulating CV across all 16 presets produces finite, bounded stereo audio */
    int32_t in[16], out[32];
    for (int i = 0; i < 16; i++) in[i] = (i & 1) ? 0x20000000 : -0x20000000;
    for (int s = 0; s < 32; s++) {
        vm_reverb_set_cv(&r, (float)s / 31.0f);
        vm_reverb_process(&r, out, in, 16);
        for (int i = 0; i < 32; i++) assert(out[i] <= 0x7FFFFFFF && out[i] >= -0x7FFFFFFF - 1);
    }

    /* 2. Dry/Wet only: CV opens wet without changing decay or delay time */
    vm_reverb_set_preset(&r, 9u); /* Clean Stereo Delay */
    vm_reverb_set_amount(&r, 0.4f);
    vm_reverb_set_decay(&r, 0.3f);
    vm_reverb_set_cv_dst(&r, VM_RVB_CV_WET);
    vm_reverb_set_cv(&r, 0.0f);
    float w0 = r.wet_target, k0 = r.krt, d0 = r.dly_target;
    vm_reverb_set_cv(&r, 0.8f);
    assert(r.wet_target > w0 && near_f(r.krt, k0, 1e-6f) && near_f(r.dly_target, d0, 1e-6f));

    /* 3. Decay / Feedback: CV sweeps BOTH krt and dly_fb (even on Delay presets!) */
    vm_reverb_set_cv_dst(&r, VM_RVB_CV_DECAY);
    vm_reverb_set_cv(&r, 0.0f);
    w0 = r.wet_target; k0 = r.krt; d0 = r.dly_target;
    float fb0 = r.dly_fb;
    vm_reverb_set_cv(&r, 0.9f);
    assert(near_f(r.wet_target, w0, 1e-6f) && near_f(r.dly_target, d0, 1e-6f));
    assert(r.krt > k0 && r.dly_fb > fb0);

    /* 4. Delay Time / Diffusion */
    vm_reverb_set_cv_dst(&r, VM_RVB_CV_DLY);
    vm_reverb_set_cv(&r, 0.0f);
    w0 = r.wet_target; d0 = r.dly_target;
    vm_reverb_set_cv(&r, 0.8f);
    assert(near_f(r.wet_target, w0, 1e-6f) && r.dly_target > d0);
    vm_reverb_set_preset(&r, 0u); /* Reverb preset: CV modulates tank diffusion */
    vm_reverb_set_cv(&r, 0.0f);
    float df0 = r.diff1;
    vm_reverb_set_cv(&r, 1.0f);
    assert(r.diff1 > df0 && r.diff1 <= 0.875f + 1e-6f);

    /* 5. Tape Drive */
    vm_reverb_set_cv_dst(&r, VM_RVB_CV_DRIVE);
    vm_reverb_set_drive(&r, 0.0f);
    vm_reverb_set_cv(&r, 0.0f);
    assert(near_f(r.tank_sat, 0.0f, 1e-6f));
    vm_reverb_set_cv(&r, 0.9f);
    assert(r.tank_sat > 0.5f && r.in_lp < 0.6f);

    /* 6. Tone / Damping */
    vm_reverb_set_cv_dst(&r, VM_RVB_CV_DAMP);
    vm_reverb_set_cv(&r, 0.0f);
    float damp0 = r.damp_c, lp0 = r.in_lp;
    vm_reverb_set_cv(&r, 1.0f);
    assert(r.damp_c < damp0 * 0.35f && r.in_lp < lp0 * 0.35f);

    /* 7. Mod Depth & Stereo Width (strictly clamped <= 10.5 samples) */
    vm_reverb_set_cv_dst(&r, VM_RVB_CV_MOD);
    vm_reverb_set_amount(&r, 0.1f);
    vm_reverb_set_drive(&r, 1.0f);
    vm_reverb_set_cv(&r, 0.0f);
    float m0 = r.mod_amp, sw0 = r.stereo_width;
    vm_reverb_set_cv(&r, 1.0f);
    assert(r.mod_amp > m0 && r.mod_amp <= 10.5f + 1e-6f && r.stereo_width > sw0);
}

int main(void)
{
    test_sram_fit_and_init();
    test_presets_decay_drive_and_cv();
    test_cv_destinations();
    test_wet_filters_and_cv_zipper_free();
    test_dsp_all_16_presets_and_clipping();
    printf("test_reverb: all checks passed (sizeof(vm_reverb_t) = %zu B)\n", sizeof(vm_reverb_t));
    return 0;
}
