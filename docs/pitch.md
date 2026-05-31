# Hold the Block — One-Page Pitch

## Hook

A first-person defense game where **combat and ownership visibly reshape a city
block**. Clear escalating waves, spend what you earn to claim and reinforce the
block, and watch a contested lot become a stronghold you fight to keep.

## The loop (3–5 minutes)

1. **Fight** — enemies advance and attack; gunplay has recoil, reloads, and weapon classes.
2. **Earn** — kills pay out build credits.
3. **Claim & build** — in the between-wave build window, take the parcel and raise a
   structure; holding it turns the block into a safe haven that heals you.
4. **Escalate** — each wave is larger and tougher. Survive them all to win.

## Why it is different

- **Ownership is a mechanic, not a menu.** Taking ground changes how the space plays
  and keeps you alive — defense and economy are the same decision.
- **Custom engine.** Built ground-up (fixed-timestep core, ECS-style world, OpenGL
  3.3 renderer, glTF assets) for tight control over feel and a clear path to scale.

## Status

- Playable vertical slice: full win/lose loop, escalating waves, build-to-survive,
  HUD, title/game-over screens, and audio cues.
- Reproducible Windows build with CI; one-command packaging to a shareable zip.

## Target

Open-world city block where each claimed lot reshapes the fight. PC first
(keyboard/mouse), engine designed with Xbox/controller support in mind.

## Ask

Validation playtests on the slice — is the fight-earn-build-escalate loop
satisfying enough to expand to multiple blocks?
