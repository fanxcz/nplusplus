# IRON FRONT — 100-level campaign

IRON FRONT is a native 2D tower-defense campaign written in N++ with .npp source files. It opens a 1920×1080 Full HD window and uses a 1280×720 logical layout for consistent scaling. Units and emplacements are layered procedural models drawn by the shipped 2D runtime; no external art pack is currently required.

## Run

From the repository root with N++ and its optional SDL graphics runtime installed. The explicit LLVM backend selects compiled execution; direct `.npp` launches also use automatic backend selection rather than the VM:

```sh
npp check examples/iron_front.npp --backend llvm
npp run examples/iron_front.npp --backend llvm
```

## Current prototype loop

- A winding, grid-based supply road is generated at startup.
- Enemy routes are found through std.pathfinding2d; grass is impassable and road cells are walkable.
- The campaign contains 100 sequential levels with increasing enemy counts, health, speed and rewards.
- Four sector road layouts rotate every ten levels; routes are rebuilt with std.pathfinding2d.
- Scout, fast, heavy and boss vehicle classes have different silhouettes and combat stats. A boss convoy appears on every tenth level.
- Enemies move along the active route and damage the base when they escape.
- Three turret classes can be selected with 1/2/3 or the deployment cards and placed on unoccupied grass.
- Turrets acquire the nearest living enemy in range and launch moving shells with individual cooldowns. Shells advance through `std.projectile2d`, can miss moving targets, and apply damage only on collision.
- Inactive enemy and projectile slots are recycled to keep memory usage bounded during long wave runs.
- Kills award credits; clearing a wave grants a reinforcement bonus.
- Credits, lives, level counter, pause, defeat, campaign victory and retry are implemented.

## Controls

| Input | Action |
|---|---|
| Enter | Start / retry |
| 1, 2, 3 | Select Gunner / Rapid / Artillery |
| Left mouse | Place selected turret on grass |
| P | Pause / resume |
| Esc | Exit |

## Scope and next work

This is a gameplay foundation, not a finished commercial game. The prototype currently uses primitive-drawn art, a fixed battlefield and one enemy movement profile. Next slices should add sprite-based art and animation, more enemy classes, armor and damage types, splash damage, status effects, map loading/editing, sound mixing, save data, richer wave scripting and campaign progression. The game loop stays in N++; only reusable native runtime capabilities should be added when the standard library cannot implement them cleanly.


## N++ game-library additions

The prototype is backed by two reusable N++ modules added for this project: [std.pathfinding2d](../std/pathfinding2d.md) for deterministic grid routes, and [std.projectile2d](../std/projectile2d.md) for projectile motion, lifetime and hit tests. Both are implemented in `.npp` and have regression coverage.
