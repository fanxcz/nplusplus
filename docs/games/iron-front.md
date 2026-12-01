# IRON FRONT — game prototype

IRON FRONT is a native 2D tower-defense prototype written in N++ with .npp source files. This first gameplay slice is asset-free: battlefield tiles, turret silhouettes, hostile units, status panels and firing effects are drawn through the shipped 2D runtime.

## Run

From the repository root with N++ and its optional SDL graphics runtime installed:

```sh
npp check examples/iron_front.npp --backend llvm
npp run examples/iron_front.npp --backend llvm
```

## Current prototype loop

- A winding, grid-based supply road is generated at startup.
- Enemy routes are found through std.pathfinding2d; grass is impassable and road cells are walkable.
- Enemies spawn in increasingly large waves, move along the returned route and damage the base when they escape.
- Three turret classes can be selected with 1/2/3 or the deployment cards and placed on unoccupied grass.
- Turrets acquire the nearest living enemy in range, fire on individual cooldowns and award credits for kills.
- Credits, lives, wave counter, pause, defeat and retry are implemented.

## Controls

| Input | Action |
|---|---|
| Enter | Start / retry |
| 1, 2, 3 | Select Gunner / Rapid / Artillery |
| Left mouse | Place selected turret on grass |
| P | Pause / resume |
| Esc | Exit |

## Scope and next work

This is a gameplay foundation, not a finished commercial game. The prototype currently uses primitive-drawn art, a fixed battlefield, one enemy movement profile and instant turret damage. Next slices should add reusable enemy/turret data, projectile entities, armor and damage types, status effects, map loading/editing, sprite animation, sound mixing, save data, richer waves and campaign progression. The game loop stays in N++; only reusable native runtime capabilities should be added when the standard library cannot implement them cleanly.
