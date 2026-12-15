# Menagerie — Steering Patterns

Reference chart for all 10 murmuration steering patterns in
`src/sim/Murmuration.cpp` (`Murmuration::patternSteering`, `MenageriePattern`).

Patterns: **Drift, Swirl, Pulse, Scatter, Orbit, Ribbon, Vortex, Wander, Cascade, Helix**.

Each pattern returns a steering vector at a member's position, where:

- `offset = position - center`
- `radial` is the unit vector pointing outward from the flock centroid
- `tangent` is the perpendicular (rotational) unit vector
- `distance` is the member's distance from the centroid
- `radius` is the flock's current reference radius
- `phase` advances with time

The vector is normalised by the simulation, so the direction matters more than
the magnitude.

## Edge-seeking behaviour

| Pattern | Steering formula | Edge effect |
| --- | --- | --- |
| **Scatter** | `radial * 1.0` | **Strongest cause.** Pushes every member directly away from the flock centroid, so the flock expands until the boundary force stops it and it collects around the perimeter. Uses half the normal steering-pattern duration. |
| **Pulse** | `radial * m`, where `wave = sin(phase * 1.4)` and `m = wave * 1.4` when `wave >= 0` else `wave * 0.7` | Expands outward twice as strongly as it pulls inward. Short-lived: duration is capped at 2 seconds. |
| **Swirl** | `tangent * (0.9 + 0.15 * sin(phase * 1.3)) + radial * 0.08` | Mostly circling, but has a small constant outward bias, so it slowly expands. |
| **Drift** | `direction * (0.8 + 0.2 * sin(phase * 0.4))`, where `direction = (cos(wanderAngle), sin(wanderAngle))` | The whole flock translates together in one direction until it piles up against an edge, then the pattern changes. |
| **Wander** | `direction * (0.75 + 0.25 * sin(phase * 0.7))`, where `direction = (cos(wanderAngle), sin(wanderAngle))` | Same as Drift: collective travel toward an edge. |
| **Ribbon** | `(0.72 * cos(wanderAngle * 0.35), sin((position.x - center.x) * 0.012 + phase * 1.1) * 0.78)` | Mostly constant horizontal direction plus a vertical wave, so it drifts the flock toward the left or right edge. |
| **Cascade** | `(sin((position.x - center.x) * 0.016 - phase * 1.8) * 0.85, 0.65)` | A travelling wave that flows downward with a sideways ripple, so the flock drifts toward the bottom edge. |

## Rotational / stabilising patterns

| Pattern | Steering formula | Edge effect |
| --- | --- | --- |
| **Vortex** | `tangent * 1.12 + radial * -0.27` | Spirals inward, away from the edges. |
| **Orbit** | `tangent * 0.95 + radial * correction * 0.9`, where `correction = clamp((radius - distance) / radius, -1, 1)` | Pushes outward when a member is inside the reference radius and inward when outside, so it settles into a ring rather than expanding without limit. |
| **Helix** | `tangent * 0.90 + (0, sin(phase * 2.1 + (position.y - center.y) * 0.011) * 0.80)` | Rotates around the centroid while bobbing vertically, tracing a corkscrew that stays near the flock centre. |

## Notes

1. **Scatter is in the idle pattern set.** The idle patterns are
   `Drift`, `Pulse`, `Scatter`, `Ribbon`, `Wander` and `Cascade`. When the mouse
   is still, the circular patterns (`Swirl`, `Orbit`, `Vortex`, `Helix`) are
   excluded, but Scatter and Cascade can still send the flock to the edges.
2. **The boundary force keeps members inside the virtual rectangle.** The
   simulation's `boundaryForce` plus edge clamping prevents escape, so
   edge-seeking patterns accumulate members along an edge while the pattern
   persists.
3. If edge accumulation needs to be reduced, the most direct change is to make
   **Scatter** bounded (for example, scatter around a moving local target, or add
   an inward term that grows with distance). The fixed-direction patterns
   (`Drift`, `Wander`, `Ribbon`, `Cascade`) benefit from a weak centering term.
4. **Pattern durations are not all the same.** The normal range is 8.75–17.5 s
   (`Murmuration` defaults). **Pulse** is capped at 2 s, and **Scatter** uses
   half the normal range.
