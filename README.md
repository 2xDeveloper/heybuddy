# HeyBuddy

[![tests](https://github.com/2xDeveloper/heybuddy/actions/workflows/tests.yml/badge.svg)](https://github.com/2xDeveloper/heybuddy/actions/workflows/tests.yml)

A talking character for the car dashboard. Say "Hey buddy", ask anything, and it answers out loud while its face moves on a round screen. It is on sale at [myheybuddy.com](https://myheybuddy.com).

![The Dino, Ninja and Santa versions of HeyBuddy lit up on a car dashboard](docs/characters.jpg)

This page shows what the product does and how it is built. The full source is private because the product is on sale. Three small parts of it are in [`samples`](samples), with their tests.

## What it does

- Answers spoken questions hands-free, with the voice playing from the iPhone or the car speakers
- Dances to music and reacts when the car brakes or turns
- Plays voice games such as trivia, and tells jokes and stories
- Comes as three characters (Dino, Ninja and Santa) in two screen sizes
- Installs new firmware wirelessly from the app

## How it works

```mermaid
flowchart LR
  B["Buddy on the dash<br/>ESP32-S3, C, LVGL"] <-->|Bluetooth LE| A["iPhone app<br/>Swift, SwiftUI"]
  A <-->|HTTPS| S["Server<br/>Cloudflare Workers"]
  S <--> M["AI model and<br/>voice services"]
```

- **The device** is an ESP32-S3 board with a round screen. The firmware is written in C on ESP-IDF, and draws the animated faces with LVGL.
- **The app** listens for the wake phrase, turns speech into text and plays the answer. It also handles setup, the games and firmware updates.
- **The server** keeps the AI keys off the phone. Each phone proves who it is with a key of its own, gets a set number of answers in any 24 hours, and all phones together have a daily cap, so costs cannot run away. 46 automated tests cover it.
- **Updates are signed.** The device refuses an update with a bad signature, for the wrong board, or older than what it has. If a new version does not start up properly, it goes back to the last good one by itself.
- **The case** is 3D printed. Two clips hold the board behind the face opening, and the back clicks on with printed hooks.

![Exploded view of the Dino case with the screen, clips and back plate](docs/case-exploded.jpg)

![The board seated inside a printed case](docs/inside.jpg)

## Samples

| Folder | What it shows |
| --- | --- |
| [`samples/ai-quota`](samples/ai-quota) | The limit on AI requests per phone: a rolling 24 hours, two at once, refunds for failed requests, and no double charge for a repeated request |
| [`samples/device-logic/hold_gesture.h`](samples/device-logic/hold_gesture.h) | Telling a 3 second press apart from taps, swipes and touch dropouts |
| [`samples/device-logic/thermal_policy.h`](samples/device-logic/thermal_policy.h) | Dimming the screen when the chip gets hot, without flicker |

Run the tests (Node.js 20 or newer and any C11 compiler):

```bash
node --test samples/ai-quota/quota.test.mjs

cd samples/device-logic
cc -std=c11 -Wall -o test_device_logic test_device_logic.c -lm
./test_device_logic
```

## Built with

C, ESP-IDF, LVGL, Swift, SwiftUI, Core Bluetooth, Cloudflare Workers, Stripe, 3D printing.

## Status

On sale, December 2026.
