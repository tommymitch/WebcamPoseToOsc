#!/usr/bin/env python3
"""Draws the numbered face landmark diagrams in docs/images as SVG files.

    python3 scripts/draw_face_landmarks.py canonical_face_model.obj docs/images

The layout is the flattened face mesh from Google's MediaPipe, Apache 2.0:
https://github.com/google-ai-edge/mediapipe/blob/master/mediapipe/modules/face_geometry/data/canonical_face_model.obj
"""

import math
import sys
from pathlib import Path

# Close-ups: name -> (title, left, top, right, bottom) in the layout, which runs from 0 to 1.
# As in the unmirrored camera image, the person's right side is on the left.
CLOSE_UPS = {
    "right-eye": ("Right eye", 0.247, 0.300, 0.452, 0.440),
    "left-eye": ("Left eye", 0.548, 0.300, 0.753, 0.440),
    "nose": ("Nose", 0.377, 0.488, 0.623, 0.612),
    "lips": ("Lips", 0.345, 0.640, 0.655, 0.755),
}

# The mesh has no irises. Each has a centre, then points to its right, top, left and bottom.
IRISES = {468: (159, 145), 473: (386, 374)}  # centre -> landmarks above and below it
IRIS_RADIUS = 0.017

# Drawn open, because closed lips would lie on top of each other.
INNER_LOWER_LIP = {95, 88, 178, 87, 14, 317, 402, 318, 324}
MOUTH_CORNER, MOUTH_CENTRE, MOUTH_OPENING = 78, 13, 0.035

EYES = [[33, 7, 163, 144, 145, 153, 154, 155, 133, 173, 157, 158, 159, 160, 161, 246],
        [263, 249, 390, 373, 374, 380, 381, 382, 362, 398, 384, 385, 386, 387, 388, 466]]
LIPS = [[61, 146, 91, 181, 84, 17, 314, 405, 321, 375, 291, 409, 270, 269, 267, 0, 37, 39, 40, 185],
        [78, 95, 88, 178, 87, 14, 317, 402, 318, 324, 308, 415, 310, 311, 312, 13, 82, 81, 80, 191]]

BROWS = [[70, 63, 105, 66, 107, 55, 65, 52, 53, 46], [300, 293, 334, 296, 336, 285, 295, 282, 283, 276]]
NOSE = [[129, 64, 98, 97, 2, 326, 327, 294, 358]]

# The flattened mesh is wider than a face, so the overview narrows it, and puts a plain head
# behind it: neck, ears, then head.
NARROWING = 0.8
HEAD = ["M.30 .86V1.2H.70V.86Z",
        "M.115 .44C.05 .38 .03 .46 .045 .53C.055 .60 .08 .66 .125 .64Z",
        "M.885 .44C.95 .38 .97 .46 .955 .53C.945 .60 .92 .66 .875 .64Z",
        "M.5 -.06C.22 -.06 .085 .13 .085 .42C.085 .72 .26 .985 .5 .985C.74 .985 .915 .72 .915 .42C.915 .13 .78 -.06 .5 -.06Z"]


def narrow(x):
    return 0.5 + (x - 0.5) * NARROWING


def load_mesh(path):
    """Landmark positions in the flattened layout, and the edges between them."""
    texture, points, edges = [], {}, set()
    for line in path.read_text().splitlines():
        kind, *values = line.split() or [""]
        if kind == "vt":
            texture.append((float(values[0]), 1 - float(values[1])))
        elif kind == "f":
            corners = [tuple(int(n) - 1 for n in value.split("/")[:2]) for value in values]
            for landmark, position in corners:
                points[landmark] = texture[position]
            for (a, _), (b, _) in zip(corners, corners[1:] + corners[:1]):
                edges.add((min(a, b), max(a, b)))
    return points, edges


def add_irises(points, edges):
    for centre, (above, below) in IRISES.items():
        x = (points[above][0] + points[below][0]) / 2
        y = (points[above][1] + points[below][1]) / 2
        r = IRIS_RADIUS
        offsets = [(0, 0), (r, 0), (0, -r), (-r, 0), (0, r)]
        points.update({centre + i: (x + dx, y + dy) for i, (dx, dy) in enumerate(offsets)})


def open_mouth(points):
    centre = points[MOUTH_CENTRE][0]
    half_width = abs(points[MOUTH_CORNER][0] - centre)
    opened = {}
    for i, (x, y) in points.items():
        is_below = i in INNER_LOWER_LIP or y > max(points[j][1] for j in INNER_LOWER_LIP) + 0.002
        amount = max(0.0, 1 - ((x - centre) / (half_width * 1.02)) ** 2) if is_below else 0.0
        opened[i] = (x, y + MOUTH_OPENING * amount)
    return opened


def place_labels(positions, font, bounds):
    """Puts each number where it covers as few points and other numbers as possible."""
    height, placed, clashes = font * 0.8, {}, 0
    crowding = lambda i: -sum(math.dist(positions[i], p) < font * 2.5 for p in positions.values())
    for i in sorted(positions, key=crowding):
        x, y = positions[i]
        width, best = len(str(i)) * font * 0.58, None
        for reach in (1.0, 1.5, 2.1):
            for step in range(16):
                angle = -math.pi / 4 + step * math.pi / 8
                cx = x + math.cos(angle) * (width / 2 + font * 0.38 * reach)
                cy = y + math.sin(angle) * (height / 2 + font * 0.38 * reach)
                box = (cx - width / 2, cy - height / 2, cx + width / 2, cy + height / 2)
                cost = sum(max(0, min(box[2], b[2]) - max(box[0], b[0]) + 1) * max(0, min(box[3], b[3]) - max(box[1], b[1]) + 1)
                           for b, *_ in placed.values() if box[0] < b[2] and b[0] < box[2] and box[1] < b[3] and b[1] < box[3])
                cost += sum(font * 4 for px, py in positions.values() if box[0] - 2 < px < box[2] + 2 and box[1] - 2 < py < box[3] + 2)
                cost += 1e6 * (box[0] < bounds[0] or box[1] < bounds[1] or box[2] > bounds[2] or box[3] > bounds[3])
                cost += reach * 0.5 + step * 0.01
                if best is None or cost < best[0]:
                    best = (cost, box, cx, cy, reach)
        placed[i] = best[1:]
        clashes += best[0] > font
    return placed, clashes


def draw(points, edges, title, area, width, font, hidden=(), boxes=(), backdrop=()):
    left, top, right, bottom = area
    scale, header = width / (right - left), 56
    height = (bottom - top) * scale + header
    place = lambda p: ((p[0] - left) * scale, (p[1] - top) * scale + header)
    at = {i: place(p) for i, p in points.items()}
    inside = {i: p for i, p in at.items() if 0 <= p[0] <= width and header <= p[1] <= height and i not in hidden}
    line = lambda ids: " ".join(f"{at[i][0]:.1f},{at[i][1]:.1f}" for i in ids)

    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width:.0f} {height:.0f}" font-family="Helvetica, Arial, sans-serif">',
           f"<title>{title}</title>",
           f'<rect width="{width:.0f}" height="{height:.0f}" fill="#fff"/>',
           f'<clipPath id="area"><rect y="{header}" width="{width:.0f}" height="{height - header:.0f}"/></clipPath>',
           '<g clip-path="url(#area)" fill="none">',
           f'<g transform="translate({-left * scale:.1f} {header - top * scale:.1f}) scale({scale:.1f})" fill="#f4f5f7" stroke="#aab1ba" stroke-width="{3 / scale:.5f}">']
    out += [f'<path d="{path}"/>' for path in backdrop]
    out.append('</g><g stroke="#d5d9de" stroke-width="1.2">')
    out += [f'<path d="M{at[a][0]:.1f} {at[a][1]:.1f}L{at[b][0]:.1f} {at[b][1]:.1f}"/>' for a, b in sorted(edges)]
    out.append('</g><g stroke="#3b82c4" stroke-width="2.5">')
    out += [f'<polygon points="{line(ids)}"/>' for ids in EYES + LIPS + BROWS]
    out += [f'<polyline points="{line(ids)}"/>' for ids in NOSE]
    out += [f'<polygon points="{line(range(centre + 1, centre + 5))}" stroke="#2e9e5b"/>' for centre in IRISES]
    out.append("</g></g>")

    for name, x1, y1, x2, y2 in boxes:
        (x1, y1), (x2, y2) = place((x1, y1)), place((x2, y2))
        out.append(f'<rect x="{x1:.1f}" y="{y1:.1f}" width="{x2 - x1:.1f}" height="{y2 - y1:.1f}" rx="8" fill="#fff" fill-opacity="0.3" stroke="#8a929c" stroke-width="2" stroke-dasharray="8 6"/>')
        out.append(f'<text x="{(x1 + x2) / 2:.1f}" y="{y1 + font * 1.5:.1f}" font-size="{font * 1.15:.0f}" font-weight="bold" text-anchor="middle" fill="#4a525c">{name}</text>')

    labels, clashes = place_labels(inside, font, (0, header, width, height))
    for i, (_, cx, cy, reach) in labels.items():
        if reach > 1:
            out.append(f'<path d="M{at[i][0]:.1f} {at[i][1]:.1f}L{cx:.1f} {cy:.1f}" stroke="#e39a9a" stroke-width="1"/>')
    out.append('<g fill="#d62728">')
    out += [f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{font * 0.2:.1f}"/>' for x, y in inside.values()]
    out.append(f'</g><g font-size="{font}" text-anchor="middle" fill="#111" stroke="#fff" stroke-width="3" paint-order="stroke">')
    out += [f'<text x="{cx:.1f}" y="{cy + font * 0.35:.1f}">{i}</text>' for i, (_, cx, cy, _) in labels.items()]
    out.append(f'</g><text x="16" y="37" font-size="26" font-weight="bold" fill="#111">{title}</text></svg>')
    print(f"{title}: {len(inside)} landmarks, {clashes} crowded labels")
    return "\n".join(out) + "\n", set(inside)


def main():
    mesh, folder = Path(sys.argv[1]), Path(sys.argv[2])
    points, edges = load_mesh(mesh)
    assert sorted(points) == list(range(468))
    add_irises(points, edges)

    shown = set()
    for name, (title, *area) in CLOSE_UPS.items():
        is_lips = name == "lips"
        if is_lips:
            area[3] += MOUTH_OPENING
        svg, inside = draw(open_mouth(points) if is_lips else points, edges, title, area, 1200, 18)
        (folder / f"face-{name}.svg").write_text(svg)
        shown |= inside

    boxes = [(title, *area) for title, *area in CLOSE_UPS.values()]
    hidden = {i for i, (x, y) in points.items() if any(l <= x <= r and t <= y <= b for _, l, t, r, b in boxes)}
    points = {i: (narrow(x), y) for i, (x, y) in points.items()}
    boxes = [(title, narrow(l), t, narrow(r), b) for title, l, t, r, b in boxes]
    svg, inside = draw(points, edges, "Face", (0.02, -0.08, 0.98, 1.08), 1200, 17, hidden, boxes, HEAD)
    (folder / "face-overview.svg").write_text(svg)
    missing = set(points) - shown - inside
    if missing:
        sys.exit(f"Not shown in any diagram: {sorted(missing)}")
    print("Every landmark from 0 to 477 is shown")


if __name__ == "__main__":
    main()
