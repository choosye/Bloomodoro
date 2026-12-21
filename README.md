# Bloomodoro
Half Life Hack Club Week 4 - Blooming Flower Lamp Timer

## What it is
A study timer shaped like a flower. You set how long you want to study with the knob, and as the time goes by, the flower slowly lights up petal by petal while a NeoPixel ring around the base fills up to show your progress. When the session is done, the whole flower is in full bloom.

<img width="807" height="680" alt="Screenshot 2026-12-21 at 9 43 37 AM" src="https://github.com/user-attachments/assets/5681ad47-51ef-4507-935b-c9ecbcec8b8b" />

## Why I made it
I wanted something for my desk that makes studying feel a bit more rewarding than staring at a phone timer. Instead of numbers counting down, you get to watch a flower bloom, and putting the phone away is easier when the timer isn't on it! 

## How it works

The display is made of NeoPixels: a **21-LED progress ring** under a frosted diffuser on top of the base, plus **8 petal LEDs**, one inside each petal.

| Mode | What you see |
| --- | --- |
| **Setting** | Turn the knob to pick 5–120 min. The ring lights up in blue, one LED per 5 minutes. The petals softly breathe. |
| **Running** | Press the knob to start. The ring fills up in warm white, and the 8 petals light up pink one by one as you study. Press again to pause. |
| **Done** | All petals glow, the ring pulses, and the buzzer plays a short chime. |

The reset button on the side cancels a session at any time. It's recessed on purpose so you don't bump it by accident.

## Hardware

There are two custom PCBs, both designed in KiCad.

**Main board (`PCB/Bloomie v1`)**: a 90 mm round board that sits inside the base.
- Seeed XIAO ESP32-S3 (powered by its USB-C port)
- 21 × SK6812MINI-E reverse-mount LEDs, mounted on the bottom of the board so they shine up through it into the diffuser ring. There is a 60° gap at the back for the XIAO and the reset button.
- 74AHCT1G125 level shifter, which turns the 3.3 V data signal into 5 V for the LEDs
- EC11 rotary encoder with push switch (the time knob)
- Passive buzzer driven by an MMBT3904 transistor, with a flyback diode
- Right-angle reset button, reached through a hole in the side of the base
- 3-pin connector that sends 5 V, GND and data up the stem to the petals

## Schematic
<img width="1058" height="396" alt="Screenshot 2026-12-21 at 10 36 31 AM" src="https://github.com/user-attachments/assets/2bc62c83-c324-4614-bd71-c028a53b2114" />

## PCB
<img width="861" height="664" alt="Screenshot 2026-12-21 at 10 38 37 AM" src="https://github.com/user-attachments/assets/175b935a-51f7-413d-802a-9f7f675c3bac" />

**Petal board (`PCB/Bloomie Petal`)**: a tiny 10 × 16 mm board, one per petal (×8).
- 1 × SK6812MINI-E + 100 nF capacitor
- IN and OUT 3-pin headers, so the 8 boards chain one after another

### How the light gets into the petals

Each petal board is glued to the inside face of its petal, about halfway up, with the LED facing the petal. The petals are printed thin (about 1 mm) in translucent PETG, so the whole petal glows. The boards are wired in a chain, and the last 3 wires go down through the hollow stem to the main board.

## CAD

Designed in Fusion 360 (`Hardware/`).

- **Base**: a round cup with a ledge inside for the PCB, a cutout for USB-C, and a slot for the reset button
- **Lid**: holes for the knob and buzzer, and a slot that holds the diffuser ring above the LEDs. A lip on the underside press-fits into the base.
- **Stem + hub**: hollow, so the petal wires can run down the middle
- **8 petals in 2 layers** (4 outer, 4 inner, rotated 45°): each one is printed on its own and glued onto the hub
- **Centre dome**: covers the hub and hides where the wires go in

| Part | Material | Qty |
| --- | --- | --- |
| Base, lids, stem | PLA | 1 each |
| Diffuser ring | Translucent PETG | 1 |
| Outer petal | Translucent PETG | 4 |
| Inner petal | Translucent PETG | 4 |
| Centre dome | PLA | 1 |

## Assembly
1. Solder the main board and the 8 petal boards.
2. Glue a petal board inside each petal, then chain them together with 30 AWG wire (OUT → IN).
3. Glue the outer petals onto the hub, then the inner ones.
4. Feed the last 3 wires down the stem and plug them into the main board.
5. Glue the dome on top of the hub.
6. Screw the main board into the base, put the diffuser ring in the lid, and press the lid on.

## Firmware
`Software/Bloomie.ino`, written for the Arduino core for ESP32 with the Adafruit NeoPixel library. It reads the knob, runs the timer and drives the LEDs and buzzer. LED brightness is capped because everything runs off USB power. The firmware hasn't been tested on real hardware yet; that happens in build week.

## Future ideas (v2)
- Motorised petals that actually open as the timer runs
- A battery, so it doesn't need a cable
- Inner petals that are more upright, like a real magnolia

## Repo contents

```
Hardware/   Fusion 360 file (.f3d), STEP, and STLs for every printed part
PCB/        KiCad files for the main board and the petal board
Software/   Arduino firmware
BOM.csv     Parts list
JOURNAL.md  Design log (synced from Half Life)
```
