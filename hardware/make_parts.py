#!/usr/bin/env python3
"""Makes the printable parts for the small round gauge. Needs only Python 3.

    python3 hardware/make_parts.py

All sizes are in millimetres. Every part is drawn the way it should be
printed: flat on the bed, without supports. Sizes marked MEASURE come from
data sheets or photos.
"""
import math
import os
import struct
from collections import Counter

# ---------------------------------------------------------------- Screen board
# 1.28" GC9A01 on a board with four corner holes and eight pins. Hole
# positions checked with fit_test.stl. In the box it is mounted upside down,
# pins at the bottom, so the picture must be turned in the firmware.
HOLE_SPACING = 30.0     # centre to centre, the same both ways, centred on the glass
GLASS = 35.6            # diameter of the glass
GLASS_HEIGHT = 1.6      # from the front of the board to the front of the glass
PICTURE = 32.4          # lit diameter
BOARD_WIDTH = 36.0
BOARD_TOP = 22.6        # from the centre of the glass to the edge with the pins
BOARD_BOTTOM = 21.0     # and to the edge with the ribbon

# ---------------------------------------------------------------- ESP32-S3 board
# Espressif ESP32-S3-DevKitC-1 layout, pins pointing down. Clones differ: MEASURE.
ESP_LENGTH = 62.7       # board, USB end to antenna end
ESP_WIDTH = 25.4
ESP_PCB = 1.6
PIN_ROWS = 22.86        # centre to centre of the two pin rows
MODULE_HEIGHT = 3.2     # from the board to the top of the metal can
USB_OVERHANG = 0.6      # how far the USB sockets stick out past the board
BUTTONS = ((-8.0, 12.0), (8.0, 12.0))  # BOOT and RST: (sideways from centre, from the USB end)
BUTTON_HEIGHT = 1.5     # top of a button above the board

# ---------------------------------------------------------------- Potentiometer
# Small breadboard potentiometer, shaft pointing up through the lid. MEASURE.
POT_BODY = (10.0, 10.0) # width and depth of the body
POT_SHAFT = 6.0         # shaft diameter
POT_FROM_FRONT = 24.0   # where it sits, from the front of the box

# ---------------------------------------------------------------- M2 heat-set inserts
INSERT_HOLE = 3.2       # for inserts about 3.5-3.6 mm across; MEASURE YOURS
INSERT_DEPTH = 5.0      # at least the insert length plus 1 mm
INSERT_WALL = 1.5       # plastic around an insert

# ---------------------------------------------------------------- Car, measured
OPENING = 42.5          # visible diameter of the gauge opening
DEPTH = 10.0            # from the rim down to the dial

# ---------------------------------------------------------------- Desk box
BOX = 62.0              # outside width and height
BOX_DEPTH = 105.0       # front to back
SHELL = 3.0             # thickness of the lid's top, sides and back, and of the base
FRONT_CORNER = 2.0      # corners seen from above
BACK_CORNER = 5.0
CHAMFER = 0.6           # on outside edges that lie on the print bed
FIT = 0.15              # play on each side where parts slide together
WINDOW = PICTURE + 0.4
POST = INSERT_HOLE + 2 * INSERT_WALL  # the screen posts, as wide as the glass allows
SCREEN_GAP = 0.2        # play between the glass and the box, so it is not squeezed
TONGUE = 1.5            # how far the front panel's edge reaches into the lid's grooves
TONGUE_FROM = 7.0       # where that edge starts, from the front
BASE_SCREWS = (22.0, BOX_DEPTH - 14.0)  # from the front; one on each side at each
BACK_OPENING = (28.0, 8.0)  # width, and how high above the centre its bottom edge is
PAD = 1.0               # under the lid, pressing on the ESP32 module
TAPE = 1.0              # foam tape between the board and its support
SUPPORT_WIDTH = 13.0    # the support under the middle of the ESP32 board
SUPPORT_WALL = 1.6
PIN_PLAY = 0.3          # around each push pin in its hole
PIN = 3.2               # diameter of a push pin
PIN_FLANGE = 6.0        # stops it falling out
PIN_TRAVEL = 1.0        # how far it can lift
PIN_ABOVE = 1.5         # how far it stands above the lid


# Derived positions, in box coordinates: x across, y up, z from the front.
INSIDE = BOX / 2 - SHELL                     # half the inside width and height
ESP_END = BOX_DEPTH - SHELL - 0.5 - USB_OVERHANG  # USB end of the ESP32 board
ESP_START = ESP_END - ESP_LENGTH
ESP_TOP = INSIDE - PAD - MODULE_HEIGHT       # top face of the board
ESP_BOTTOM = ESP_TOP - ESP_PCB


def circle(diameter, cx=0.0, cy=0.0, n=96):
    r = diameter / 2
    return [(cx + r * math.cos(2 * math.pi * i / n), cy + r * math.sin(2 * math.pi * i / n))
            for i in range(n)]


def rounded_rect(width, height, corner, cx=0.0, cy=0.0, n=8):
    out = []
    for q, (sx, sy) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
        ox, oy = cx + sx * (width / 2 - corner), cy + sy * (height / 2 - corner)
        for i in range(n + 1):
            a = math.pi / 2 * (q + i / n)
            out.append((ox + corner * math.cos(a), oy + corner * math.sin(a)))
    return out


def corners(distance):
    """Four screw positions on a square around the centre."""
    return [(sx * distance / 2, sy * distance / 2) for sx in (1, -1) for sy in (1, -1)]


def area(points):
    return sum(points[i - 1][0] * p[1] - p[0] * points[i - 1][1] for i, p in enumerate(points)) / 2


def anticlockwise(points):
    return points if area(points) > 0 else points[::-1]


def footprint(width, length, front, back, shrink=0.0, front_z=0.0):
    """Box outline seen from above: x across, then front to back.

    The front corners are rounded less than the back ones, so they stay
    inside thin walls.
    """
    h, f, r = width / 2 - shrink, front - shrink, back - shrink
    z0, z1 = front_z + shrink, front_z + length - shrink
    arc = lambda cx, cy, rad, a0: [(cx + rad * math.cos(math.radians(a0 + 90 * i / 6)),
                                    cy + rad * math.sin(math.radians(a0 + 90 * i / 6))) for i in range(7)]
    return (arc(h - f, z0 + f, f, -90) + arc(h - r, z1 - r, r, 0)
            + arc(-h + r, z1 - r, r, 90) + arc(-h + f, z0 + f, f, 180))


def _cross(o, a, b):
    return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])


def _crosses(a, b, c, d):
    """Do two segments touch, apart from sharing an end?"""
    if a in (c, d) or b in (c, d):
        return False
    s1, s2, s3, s4 = _cross(a, b, c), _cross(a, b, d), _cross(c, d, a), _cross(c, d, b)
    return s1 * s2 <= 0 and s3 * s4 <= 0


def triangulate(outer, holes):
    """Cuts a flat shape with holes into triangles, using only its own corners."""
    ring = list(outer)
    waiting = [list(reversed(h)) for h in holes]
    while waiting:  # join each hole to the outline with a cut that crosses nothing
        edges = [(r[i - 1], r[i]) for r in [ring] + waiting for i in range(len(r))]
        pairs = sorted((math.dist(p, q), i, h, j) for i, p in enumerate(ring)
                       for h, hole in enumerate(waiting) for j, q in enumerate(hole))
        for _, i, h, j in pairs:
            p, q = ring[i], waiting[h][j]
            if not any(_crosses(p, q, a, b) for a, b in edges):
                hole = waiting.pop(h)
                ring = ring[:i + 1] + hole[j:] + hole[:j + 1] + ring[i:]
                break
        else:
            raise ValueError("overlapping outlines")
    out = []
    while len(ring) > 3:  # snip off corners that contain no other point
        for i in range(len(ring)):
            a, b, c = ring[i - 1], ring[i], ring[(i + 1) % len(ring)]
            if _cross(a, b, c) <= 1e-12:
                continue
            if any(p not in (a, b, c) and _cross(a, b, p) >= 0 and _cross(b, c, p) >= 0
                   and _cross(c, a, p) >= 0 for p in ring):
                continue
            out.append((a, b, c))
            del ring[i]
            break
        else:
            raise ValueError("outline crosses itself")
    out.append(tuple(ring))
    area = lambda pts: sum(pts[i - 1][0] * p[1] - p[0] * pts[i - 1][1] for i, p in enumerate(pts)) / 2
    expected = area(outer) - sum(area(h) for h in holes)
    covered = sum(abs(_cross(*t)) / 2 for t in out)
    assert abs(covered - expected) < 1e-6 * max(1.0, expected), "outlines overlap"
    return out


class Part:
    """A solid made of layers.

    `outlines` maps a name to (parent, shape), where shape(level) gives the
    closed outline at that height, anticlockwise. Each outline encloses a cell:
    its inside without the outlines nested in it. `solid(cell, layer)` says
    which cells are plastic. Because neighbours share their outline, the skin
    is watertight by construction.
    """

    def __init__(self, name, levels, outlines, solid):
        self.name, self.levels = name, levels
        self.triangles = []
        layers = len(levels) - 1
        filled = lambda cell, j: cell is not None and 0 <= j < layers and bool(solid(cell, j))
        at = lambda points, j: [(x, y, levels[j]) for x, y in points]
        outlines = {c: (p, lambda j, s=s: anticlockwise(s(j))) for c, (p, s) in outlines.items()}

        for cell, (parent, shape) in outlines.items():
            for j in range(layers):  # the walls between a cell and its parent
                inside, outside = filled(cell, j), filled(parent, j)
                if inside == outside:
                    continue
                low, high = at(shape(j), j), at(shape(j + 1), j + 1)
                for i in range(len(low)):
                    a, b, c, d = low[i - 1], low[i], high[i], high[i - 1]
                    faces = [(a, b, c), (a, c, d)]
                    self.triangles += faces if inside else [t[::-1] for t in faces]
            for j in range(layers + 1):  # the flat faces
                below, above = filled(cell, j - 1), filled(cell, j)
                if below == above:
                    continue
                inner = [s(j) for p, s in outlines.values() if p == cell]
                for t in triangulate(shape(j), inner):
                    face = tuple(at(t, j))
                    self.triangles.append(face if below else face[::-1])

    def check(self):
        """Every edge must be shared by exactly two faces, facing outward."""
        key = lambda v: tuple(round(c, 5) for c in v)
        edges, volume = Counter(), 0.0
        for a, b, c in self.triangles:
            ka, kb, kc = key(a), key(b), key(c)
            assert len({ka, kb, kc}) == 3, f"{self.name}: flat triangle"
            edges.update([(ka, kb), (kb, kc), (kc, ka)])
            volume += (a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0])
                       + a[2] * (b[0] * c[1] - b[1] * c[0])) / 6
        bad = [e for e, n in edges.items() if n != 1 or edges[(e[1], e[0])] != 1]
        assert not bad, f"{self.name}: {len(bad)} open or doubled edges"
        assert volume > 0, f"{self.name}: inside out"
        return volume

    def size(self):
        points = [v for t in self.triangles for v in t]
        return [max(v[n] for v in points) - min(v[n] for v in points) for n in range(3)]

    def save(self, folder):
        path = os.path.join(folder, self.name + ".stl")
        with open(path, "wb") as f:
            f.write(self.name.encode().ljust(80, b" "))
            f.write(struct.pack("<I", len(self.triangles)))
            for a, b, c in self.triangles:
                u, v = [b[n] - a[n] for n in range(3)], [c[n] - a[n] for n in range(3)]
                n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
                length = math.sqrt(sum(x * x for x in n)) or 1.0
                f.write(struct.pack("<12fH", *(x / length for x in n), *a, *b, *c, 0))
        return path


def check_fits():
    """Stops with a message if a changed size no longer works."""
    reach = math.hypot(HOLE_SPACING, HOLE_SPACING) / 2  # from the centre to a screen screw
    insert_bottom = DEPTH + GLASS_HEIGHT + SCREEN_GAP - INSERT_DEPTH
    funnel = OPENING / 2 + (WINDOW - OPENING) / 2 * min(insert_bottom / DEPTH, 1)
    assert insert_bottom > CHAMFER, "the screen inserts reach the front"
    assert reach - POST / 2 >= GLASS / 2 + 0.25, "the screw posts touch the glass"
    assert reach - INSERT_HOLE / 2 - funnel >= 1.2, "the screen inserts break into the funnel"
    assert WINDOW < GLASS - 1, "the glass has nothing to rest on"
    assert max(BOARD_TOP, BOARD_BOTTOM) + 1 < INSIDE and BOARD_WIDTH / 2 + 1 < INSIDE, "the screen board does not fit"
    assert TONGUE_FROM < DEPTH - 2 and TONGUE < SHELL - 1, "the front panel grooves are too deep"

    boss = INSIDE - 1.0 - POST / 2  # inner face of the insert posts in the lid
    assert BOX / 2 - (INSIDE - 1.0) - INSERT_HOLE / 2 >= 2.0, "the lid inserts are too close to the outside"
    pins_out = PIN_ROWS / 2 + 1.3   # outside of the jumper wire plugs
    assert pins_out + 1 < boss and ESP_WIDTH / 2 + 1 < boss, "the ESP32 board hits the insert posts"
    assert SUPPORT_WIDTH / 2 + 1 < PIN_ROWS / 2 - 1.3, "the support hits the jumper wire plugs"
    pot_back = POT_FROM_FRONT + POT_BODY[1] / 2 + 0.15 + SUPPORT_WALL
    assert pot_back + 5 < ESP_START, "the potentiometer hits the ESP32 board"
    assert POT_FROM_FRONT - POT_BODY[1] / 2 - SUPPORT_WALL > DEPTH + GLASS_HEIGHT + 3, "the potentiometer hits the screen"
    assert min(BASE_SCREWS) - POST / 2 > DEPTH + 2, "an insert post blocks the front panel"
    assert ESP_START > 0 and BACK_OPENING[0] / 2 + 2 < INSIDE, "the ESP32 board does not fit"
    for x, from_end in BUTTONS:
        assert abs(x) + PIN_FLANGE / 2 < INSIDE - 2 and ESP_END - from_end > ESP_START + 30, "a push pin is off the board"


def add_screw_posts(outlines, parent, spread=lambda level: 1.0):
    for n, (x, y) in enumerate(corners(HOLE_SPACING)):
        # Below the surface the outlines are invisible; `spread` moves them out
        # of the way of the funnel where it is wide.
        outlines[f"post{n}"] = (parent, lambda j, x=x, y=y: circle(POST, x * spread(j), y * spread(j), 40))
        outlines[f"insert{n}"] = (f"post{n}", lambda j, x=x, y=y: circle(INSERT_HOLE, x * spread(j), y * spread(j), 40))


def kind(cell):
    return cell.rstrip("0123456789")


def fit_test():
    """A small plate to check the inserts, the glass and the window."""
    plate = 4.0
    top = plate + GLASS_HEIGHT + SCREEN_GAP
    outlines = {
        "plate": (None, lambda j: rounded_rect(42, 50, 4, 0, (BOARD_TOP - BOARD_BOTTOM) / 2)),
        "window": ("plate", lambda j: circle(WINDOW)),
    }
    add_screw_posts(outlines, "plate")
    levels = [0.0, top - INSERT_DEPTH, plate, top]
    solid = {"plate": plate, "window": 0.0, "post": top, "insert": top - INSERT_DEPTH}
    return Part("fit_test", levels, outlines, lambda cell, j: levels[j] < solid[kind(cell)])


def box_front():
    """The gauge face. Its edge slides into grooves in the lid; the screen screws on behind."""
    top = DEPTH + GLASS_HEIGHT + SCREEN_GAP
    levels = [0.0, CHAMFER, top - INSERT_DEPTH, TONGUE_FROM, DEPTH, top]
    assert levels == sorted(set(levels)), "the depths overlap"
    face = INSIDE - FIT
    edge = INSIDE + TONGUE - FIT

    def panel(j):
        cut = CHAMFER if j == 0 else 0.0
        return rounded_rect(2 * (face - cut), 2 * face - FIT - 2 * cut, 0.6, 0, -FIT / 2)

    def funnel(j):
        return circle(OPENING + (WINDOW - OPENING) * min(levels[j] / DEPTH, 1.0))

    outlines = {
        "edge": (None, lambda j: rounded_rect(2 * edge, INSIDE + edge, 0.6, 0, (edge - INSIDE) / 2)),
        "panel": ("edge", panel),
        "window": ("panel", funnel),
    }
    add_screw_posts(outlines, "panel", lambda j: 1.3 if j == 0 else 1.0)

    def solid(cell, j):
        z = levels[j]
        return {"edge": TONGUE_FROM <= z < DEPTH, "panel": z < DEPTH, "window": False,
                "post": z < top, "insert": z < top - INSERT_DEPTH}[kind(cell)]

    return Part("box_front", levels, outlines, solid)


def _wall_outline(side, back_from=None):
    """Inside face of one side wall, front to back, with the groove and insert posts.

    side is -1 or 1. Returns points along x = side * INSIDE, then along the back
    wall to x = back_from (or to the middle).
    """
    pts = [(side * INSIDE, 0.0), (side * INSIDE, TONGUE_FROM - FIT), (side * (INSIDE + TONGUE), TONGUE_FROM - FIT),
           (side * (INSIDE + TONGUE), DEPTH + FIT), (side * INSIDE, DEPTH + FIT)]
    r = POST / 2
    start = math.degrees(math.acos(1.0 / r))  # where the post meets the wall
    for z in BASE_SCREWS:
        for i in range(21):  # round post around the insert, bulging into the box
            a = math.radians(-start - (360 - 2 * start) * i / 20)
            pts.append((side * (INSIDE - 1.0 + r * math.cos(a)), z + r * math.sin(a)))
    pts.append((side * INSIDE, BOX_DEPTH - SHELL))
    pts.append((side * (back_from if back_from is not None else 0.0), BOX_DEPTH - SHELL))
    return pts


def box_lid():
    """Top, sides and back in one piece, printed upside down.

    Drawn in print coordinates: x across, y from the front, z down from the top
    of the box. The front is open for the panel and the bottom for the base.
    """
    height = BOX - SHELL  # from the top of the lid to its open edge
    opening_low = BOX / 2 - BACK_OPENING[1]  # print height of the bottom of the back opening
    outside = lambda shrink=0.0: footprint(BOX, BOX_DEPTH, FRONT_CORNER, BACK_CORNER, shrink)

    # The top, with holes for the knob and the push pins, and the panel groove.
    top = {
        "top": (None, lambda j: outside(CHAMFER if j == 0 else 0.0)),
        "groove": ("top", lambda j: rounded_rect(2 * (INSIDE + TONGUE), DEPTH - TONGUE_FROM + 2 * FIT, 0.3,
                                                 0, (TONGUE_FROM + DEPTH) / 2)),
        "knob": ("top", lambda j: circle(POT_SHAFT + 0.6, 0, POT_FROM_FRONT, 48)),
    }
    for n, (x, from_end) in enumerate(BUTTONS):
        top[f"pin{n}"] = ("top", lambda j, x=x, z=ESP_END - from_end: circle(PIN + 2 * PIN_PLAY, x, z, 40))
    top_levels = [0.0, CHAMFER, SHELL - TONGUE, SHELL]
    top_part = Part("lid_top", top_levels, top, lambda cell, j: {
        "top": True, "groove": top_levels[j] < SHELL - TONGUE}.get(kind(cell), False))

    # The walls: one U below the back opening, two separate sides beside it.
    h, f, r = BOX / 2, FRONT_CORNER, BACK_CORNER
    arc = lambda cx, cy, rad, a0, a1: [(cx + rad * math.cos(math.radians(a0 + (a1 - a0) * i / 6)),
                                        cy + rad * math.sin(math.radians(a0 + (a1 - a0) * i / 6))) for i in range(7)]
    right_inside = _wall_outline(1)[:-1]   # front to back along the right wall, ending at its back corner
    left_inside = _wall_outline(-1)[:-1]   # front to back along the left wall
    outer_right = arc(h - f, f, f, -90, 0) + arc(h - r, BOX_DEPTH - r, r, 0, 90)
    outer_left = arc(-h + r, BOX_DEPTH - r, r, 90, 180) + arc(-h + f, f, f, 180, 270)
    gap = BACK_OPENING[0] / 2

    u = outer_right + outer_left + left_inside + right_inside[::-1]
    left_j = [(-gap, BOX_DEPTH)] + outer_left + left_inside + [(-gap, BOX_DEPTH - SHELL)]
    right_j = [(gap, BOX_DEPTH - SHELL)] + right_inside[::-1] + outer_right + [(gap, BOX_DEPTH)]

    def wall_part(name, shapes, z0, z1, inserts):
        outlines = {f"wall{n}": (None, lambda j, s=s: s) for n, s in enumerate(shapes)}
        levels = [z0, z1]
        if inserts:
            levels = [z0, z1 - INSERT_DEPTH, z1]
            for n, (x, z) in enumerate((sx * (INSIDE - 1.0), z) for z in BASE_SCREWS for sx in (-1, 1)):
                outlines[f"insert{n}"] = (f"wall{0}", lambda j, x=x, z=z: circle(INSERT_HOLE, x, z, 40))
        return Part(name, levels, outlines, lambda cell, j: kind(cell) == "wall" or levels[j] < z1 - INSERT_DEPTH)

    upper = wall_part("lid_walls_upper", [left_j, right_j], SHELL - 0.01, opening_low + 0.01, False)
    lower = wall_part("lid_walls_lower", [u], opening_low, height, True)

    # Pad that presses on the ESP32 module, and the pocket for the potentiometer.
    pocket_inside = (POT_BODY[0] + 2 * FIT, POT_BODY[1] + 2 * FIT)
    extras = {
        "pad": (None, lambda j: rounded_rect(14, 15, 1, 0, ESP_START + 10.5)),
        "pocket": (None, lambda j: rounded_rect(pocket_inside[0] + 2 * SUPPORT_WALL, pocket_inside[1] + 2 * SUPPORT_WALL,
                                                1.5, 0, POT_FROM_FRONT)),
        "hollow": ("pocket", lambda j: rounded_rect(*pocket_inside, 0.5, 0, POT_FROM_FRONT)),
    }
    pocket_depth = 5.0
    extra_levels = [SHELL - 0.01, SHELL + PAD, SHELL + pocket_depth]
    extra = Part("lid_inside", extra_levels, extras, lambda cell, j: cell == "pocket" or (cell == "pad" and j == 0))
    return Compound("box_lid", [top_part, upper, lower, extra])


def box_base():
    """The bottom, with the support for the ESP32 board. Screws into the lid."""
    support_top = ESP_BOTTOM - TAPE + BOX / 2  # print height
    outlines = {
        "plate": (None, lambda j: footprint(BOX, BOX_DEPTH, FRONT_CORNER, BACK_CORNER, CHAMFER if j == 0 else 0.0)),
    }
    for n, (x, z) in enumerate((sx * (INSIDE - 1.0), z) for z in BASE_SCREWS for sx in (-1, 1)):
        outlines[f"head{n}"] = ("plate", lambda j, x=x, z=z: circle(4.4, x, z, 40))
        outlines[f"screw{n}"] = (f"head{n}", lambda j, x=x, z=z: circle(2.4, x, z, 40))
    plate_levels = [0.0, CHAMFER, 1.6, SHELL]
    plate = Part("base_plate", plate_levels, outlines, lambda cell, j: {
        "plate": True, "head": plate_levels[j] >= 1.6, "screw": False}[kind(cell)])
    length = ESP_END - ESP_START - 7.0
    middle = ESP_START + 4.0 + length / 2
    support = Part("base_support", [SHELL - 0.01, support_top], {
        "support": (None, lambda j: rounded_rect(SUPPORT_WIDTH, length, 1.0, 0, middle)),
        "hollow": ("support", lambda j: rounded_rect(SUPPORT_WIDTH - 2 * SUPPORT_WALL, length - 2 * SUPPORT_WALL, 0.5, 0, middle)),
    }, lambda cell, j: cell == "support")
    return Compound("box_base", [plate, support])


def push_pins():
    """Two pins that sit on BOOT and RST and stick out through the lid."""
    button_top = ESP_TOP + BUTTON_HEIGHT
    flange = INSIDE - PIN_TRAVEL - (button_top + 0.1)
    length = BOX / 2 + PIN_ABOVE - (button_top + 0.1)
    outlines = {}
    for n, x in enumerate((-5.0, 5.0)):
        outlines[f"flange{n}"] = (None, lambda j, x=x: circle(PIN_FLANGE, x, 0, 40))
        outlines[f"pin{n}"] = (f"flange{n}", lambda j, x=x: circle(PIN, x, 0, 40))
    return Part("box_push_pins", [0.0, flange, length], outlines,
                lambda cell, j: kind(cell) == "pin" or j == 0)


class Compound:
    """Several solids printed as one part; the slicer joins where they overlap."""

    def __init__(self, name, parts):
        self.name, self.parts = name, parts
        self.triangles = [t for p in parts for t in p.triangles]

    def check(self):
        return sum(p.check() for p in self.parts)

    size, save = Part.size, Part.save


PARTS = (fit_test, box_front, box_lid, box_base, push_pins)

if __name__ == "__main__":
    check_fits()
    here = os.path.dirname(os.path.abspath(__file__))
    for make in PARTS:
        part = make()
        volume = part.check()
        print(f"{os.path.relpath(part.save(here))}: "
              + " x ".join(f"{s:.1f}" for s in part.size())
              + f" mm, {volume / 1000:.1f} cm3, {len(part.triangles)} triangles, watertight")
