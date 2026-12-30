/*
 * thermal_policy - picks a screen brightness limit from the chip temperature.
 *
 * A dashboard in the sun gets hot. The limit steps down at 70 C and turns the screen off at 80 C.
 * Each step comes back at a lower temperature than it went out at, so the screen does not flicker
 * around one value. If the sensor fails, the screen stays dim instead of guessing.
 */
#pragma once
#include <stdbool.h>

/* limit: the brightness limit in use now, in percent (100, 30 or 0). Returns the next one. */
static inline unsigned thermal_next_limit(unsigned limit, float celsius, bool valid) {
    if (!valid)
        return limit < 30 ? limit : 30;
    if (celsius >= 80)
        return 0;
    if (limit == 0)
        return celsius <= 65 ? 30 : 0;
    if (celsius >= 70)
        return 30;
    if (limit == 30)
        return celsius <= 60 ? 100 : 30;
    return 100;
}
