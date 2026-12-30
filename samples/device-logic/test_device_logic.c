/* Runs the device logic on a PC, with no board attached.
 *
 *   cc -std=c11 -Wall -o test_device_logic test_device_logic.c && ./test_device_logic
 */
#include "hold_gesture.h"
#include "thermal_policy.h"
#include <math.h>
#include <stdio.h>

static int failures;

static void check(int got, int want, const char *name) {
    printf("%s  %s\n", got == want ? "ok  " : "FAIL", name);
    if (got != want)
        failures++;
}

/* Plays a touch pattern and counts the holds it reports. */
typedef bool (*pressed_fn)(uint32_t t);

static int count_holds(pressed_fn pressed, uint32_t length, uint32_t step, uint32_t clock_start, int slide_px) {
    hold_gesture_t h = {0};
    int holds = 0;
    for (uint32_t t = 0; t <= length; t += step)
        holds += hold_gesture_update(&h, pressed(t), 200 + (t < 500 ? 0 : slide_px), 200, clock_start + t);
    return holds;
}

static bool steady(uint32_t t) {
    (void)t;
    return true;
}

static bool short_dropouts(uint32_t t) {
    return t % 1000 < 850;
}

static bool separate_taps(uint32_t t) {
    return t % 1000 < 500;
}

int main(void) {
    check(count_holds(steady, 5000, 50, 0, 0), 1, "a steady press is one hold");
    check(count_holds(steady, 5000, 500, 0, 0), 1, "slow screen frames do not end a hold");
    check(count_holds(short_dropouts, 3500, 50, 0, 0), 1, "150 ms touch dropouts do not end a hold");
    check(count_holds(separate_taps, 5000, 50, 0, 0), 0, "separate taps never add up to a hold");
    check(count_holds(steady, 4000, 50, 0, 100), 0, "a swipe is not a hold");
    check(count_holds(steady, 3500, 50, UINT32_MAX - 1000, 0), 1, "a hold survives the clock wrapping");

    check((int)thermal_next_limit(100, 45, true), 100, "cool: full brightness");
    check((int)thermal_next_limit(100, 70, true), 30, "70 C: dim");
    check((int)thermal_next_limit(30, 65, true), 30, "65 C: still dim, no flicker");
    check((int)thermal_next_limit(30, 60, true), 100, "60 C: bright again");
    check((int)thermal_next_limit(30, 80, true), 0, "80 C: screen off");
    check((int)thermal_next_limit(0, 70, true), 0, "70 C after an overheat: still off");
    check((int)thermal_next_limit(0, 65, true), 30, "65 C after an overheat: dim");
    check((int)thermal_next_limit(100, NAN, false), 30, "broken sensor: dim");
    check((int)thermal_next_limit(0, NAN, false), 0, "broken sensor while off: stay off");

    printf("%s\n", failures ? "FAILED" : "All passed");
    return failures != 0;
}
