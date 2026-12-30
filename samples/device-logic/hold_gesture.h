/*
 * hold_gesture - tells a 3 second press-and-hold apart from taps and swipes.
 *
 * The touch chip on a small round screen drops out for a moment during a real hold, and a busy
 * frame can delay the next reading. Neither may count as lifting the finger, so a release only
 * counts after 300 ms. Unsigned time math keeps it right when the millisecond clock wraps.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#define HOLD_MS 3000u
#define RELEASE_MS 300u
#define MAX_DRIFT_PX 65

typedef struct {
    bool active, fired, moved, released;
    uint32_t started, released_at;
    int x, y;
} hold_gesture_t;

/* Call on every touch reading. Returns true once per hold, at the 3 second mark. */
static inline bool hold_gesture_update(hold_gesture_t *h, bool pressed, int x, int y, uint32_t now) {
    if (h->released && now - h->released_at > RELEASE_MS)
        *h = (hold_gesture_t){0};

    if (!pressed) {
        if (h->active && !h->released) {
            h->released = true;
            h->released_at = now;
        }
        return false;
    }

    if (!h->active)
        *h = (hold_gesture_t){.active = true, .started = now, .x = x, .y = y};
    h->released = false;

    if (abs(x - h->x) > MAX_DRIFT_PX || abs(y - h->y) > MAX_DRIFT_PX)
        h->moved = true;

    if (!h->fired && !h->moved && now - h->started >= HOLD_MS) {
        h->fired = true;
        return true;
    }
    return false;
}
