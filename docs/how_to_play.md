# Hold the Block — How to Play

You are defending a single city block. Waves of enemies advance and attack. Fight
them off, spend the build credits you earn to claim and reinforce the block, and
survive every wave.

## Goal

- **Win:** survive all waves.
- **Lose:** your health reaches zero.
- Between waves there is a short **build window** — claim the parcel and build to
  make the block a safe haven (holding it regenerates your health).

## Controls

- **W / A / S / D** — move
- **Mouse** — look
- **L-Shift** — sprint
- **Space** — jump
- **Left mouse / L-Ctrl** — fire
- **1 / 2 / 3** — sidearm / rifle / marksman
- **R** — reload
- **E** — interact (terminals/parcels) or pick up / drop a nearby prop
- **Right mouse / F** — throw a held prop
- **B** — claim / build / upgrade in a build parcel
- **C** — capture-mode (golden-hour) framing
- **T** — restart the run
- **Esc** — quit

At the **title screen**, press **fire** to start.

## HUD

- Top-left: **HP** bar and **WAVE** pips (filled up to the current wave).
- Top-right: **KILLS** and **CREDITS**.
- A red screen flash means you are taking damage; a yellow tick on the crosshair
  means your shot landed.

## Settings (environment variables)

- `PLAYTEST_SENSITIVITY=1.5` — mouse look sensitivity multiplier.
- `PLAYTEST_MUTE=1` — disable audio.
- `PLAYTEST_MAX_FRAMES=600` — auto-exit after N frames (used for automated smoke runs).
