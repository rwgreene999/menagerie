# Menagerie

`Menagerie` is a Linux desktop toy and learning project written in C++/Qt6. It
draws a live murmuration of 10–5000 flock members that follow your mouse, avoid
each other, gather when you move the mouse quickly, and periodically choose a
new group movement pattern. The flock can be birds, bats, fish or small glowing
dots.

![Menagerie screenshot](docs/screenshot.png)

# personal note: 
this is just some fun code to practice having opencode write software for me.  There were 10 updates to the original request over the course of an afternoon before I decided to push to github.  After the initial post, I updated with minor changes as indicated by github records. 



## Features

- 10–5000 flock members (default 100), with wing-flap animation for birds and
  bats, tail-swim animation for fish, and small glowing sprites for dots.
- Built-in flock styles: **Birds**, **Bats**, **Small dots** and **Fish**.
- In the **Birds** style, a hills-and-trees landscape covers the bottom 15% of
  the window over the chosen background; birds continue to fly over it.
- In the **Fish** style, the top 20% shows a light blue sky above a lake with
  lily pads and kelp; fish continue to swim through it.
- Style scenery overlays can be turned on/off in options or with
  `--show-overlays` / `--no-overlays`.
- Boids-style simulation: separation, alignment, cohesion and mouse seeking.
- Adjustable neighbour cap (8–512, default 64) that keeps dense flocks fast;
  it can be changed live from the options popup or with `--neighbor-cap`.
- Fast mouse movement makes the flock gather around the pointer, while a configurable mouse tolerance keeps members from piling directly on top of it.
- Every 8.75–17.5 seconds the flock switches to a different random murmuration
  pattern: Drift, Swirl, Pulse, Scatter, Orbit, Ribbon, Vortex, Wander, Cascade
  or Helix.
- When the mouse stops moving, pointer attraction fades out and the flock avoids
  closed circular patterns, so it drifts naturally instead of orbiting the
  parked cursor.
- Ten color patterns with adjustable color-change speed.
- Click inside the window to open the options popup.
- Right-click to lock a specific steering pattern, or choose **Random** to resume
  automatic rotation.
- Optional debug information shows the active steering pattern in the title bar.
- Full-screen mode (F11) with no title bar or borders.
- Virtual flight bounds are 10% larger than the visible window, so flock
  members can fly just outside the window and back in. Birds keep clear of the
  bottom of the window (the ground) and fish keep clear of the top (the
  surface).
- Settings are saved in the standard XDG configuration location:
  `~/.config/menagerie/menagerie.conf`.
- CLI overrides for every saved option.
- Swappable sprites: the built-in art can be replaced with a PNG pack without
  recompiling.
- A single native executable, a `.deb` installer and an optional single-file
  portable bundle.

## Requirements

- C++17 compiler and CMake 3.21 or newer.
- Qt 6.2 or newer: Core, Gui and Widgets development packages.

On Ubuntu 22.04/24.04, Linux Mint and similar Debian-based distributions:

```bash
sudo apt install build-essential cmake qt6-base-dev
```

## Build and run

From this project directory:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/menagerie
```

Run the tests:

```bash
ctest --test-dir build --output-on-failure
# or directly: ./build/menagerie_tests
```

## Controls

| Input | Action |
| --- | --- |
| Move mouse | Lead the flock |
| Quick mouse movement | Flock gathers around the pointer |
| Left click inside the window | Open/close the options popup |
| Right click inside the window | Choose a steering pattern, or **Random** to resume automatic rotation |
| F11 | Toggle full screen (no title bar or borders) |
| Esc | Close the popup, or leave full screen |
| Ctrl+Q | Quit |

The options popup contains:

- **Flock size** — 10 to 5000 items, default 100. Drag the slider for a small
  flock up to the full 5000-item flock, or type an exact value.
- **Neighbor cap** — 8 to 512 neighbors per member, default 64. Lower values
  are faster when the flock is dense; changes apply immediately.
- **Flock style** — Birds, Bats, Small dots, or Fish.
- **Color pattern** — Rainbow, Warm sunset, Cool breeze, Ocean, Fire, Forest,
  Neon, Pastel, Monochrome, or Original art (no tinting).
- **Flock speed** — 0.2× to 3.0×.
- **Mouse tolerance** — 0 to 400 px, default 60. Sets how close flock members
  try to get to the mouse pointer (0 allows them to pile on the cursor).
- **Color speed** — 0.0× (static colors) to 3.0×.
- **Background** — any color via the color picker.
- **Full screen** — same as F11.
- **Debug information** — show the active steering pattern in the window title.
- **Reset**, **Save now**, **Close**, and **Quit Menagerie** buttons.

The steering pattern normally rotates automatically. Pick a specific pattern from
the right-click menu to hold it in place; choose **Random** to let it resume.

Changes are applied live and saved automatically (debounced by about half a
second). The **Save now** button writes immediately.

## Command line

```text
menagerie [options]

-n, --count <count>         Flock size (10-5000, default 100)
-k, --neighbor-cap <count>  Max neighbours per member (8-512, default 64)
-s, --speed <factor>        Flock speed multiplier (0.2-3.0, default 1.0)
-p, --pattern <pattern>     rainbow, warm, cool, ocean, fire, forest, neon,
                            pastel, mono, original
-t, --flock-style <style>   Flock style: birds, bats, dots or fish (default birds)
    --show-overlays         Show style scenery overlays (default)
    --no-overlays          Hide style scenery overlays
-c, --color-speed <factor>  Color change speed (0-3.0, default 1.0)
    --mouse-tolerance <px>  Mouse keep-away distance (0-400, default 60)
-b, --background <#rrggbb>  Background color (default #0b1020)
-f, --fullscreen            Start full screen
    --windowed              Start windowed, overriding the saved setting
    --debug                 Show the current steering pattern in the title
    --no-debug              Hide debug information, overriding the saved setting
    --sprites <directory>   Use custom PNG sprites
    --config <file>         Use an alternate config file
    --reset-config          Reset saved settings to defaults
    --no-save               Do not write settings during this run
    --screenshot <file>     Render one PNG frame and exit
    --smoke-test            Start briefly and exit (packaging test)
-h, --help                  Show help
-v, --version               Show version
```

Examples:

```bash
menagerie --count 800 --speed 1.6 --pattern ocean --background '#06101c'
menagerie --flock-style bats --count 2500 --pattern mono
menagerie --flock-style fish --count 1200 --pattern ocean --speed 0.9
menagerie --flock-style dots --count 5000 --pattern neon --color-speed 2
menagerie --flock-style dots --count 5000 --neighbor-cap 32 --pattern neon
menagerie --fullscreen --pattern neon --color-speed 2
menagerie --sprites "$HOME/Pictures/my-birds" --count 300
menagerie --config /tmp/menagerie-test.conf --reset-config
```

Command-line values override the saved configuration for that run. They are
written to the configuration file when settings are saved (on exit, or when
something is changed in the popup). Use `--no-save` for a guaranteed read-only
session.

## Configuration file

The default path is:

```text
$XDG_CONFIG_HOME/menagerie/menagerie.conf
```

which is normally `~/.config/menagerie/menagerie.conf`. The file is ordinary INI text:

```ini
[menagerie]
background=#0b1020
colorPattern=rainbow
colorSpeed=1
count=100
debug=false
formatVersion=4
fullscreen=false
mouseTolerance=60
neighborCap=64
showOverlays=true
speed=1
style=birds
```

If the file is missing or a value is out of range, sensible defaults are used.
`--config FILE` selects another file, which is handy for learning and testing.

## Sprites and flock styles

Four built-in sprite packs are available:

- `birds` — four bird shapes, each with three wing-flap frames.
- `bats` — four bat shapes, each with three wing-flap frames.
- `fish` — four fish shapes, each with three tail-swim frames.
- `dots` — five small glowing dot shapes, ideal for very large flocks.

The built-in sprites are generated by `tools/generate_sprites.py` (Python 3 +
Pillow). They are plain light silhouettes with transparent backgrounds and are
tinted at runtime to match the chosen color pattern.

Regenerate the built-in art, styles and icons with:

```bash
python3 tools/generate_sprites.py
```

You can replace the sprites without recompiling:

```bash
menagerie --sprites /path/to/my/bird/pngs
```

or set `MENAGERIE_SPRITE_DIR=/path/to/my/bird/pngs`. An external sprite directory
takes precedence over the selected flock style.

Rules for a custom pack:

- Only `*.png` files are used, in filename order.
- Images should have a transparent background and be roughly square.
- If the number of files is a multiple of three, each group of three files is
  treated as the three animation frames of one shape (shape-major order).
  Otherwise every file is treated as a separate, static shape.
- Sprites are pre-scaled to a small canvas, pre-rotated into 16 directions and
  pre-tinted for each palette color, so custom art should remain readable at
  around 24 logical pixels.
- Choose the **Original art** color pattern if you want your PNG colors used
  as-is instead of being tinted.

The built-in art is deliberately plain so it can be replaced in a future
version without touching the simulation or rendering code.

## Full screen and virtual bounds

In windowed mode the physical window is the visible area. By default the
simulation's virtual bounds are 1.1× the window in each dimension: 5% beyond
every edge, so members may disappear just outside the window and return while
never leaving the virtual rectangle. In full screen, the same rule is
recalculated from the full-screen size.

The vertical bounds are adjusted to suit each flock style. For **Birds**, the
bottom 10% of the window is treated as the ground, so even edge-seeking
patterns cannot drive the flock into it. For **Fish**, the top 10% is treated
as the surface, so the school stays underwater. **Bats** and **Small dots**
use the full virtual rectangle (5% beyond every edge).

## Packaging

### Debian package

```bash
cd build
cpack -G DEB
```

This produces `menagerie-1.0.0-Linux.deb`. Install it with:

```bash
sudo apt install ./menagerie-1.0.0-Linux.deb
```

The package installs the executable, desktop entry and hicolor icons. Remove
it with `sudo apt remove menagerie`.

The dependency list deliberately accepts both the pre-`t64` and `t64` Qt 6
package names used by Ubuntu 22.04 and 24.04, so one package can install on
either scheme.

### Single-file portable bundle

```bash
cmake --build build --target portable
```

This creates `menagerie-1.0.0-portable.run` in the build directory. It is one
self-extracting executable containing the app, the Qt runtime libraries and the
XCB/Wayland platform plugins. Copy it anywhere and run:

```bash
chmod +x menagerie-1.0.0-portable.run
./menagerie-1.0.0-portable.run
```

It extracts into the user cache directory and launches the app. The bundle is
built against the host distribution's glibc and graphics stack, so use the
`.deb` when installing on a different or older Ubuntu release. See
`packaging/make-portable.sh` for the exact library collection rules.

## Compatibility notes

- **Source builds:** Qt 6.2 or newer on any modern Linux distribution should
  work. The code uses only Core, Gui and Widgets.
- **`.deb`:** the package itself uses flexible dependencies, but it contains a
  native binary. Building on Ubuntu 24.04 and installing on 22.04 is not
  guaranteed because the Qt libraries themselves differ; build the `.deb` on
  the oldest release you intend to support if you need certainty.
- **Portable bundle:** the bundled Qt libraries come from the build host.
  A bundle built on Ubuntu 24.04 (glibc 2.39, Qt 6.4) will not run on Ubuntu
  22.04 (glibc 2.35). Build on 22.04 for a bundle that runs on 22.04 and newer.
  Bundling glibc is intentionally avoided.

## Project layout

| Path | Purpose |
| --- | --- |
| `src/main.cpp` | Application setup, CLI merge, normal/screenshot/smoke startup |
| `src/MenagerieSettings.h/.cpp` | Plain settings struct, ranges and sanitising |
| `src/AppConfig.*` | XDG config file load/save |
| `src/ColorPalette.*` | Color patterns and palette sampling |
| `src/CommandLine.*` | `QCommandLineParser` options and validation |
| `src/core/Vec2.h` | Small 2-D vector helpers |
| `src/sim/MenagerieSimulation.*` | Boids forces, integration, virtual bounds |
| `src/sim/SpatialGrid.*` | Uniform grid for efficient neighbour queries |
| `src/sim/Murmuration.*` | Random murmuration patterns and transitions |
| `src/render/SpriteAtlas.*` | Load, scale, rotate and tint sprite atlases |
| `src/ui/MenagerieWidget.*` | 60 fps drawing, mouse input and overlays |
| `src/ui/OptionsDialog.*` | Click-to-open controls popup |
| `src/ui/MainWindow.*` | Window, full screen, shortcuts and saving |
| `assets/sprites/` | Built-in bird PNGs |
| `assets/sprites_bats/` | Built-in bat PNGs |
| `assets/sprites_fish/` | Built-in fish PNGs |
| `assets/sprites_dots/` | Built-in small-dot PNGs |
| `assets/icons/` | App icon (SVG and PNG sizes) |
| `resources.qrc` | Qt resource bundle |
| `packaging/` | Desktop entry and portable-bundle script |
| `tools/generate_sprites.py` | Regenerates sprites and icons |
| `tests/test_core.cpp` | Vector, palette, config, simulation and atlas tests |

The simulation is intentionally free of widgets so the boids code can be read,
tested and reused independently of the GUI.

## Troubleshooting

- **No window / platform plugin error** — install the Qt 6 XCB platform plugin
  for your distribution (usually pulled in by the Qt packages). The `.deb`
  declares the Qt runtime dependencies.
- **Blurry or very small sprites** — the sprite canvas is intentionally small
  for performance with 5000 items. Use `--count` with a smaller flock, choose
  the **Bats** style for a bolder silhouette, or supply a custom sprite pack
  with high-contrast artwork.
- **Slow frame rate in a large, dense flock** — lower the **Neighbor cap** in
  the options popup (for example 32) or start with `--neighbor-cap 32`. Raise it
  again if you prefer denser flocking behaviour over speed.
- **Settings not saved** — check that `~/.config/menagerie/` is writable and that
  you did not start with `--no-save`. The options popup shows the save path.
- **Wayland** — the app uses Qt's normal platform integration. If your
  compositor does not position tool windows as expected, the options popup may
  appear at the compositor's chosen location; all controls still work.

## License

This is a personal learning project. Add a license file before redistributing
publicly if you need explicit terms.
