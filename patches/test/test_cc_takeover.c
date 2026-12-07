/* Host-side simulation of patches/cc_takeover.c.
 * Build & run: gcc -O1 -Wall -o /tmp/t patches/test/test_cc_takeover.c && /tmp/t */
#include <stdio.h>
#include <stdint.h>
#include <assert.h>

/* stub firmware interface (prevents patches/fw.h from being used) */
#define FW_H
static uint32_t fake_ticks;
static int last_id = -1; static uint32_t last_val; static int writes;
static void fake_set_param(int id, uint32_t val, int send) { (void)send; last_id = id; last_val = val; writes++; }
#define fw_set_param fake_set_param
#define fw_ticks fake_ticks
#define FW_TICKS_PER_MS 2.5634f

#include "../cc_takeover.c"

#define MS(x) ((uint32_t)((x) * 2.5634f))

static void knob(uint32_t v) { knob_set_param(3, v, 1); }
static void cc(uint32_t v)   { cc_set_param(3, v, 0); }

int main(void)
{
    /* knob at 200 after boot */
    fake_ticks = 10000;
    knob(200); assert(last_val == 200);
    fake_ticks += MS(1000);

    /* CC takes over to 800 */
    cc(800); assert(last_val == 800);

    /* knob moves 200 -> 400: ignored (below CC value, not crossed) */
    for (uint32_t v = 205; v <= 400; v += 5) { fake_ticks += MS(10); knob(v); assert(last_val == 800); }

    /* CC stream keeps working while knob not picked up */
    cc(810); assert(last_val == 810);

    /* knob moves up and crosses 810 -> picks up, knob controls */
    for (uint32_t v = 405; v <= 830; v += 5) { fake_ticks += MS(10); knob(v); }
    assert(last_val == 830);

    /* while turning, CCs are ignored */
    fake_ticks += MS(100); cc(100); assert(last_val == 830);
    fake_ticks += MS(10); knob(840); assert(last_val == 840);

    /* ADC jitter of +-1 does not extend the hold */
    fake_ticks += MS(300); knob(841); fake_ticks += MS(250); knob(840);
    cc(120); assert(last_val == 120);   /* > 500 ms since real movement -> CC wins */

    /* knob now above CC value: moving further up does nothing ... */
    fake_ticks += MS(10); knob(850); assert(last_val == 120);
    /* ... moving down through 120 picks up */
    for (int v = 845; v >= 100; v -= 5) { fake_ticks += MS(5); knob((uint32_t)v); }
    assert(last_val == 100);

    /* knob near CC value picks up immediately */
    fake_ticks += MS(1000); cc(500);
    fake_ticks += MS(1000); knob(495); assert(last_val == 495);  /* within PICKUP_TH -> picked up */
    printf("cc_takeover simulation: all checks passed (%d param writes)\n", writes);
    return 0;
}
