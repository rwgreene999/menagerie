#!/usr/bin/env python3
"""Generate the built-in Menagerie bird, bat, fish and dot sprites and icons.

The sprites are deliberately plain, light silhouettes on a transparent
background.  The runtime tints them with the selected colour pattern, so the
artwork can be replaced in a later release without touching the renderer.

Run from anywhere:

    python3 tools/generate_sprites.py

Requires Python 3 and Pillow (``pip install pillow``).
"""

from __future__ import annotations

import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
SPRITE_DIR = ROOT / "assets" / "sprites"
BAT_SPRITE_DIR = ROOT / "assets" / "sprites_bats"
FISH_SPRITE_DIR = ROOT / "assets" / "sprites_fish"
DOT_SPRITE_DIR = ROOT / "assets" / "sprites_dots"
ICON_DIR = ROOT / "assets" / "icons"
PNG_ICON_DIR = ICON_DIR / "png"

SIZE = 96
SUPERSAMPLE = 4
SHAPES = 4
FRAMES = 3

# span: half wingspan in the 100x100 design box
# sweep: how far the wing tips trail behind the body
# tail: shape of the tail (0 = rounded, 1 = forked)
# body: body length scale
SHAPE_SPECS = [
    {"span": 45.0, "sweep": 14.0, "tail": 0, "body": 1.00},  # gull
    {"span": 40.0, "sweep": 23.0, "tail": 1, "body": 0.92},  # swallow
    {"span": 36.0, "sweep": 7.0, "tail": 0, "body": 1.12},   # starling
    {"span": 43.0, "sweep": 30.0, "tail": 1, "body": 0.86},  # swift
]

BAT_SHAPE_SPECS = [
    {"span": 47.0, "sweep": 9.0, "tail": 1, "body": 1.00, "ear": 1.00},  # pipistrelle
    {"span": 41.0, "sweep": 15.0, "tail": 0, "body": 0.90, "ear": 0.85}, # horseshoe
    {"span": 50.0, "sweep": 5.0, "tail": 1, "body": 1.10, "ear": 1.12},  # fruit bat
    {"span": 39.0, "sweep": 20.0, "tail": 0, "body": 0.86, "ear": 0.92}, # long-eared
]

# Fish are drawn from above (like the birds) and point to the right in the
# design box so the same 16-way rotation atlas works unchanged.
# length: half body length; width: half body width
# tail: tail-fin length; fin: pectoral-fin spread; angle: slight per-shape tilt
FISH_SHAPE_SPECS = [
    {"length": 20.0, "width": 7.0, "tail": 17.0, "fin": 6.0, "angle": -5.0},  # minnow
    {"length": 16.0, "width": 10.5, "tail": 14.0, "fin": 5.0, "angle": 4.0},  # sunfish
    {"length": 24.0, "width": 5.2, "tail": 19.0, "fin": 4.5, "angle": 0.0},   # needlefish
    {"length": 18.0, "width": 9.0, "tail": 15.0, "fin": 8.0, "angle": 8.0},   # angelfish
]

DOT_SPECS = [
    {"radius": 11.0, "glow": 1.6},
    {"radius": 7.0, "glow": 2.2},
    {"radius": 14.0, "glow": 1.3},
    {"radius": 4.8, "glow": 2.6},
    {"radius": 9.0, "glow": 1.9},
]


def _scaled(points, scale, cx, cy):
    return [(cx + x * scale, cy + y * scale) for x, y in points]


def _wing_points(spec, frame, side):
    """Right wing (side=1) or left wing (side=-1) in design coordinates."""
    spread = (1.0, 0.60, 0.24)[frame]
    span = spec["span"] * spread
    sweep = spec["sweep"] * (0.55 + 0.45 * spread)
    tip_x = -sweep - 6.0 * (1.0 - spread)
    tip_y = span
    points = [
        (9.0, -4.5),
        (1.0, -8.0),
        (tip_x * 0.35, -tip_y * 0.60),
        (tip_x, -tip_y),
        (tip_x + 7.0, -tip_y * 0.74),
        (-7.0, -5.0),
    ]
    return [(x, y * side) for x, y in points]


def draw_bird(shape: int, frame: int, size: int = SIZE) -> Image.Image:
    spec = SHAPE_SPECS[shape]
    canvas = size * SUPERSAMPLE
    scale = canvas / 100.0
    cx = cy = canvas / 2.0

    img = Image.new("RGBA", (canvas, canvas), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    wing_fill = (232, 238, 250, 196)
    body_fill = (246, 249, 255, 238)

    # Wings first so the body reads as being on top.
    for side in (-1, 1):
        pts = _scaled(_wing_points(spec, frame, side), scale, cx, cy)
        draw.polygon(pts, fill=wing_fill)

    body_scale = spec["body"]
    # Tail.
    tail_len = 32.0
    if spec["tail"]:
        tail = [(-17, 0), (-tail_len, -8), (-tail_len + 7, 0), (-tail_len, 8)]
    else:
        tail = [(-17, 0), (-tail_len, -6), (-tail_len + 5, 0), (-tail_len, 6)]
    draw.polygon(_scaled(tail, scale, cx, cy), fill=body_fill)

    # Body.
    body_half = 6.0 * body_scale
    draw.ellipse(
        _scaled(
            [(-21.0 * body_scale, -body_half), (16.0 * body_scale, body_half)],
            scale,
            cx,
            cy,
        ),
        fill=body_fill,
    )

    # Head and beak.
    head_cx = 20.0 * body_scale
    head_r = 6.4 * body_scale
    draw.ellipse(
        [
            cx + (head_cx - head_r) * scale,
            cy - head_r * scale,
            cx + (head_cx + head_r) * scale,
            cy + head_r * scale,
        ],
        fill=body_fill,
    )
    beak = [(head_cx + head_r - 1, 0), (head_cx + head_r + 7, -2), (head_cx + head_r + 7, 2)]
    draw.polygon(_scaled(beak, scale, cx, cy), fill=(248, 230, 190, 235))

    # A faint highlight along the leading edge of each wing gives the tiny
    # sprite a little depth without depending on the tint colour.
    for side in (-1, 1):
        pts = _scaled(_wing_points(spec, frame, side)[:4], scale, cx, cy)
        draw.line(pts, fill=(255, 255, 255, 90), width=max(1, int(1.1 * SUPERSAMPLE)))

    img = img.filter(ImageFilter.GaussianBlur(radius=0.55 * SUPERSAMPLE))
    img = img.resize((size, size), Image.LANCZOS)

    # Slightly rotate alternate shapes so a flock does not look stamped.
    angle = (-8.0, 5.0, 0.0, 11.0)[shape]
    if angle:
        img = img.rotate(angle, resample=Image.BICUBIC, expand=False)
    return img


def _bat_wing_points(spec, frame, side):
    """Right wing (side=1) or left wing (side=-1) in design coordinates."""
    spread = (1.0, 0.72, 0.34)[frame]
    span = spec["span"] * spread
    sweep = spec["sweep"] * (0.55 + 0.45 * spread)
    tip_x = -sweep - 4.0 * (1.0 - spread)
    tip_y = span
    points = [
        (8.0, -3.5),
        (1.0, -5.0),
        (tip_x * 0.28, -tip_y * 0.50),
        (tip_x * 0.80, -tip_y * 0.86),
        (tip_x, -tip_y),
        (tip_x + 7.0, -tip_y * 0.78),
        (tip_x + 13.0, -tip_y * 0.62),
        (-5.0, -4.0),
    ]
    return [(x, y * side) for x, y in points]


def draw_bat(shape: int, frame: int, size: int = SIZE) -> Image.Image:
    spec = BAT_SHAPE_SPECS[shape]
    canvas = size * SUPERSAMPLE
    scale = canvas / 100.0
    cx = cy = canvas / 2.0

    img = Image.new("RGBA", (canvas, canvas), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    wing_fill = (214, 224, 248, 202)
    body_fill = (242, 247, 255, 238)

    # Broad membrane wings first, then the compact body on top.
    for side in (-1, 1):
        pts = _scaled(_bat_wing_points(spec, frame, side), scale, cx, cy)
        draw.polygon(pts, fill=wing_fill)

    body_scale = spec["body"]
    body_half = 5.2 * body_scale
    tail_len = 22.0 * body_scale
    if spec["tail"]:
        tail = [(-12, 0), (-tail_len, -5), (-tail_len + 4, 0), (-tail_len, 5)]
    else:
        tail = [(-12, 0), (-tail_len, -3), (-tail_len + 3, 0), (-tail_len, 3)]
    draw.polygon(_scaled(tail, scale, cx, cy), fill=body_fill)

    draw.ellipse(
        _scaled(
            [(-15.0 * body_scale, -body_half), (12.0 * body_scale, body_half)],
            scale,
            cx,
            cy,
        ),
        fill=body_fill,
    )

    # Head and pointed ears.
    head_cx = 15.0 * body_scale
    head_r = 5.2 * body_scale
    draw.ellipse(
        [
            cx + (head_cx - head_r) * scale,
            cy - head_r * scale,
            cx + (head_cx + head_r) * scale,
            cy + head_r * scale,
        ],
        fill=body_fill,
    )
    ear = 6.0 * spec["ear"] * body_scale
    for side in (-1, 1):
        draw.polygon(
            _scaled(
                [
                    (head_cx - 1.0, side * head_r * 0.30),
                    (head_cx + ear, side * head_r * 0.10),
                    (head_cx + head_r * 0.15, side * (head_r + ear)),
                ],
                scale,
                cx,
                cy,
            ),
            fill=body_fill,
        )

    # A faint leading-edge highlight makes the wing shape readable when tinted.
    for side in (-1, 1):
        pts = _scaled(_bat_wing_points(spec, frame, side)[:5], scale, cx, cy)
        draw.line(pts, fill=(255, 255, 255, 84), width=max(1, int(1.0 * SUPERSAMPLE)))

    img = img.filter(ImageFilter.GaussianBlur(radius=0.55 * SUPERSAMPLE))
    img = img.resize((size, size), Image.LANCZOS)

    angle = (-6.0, 4.0, 0.0, 9.0)[shape]
    if angle:
        img = img.rotate(angle, resample=Image.BICUBIC, expand=False)
    return img


def draw_fish(shape: int, frame: int, size: int = SIZE) -> Image.Image:
    spec = FISH_SHAPE_SPECS[shape]
    canvas = size * SUPERSAMPLE
    scale = canvas / 100.0
    cx = cy = canvas / 2.0

    img = Image.new("RGBA", (canvas, canvas), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    body_fill = (242, 247, 255, 240)
    fin_fill = (224, 236, 252, 196)
    ridge_fill = (252, 254, 255, 255)

    half_length = spec["length"]
    half_width = spec["width"]
    tail_swing = (5.5, 0.0, -5.5)[frame]

    # Pectoral fins first so the body sits on top of their roots.
    for side in (-1, 1):
        fin = [
            (0.0, side * half_width * 0.72),
            (7.0, side * (half_width + spec["fin"])),
            (-8.0, side * half_width * 0.92),
        ]
        draw.polygon(_scaled(fin, scale, cx, cy), fill=fin_fill)

    # Forked caudal (tail) fin: two lobes that sweep up and down as it swims.
    tail_base = -half_length + 1.0
    tail_tip = tail_base - spec["tail"]
    tail_spread = half_width * 0.62 + 4.0
    upper_lobe = [
        (tail_base, 1.5),
        (tail_tip, tail_spread + tail_swing),
        (tail_tip + 7.0, 1.0 + tail_swing * 0.45),
        (tail_base, -1.0),
    ]
    lower_lobe = [
        (tail_base, -1.5),
        (tail_tip, -tail_spread + tail_swing),
        (tail_tip + 7.0, -1.0 + tail_swing * 0.45),
        (tail_base, 1.0),
    ]
    draw.polygon(_scaled(upper_lobe, scale, cx, cy), fill=fin_fill)
    draw.polygon(_scaled(lower_lobe, scale, cx, cy), fill=fin_fill)

    # Body, with a slightly pointed snout at the leading edge.
    draw.ellipse(
        _scaled([(-half_length, -half_width), (half_length, half_width)], scale, cx, cy),
        fill=body_fill,
    )
    snout = [
        (half_length * 0.80, -half_width * 0.62),
        (half_length + 4.5, 0.0),
        (half_length * 0.80, half_width * 0.62),
    ]
    draw.polygon(_scaled(snout, scale, cx, cy), fill=body_fill)

    # Dorsal ridge: a slim highlight along the centre line reads as the fin
    # when the sprite is only a couple of dozen pixels wide.
    ridge = [
        (-half_length * 0.45, -1.8),
        (half_length * 0.55, -1.8),
        (half_length * 0.35, 1.8),
        (-half_length * 0.60, 1.8),
    ]
    draw.polygon(_scaled(ridge, scale, cx, cy), fill=ridge_fill)

    # Leading-edge highlight on the upper side.
    highlight = _scaled(
        [(-half_length * 0.55, -half_width * 0.78),
         (half_length * 0.72, -half_width * 0.42)],
        scale,
        cx,
        cy,
    )
    draw.line(highlight, fill=(255, 255, 255, 96), width=max(1, int(1.0 * SUPERSAMPLE)))

    img = img.filter(ImageFilter.GaussianBlur(radius=0.55 * SUPERSAMPLE))
    img = img.resize((size, size), Image.LANCZOS)

    if spec["angle"]:
        img = img.rotate(spec["angle"], resample=Image.BICUBIC, expand=False)
    return img


def generate_sprites() -> None:
    SPRITE_DIR.mkdir(parents=True, exist_ok=True)
    for shape in range(SHAPES):
        for frame in range(FRAMES):
            image = draw_bird(shape, frame)
            path = SPRITE_DIR / f"bird_{shape * FRAMES + frame:02d}.png"
            image.save(path)
            print(f"  {path.relative_to(ROOT)}")


def generate_bats() -> None:
    BAT_SPRITE_DIR.mkdir(parents=True, exist_ok=True)
    for shape in range(len(BAT_SHAPE_SPECS)):
        for frame in range(FRAMES):
            image = draw_bat(shape, frame)
            path = BAT_SPRITE_DIR / f"bat_{shape * FRAMES + frame:02d}.png"
            image.save(path)
            print(f"  {path.relative_to(ROOT)}")


def generate_fish() -> None:
    FISH_SPRITE_DIR.mkdir(parents=True, exist_ok=True)
    for shape in range(len(FISH_SHAPE_SPECS)):
        for frame in range(FRAMES):
            image = draw_fish(shape, frame)
            path = FISH_SPRITE_DIR / f"fish_{shape * FRAMES + frame:02d}.png"
            image.save(path)
            print(f"  {path.relative_to(ROOT)}")


def draw_dot(index: int, size: int = SIZE) -> Image.Image:
    spec = DOT_SPECS[index]
    canvas = size * SUPERSAMPLE
    scale = canvas / 100.0
    cx = cy = canvas / 2.0
    radius = spec["radius"] * scale

    img = Image.new("RGBA", (canvas, canvas), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    for multiplier, alpha in ((2.2, 32), (1.65, 60), (1.25, 104)):
        glow = radius * multiplier
        draw.ellipse(
            [cx - glow, cy - glow, cx + glow, cy + glow],
            fill=(235, 244, 255, alpha),
        )
    draw.ellipse(
        [cx - radius, cy - radius, cx + radius, cy + radius],
        fill=(248, 251, 255, 244),
    )

    img = img.filter(ImageFilter.GaussianBlur(radius=spec["glow"] * SUPERSAMPLE * 0.35))
    return img.resize((size, size), Image.LANCZOS)


def generate_dots() -> None:
    DOT_SPRITE_DIR.mkdir(parents=True, exist_ok=True)
    for index in range(len(DOT_SPECS)):
        image = draw_dot(index)
        path = DOT_SPRITE_DIR / f"dot_{index:02d}.png"
        image.save(path)
        print(f"  {path.relative_to(ROOT)}")


def _icon_base() -> Image.Image:
    size = 512
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))

    # Rounded-square background with a vertical night-sky gradient.
    bg = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    draw = ImageDraw.Draw(bg)
    for y in range(size):
        t = y / (size - 1)
        r = int(20 + (8 - 20) * t)
        g = int(38 + (16 - 38) * t)
        b = int(74 + (32 - 74) * t)
        draw.line([(0, y), (size, y)], fill=(r, g, b, 255))
    mask = Image.new("L", (size, size), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, size - 1, size - 1], radius=110, fill=255)
    img.paste(bg, (0, 0), mask)

    # Three bird silhouettes of different sizes.
    birds = [
        (0, 0.62, (130, 300), 0.95),
        (3, 0.54, (300, 180), 0.72),
        (1, 0.55, (345, 340), 0.50),
    ]
    for shape, frame_f, center, scale in birds:
        frame = min(FRAMES - 1, max(0, int(frame_f)))
        bird = draw_bird(shape, frame, size=256)
        width = max(24, int(330 * scale))
        bird = bird.resize((width, width), Image.LANCZOS)
        # Recolour the silhouette for the icon (soft blue-white).
        tinted = Image.new("RGBA", bird.size, (226, 240, 255, 255))
        tinted.putalpha(bird.getchannel("A"))
        img.alpha_composite(
            tinted,
            (center[0] - width // 2, center[1] - width // 2),
        )

    return img


def generate_icons() -> None:
    ICON_DIR.mkdir(parents=True, exist_ok=True)
    PNG_ICON_DIR.mkdir(parents=True, exist_ok=True)
    base = _icon_base()
    for size in (16, 24, 32, 48, 64, 128, 256):
        image = base.resize((size, size), Image.LANCZOS)
        path = PNG_ICON_DIR / f"menagerie-{size}.png"
        image.save(path)
        print(f"  {path.relative_to(ROOT)}")

    base.resize((256, 256), Image.LANCZOS).save(ICON_DIR / "menagerie.png")
    print(f"  {(ICON_DIR / 'menagerie.png').relative_to(ROOT)}")


def main() -> None:
    print("Generating bird sprites:")
    generate_sprites()
    print("Generating bat sprites:")
    generate_bats()
    print("Generating fish sprites:")
    generate_fish()
    print("Generating dot sprites:")
    generate_dots()
    print("Generating icons:")
    generate_icons()
    print("Done.")


if __name__ == "__main__":
    main()
