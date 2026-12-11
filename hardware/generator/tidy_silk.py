#!/usr/bin/env python3
"""Moves every label on the HRT board to a spot where it can be read.

Works on the board file itself (hardware/kicad/HRT.kicad_pcb), not on the
generator, so hand edits survive. A label that is already clear stays exactly
where it is; any other goes to the free spot nearest its part: clear of pads, vias, part outlines, the board edge and the labels already
placed, closer to its own part than to any other. The fab copies of the
references and anode marks are hidden (the silkscreen has them), and the jacks'
values are hidden (the board text MIDI IN / MIDI OUT names them), and so are
the diodes' (one note, D1-4 BAT85, stands for all four).

Run: python3 tidy_silk.py [board]   then check with kicad-cli pcb drc.
"""
import math
import sys

import pcbnew
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import unary_union

BOARD = sys.argv[1] if len(sys.argv) > 1 else '../kicad/HRT.kicad_pcb'
TEXT_GAP = 0.25     # between labels
PAD_GAP = 0.3       # between a label and a pad, via or hole
LINE_GAP = 0.15     # between a label and an outline
EDGE_GAP = 0.4
STEP = 0.25
REACH = 9.0         # farthest a label may go from its part, mm
SILK = {'F.Silkscreen', 'B.Silkscreen'}

b = pcbnew.LoadBoard(BOARD)
mm = pcbnew.ToMM
iu = pcbnew.FromMM


def rect(item):
    r = item.GetBoundingBox()
    return box(mm(r.GetLeft()), mm(r.GetTop()), mm(r.GetRight()), mm(r.GetBottom()))


def shape_geom(s):
    t = s.GetShape()
    p = lambda v: (mm(v.x), mm(v.y))
    if t == pcbnew.SHAPE_T_SEGMENT:
        return LineString([p(s.GetStart()), p(s.GetEnd())])
    if t == pcbnew.SHAPE_T_RECTANGLE:
        return rect(s).exterior
    if t == pcbnew.SHAPE_T_CIRCLE:
        return Point(p(s.GetCenter())).buffer(mm(s.GetRadius())).exterior
    if t == pcbnew.SHAPE_T_ARC:
        c = p(s.GetCenter()); r = mm(s.GetRadius())
        a0 = math.atan2(p(s.GetStart())[1] - c[1], p(s.GetStart())[0] - c[0])
        a1 = math.atan2(p(s.GetEnd())[1] - c[1], p(s.GetEnd())[0] - c[0])
        am = math.atan2(p(s.GetArcMid())[1] - c[1], p(s.GetArcMid())[0] - c[0])
        # walk from a0 to a1 through am
        sweep = (a1 - a0) % (2 * math.pi)
        if (am - a0) % (2 * math.pi) > sweep:
            sweep -= 2 * math.pi
        pts = [(c[0] + r * math.cos(a0 + sweep * i / 16), c[1] + r * math.sin(a0 + sweep * i / 16)) for i in range(17)]
        return LineString(pts)
    if t == pcbnew.SHAPE_T_POLY:
        ps = s.GetPolyShape()
        pts = [p(ps.CVertex(i)) for i in range(ps.TotalVertices())]
        return Polygon(pts).exterior if len(pts) > 2 else None
    return None


# --- tidy the label set -------------------------------------------------------
# The duplicates are cut out of the saved file at the end: removing items from a
# footprint crashes the Python API, and KiCad 10 does not save hidden user text.
drop = []
for fp in b.GetFootprints():
    for g in [x for x in fp.GraphicalItems()]:
        if isinstance(g, pcbnew.PCB_TEXT) and g.GetLayerName() == 'F.Fab' and g.GetText() in ('${REFERENCE}', 'A'):
            drop.append(g)
    if fp.GetReference() in ('J1', 'J2', 'D1', 'D2', 'D3', 'D4'):
        fp.Value().SetVisible(False)

# The four bridge diodes share one value note instead of four BAT85 labels
BRIDGE_NOTE = 'D1-4 BAT85'
if not any(isinstance(d, pcbnew.PCB_TEXT) and d.GetText() == BRIDGE_NOTE for d in b.GetDrawings()):
    note = pcbnew.PCB_TEXT(b)
    note.SetText(BRIDGE_NOTE)
    note.SetLayer(pcbnew.F_Fab)
    note.SetTextSize(pcbnew.VECTOR2I(iu(0.8), iu(0.8)))
    note.SetTextThickness(iu(0.12))
    note.SetPosition(pcbnew.VECTOR2I(0, 0))     # off the board: placed below
    b.Add(note)

# --- what labels must keep clear of --------------------------------------------
bb = b.GetBoardEdgesBoundingBox()
inside = box(mm(bb.GetLeft()) + EDGE_GAP, mm(bb.GetTop()) + EDGE_GAP,
             mm(bb.GetRight()) - EDGE_GAP, mm(bb.GetBottom()) - EDGE_GAP)

pad_areas = []      # (geometry, footprint reference)
for fp in b.GetFootprints():
    for pad in fp.Pads():
        c = pad.GetPosition()
        r = max(rect(pad).bounds[2] - rect(pad).bounds[0], mm(pad.GetDrillSize().x)) / 2
        if pad.GetShape(pcbnew.B_Cu) == pcbnew.PAD_SHAPE_CIRCLE:
            g = Point(mm(c.x), mm(c.y)).buffer(r)
        else:
            g = rect(pad)
        pad_areas.append((g, fp.GetReference(), pad))
for t in b.GetTracks():
    if isinstance(t, pcbnew.PCB_VIA):
        c = t.GetPosition()
        pad_areas.append((Point(mm(c.x), mm(c.y)).buffer(mm(t.GetWidth(pcbnew.F_Cu)) / 2), None, None))
pads_union = unary_union([g for g, _, _ in pad_areas]).buffer(PAD_GAP)

lines = []
for fp in b.GetFootprints():
    for g in fp.GraphicalItems():
        if isinstance(g, pcbnew.PCB_SHAPE) and g.GetLayerName() in ('F.Silkscreen', 'F.Fab'):
            geo = shape_geom(g)
            if geo is not None:
                lines.append(geo)
lines_union = unary_union(lines).buffer(LINE_GAP)

# Each part's body (the box round its outlines): a moved label may not land
# inside another part's, where it would read as that part's
bodies = {}
for fp in b.GetFootprints():
    shapes = [shape_geom(g) for g in fp.GraphicalItems()
              if isinstance(g, pcbnew.PCB_SHAPE) and g.GetLayerName() in ('F.Silkscreen', 'F.Fab')]
    shapes = [g for g in shapes if g is not None]
    if shapes:
        bodies[fp.GetReference()] = box(*unary_union(shapes).bounds)


def side(t):
    return 'B' if t.GetLayerName().startswith('B.') else 'F'


placed = {'F': [], 'B': []}


def fits(geo, s):
    if not inside.contains(geo) or geo.intersects(pads_union):
        return False
    if s == 'F' and geo.intersects(lines_union):
        return False
    return not any(geo.intersects(o) for o in placed[s])


def nearest_owner(geo):
    best = min(pad_areas, key=lambda a: a[0].distance(geo))
    return best[1], best[0].distance(geo)


def place(t, owner, anchor, reach=REACH, angles=(0, 90), me=None):
    """Put text t at the free spot nearest anchor (a shapely geometry)."""
    s = side(t)
    others = [g for ref, g in bodies.items() if ref != me] if s == 'F' else []
    start = t.GetPosition()
    best = None
    ax, ay = anchor.centroid.x, anchor.centroid.y
    n = int(reach / STEP)
    for ang in angles:
        t.SetTextAngleDegrees(ang)
        for i in range(-n, n + 1):
            for j in range(-n, n + 1):
                x, y = ax + i * STEP, ay + j * STEP
                t.SetPosition(pcbnew.VECTOR2I(iu(x), iu(y)))
                geo = rect(t)
                d = geo.distance(anchor)
                if d > reach:
                    continue
                cost = d + (0.6 if ang else 0)
                if best and cost >= best[0]:
                    continue
                if not fits(geo, s) or any(geo.intersects(o) for o in others):
                    continue
                if owner is not None:
                    who, dist = nearest_owner(geo)
                    if who != owner and dist < d - 0.2:
                        continue
                best = (cost, x, y, ang, geo)
    if best is None:
        t.SetPosition(start)
        return False
    _, x, y, ang, geo = best
    t.SetTextAngleDegrees(ang)
    t.SetPosition(pcbnew.VECTOR2I(iu(x), iu(y)))
    placed[s].append(geo.buffer(TEXT_GAP))
    return True


def pads_of(fp, names=None):
    return unary_union([g for g, ref, pad in pad_areas if ref == fp.GetReference() and (names is None or pad.GetNumber() in names)])


fps = {fp.GetReference(): fp for fp in b.GetFootprints()}
board_text = {d.GetText(): d for d in b.GetDrawings() if isinstance(d, pcbnew.PCB_TEXT)}
u1_text = {x.GetText(): x for x in fps['U1'].GraphicalItems() if isinstance(x, pcbnew.PCB_TEXT)}
failed = []

# Never moved: the dev board's pin and antenna markers, the antenna note, the logo text
for t in [u1_text['3V3'], u1_text['GND'], u1_text['ANTENNA'], board_text['ANTENNA: NO COPPER'], board_text['HRT']]:
    placed[side(t)].append(rect(t).buffer(TEXT_GAP))

# Every other label: (text, owner, anchor, reach, angles, smaller), in the order
# they get a spot: markers that only mean something next to their pin, then
# references (crowded parts first), jack names, and values.
order = ['D1', 'D2', 'D3', 'D4', 'R1', 'U2', 'C1', 'R2', 'R3', 'R4', 'SW1', 'J3', 'J1', 'J2', 'U1']
jobs = [(u1_text['USB'], None, rect(u1_text['USB']), REACH, (0,), False)]
for ref in ('D1', 'D2', 'D3', 'D4'):
    for t in fps[ref].GraphicalItems():
        if isinstance(t, pcbnew.PCB_TEXT) and t.GetText() == 'A' and t.GetLayerName() == 'F.Silkscreen':
            jobs.append((t, ref, pads_of(fps[ref], {'2'}), 3.0, (0,), False))
for ref in ('J1', 'J2'):
    for t in fps[ref].GraphicalItems():
        if isinstance(t, pcbnew.PCB_TEXT) and t.GetText() in ('T', 'R'):
            jobs.append((t, ref, pads_of(fps[ref], {t.GetText()}), 2.5, (0,), False))
# R1 is boxed in by D1, D2 and U2: its value comes straight after its reference,
# before the other references take the only free spots near it
EARLY_VALUES = {'R1'}
for ref in order:
    jobs.append((fps[ref].Reference(), ref, pads_of(fps[ref]), REACH, (0, 90), False))
    if ref in EARLY_VALUES:
        jobs.append((fps[ref].Value(), ref, pads_of(fps[ref]), REACH, (0, 90), True))
for name, ref in (('MIDI IN', 'J1'), ('MIDI OUT', 'J2')):
    jobs.append((board_text[name], ref, pads_of(fps[ref]), REACH, (0, 90), False))
if 'HRT v1' in board_text:
    t = board_text['HRT v1']
    jobs.append((t, None, rect(t), REACH, (0,), False))
jobs.append((board_text[BRIDGE_NOTE], None, unary_union([pads_of(fps[r]) for r in ('D1', 'D2', 'D3', 'D4')]),
             REACH, (0, 90), False))
for ref in [r for r in order if r not in EARLY_VALUES] + ['H1', 'H2', 'H3']:
    if fps[ref].Value().IsVisible():
        jobs.append((fps[ref].Value(), ref, pads_of(fps[ref]), REACH, (0, 90), True))

# Pass 1: a label already in a clear spot stays exactly as it is
moving, kept = [], []
for job in jobs:
    t = job[0]
    if fits(rect(t), side(t)):
        g = rect(t).buffer(TEXT_GAP)
        placed[side(t)].append(g)
        kept.append((job, g))
    else:
        moving.append(job)


def move(job):
    t, owner, anchor, reach, angles, smaller = job
    me = owner or ('U1' if t.GetText() == 'USB' else None)
    if smaller:
        t.SetTextSize(pcbnew.VECTOR2I(iu(0.8), iu(0.8)))
        t.SetTextThickness(iu(0.12))
    return place(t, owner, anchor, reach, angles, me) or (smaller and place(t, None, anchor, reach, angles, me))


# Pass 2: the rest go to the free spot nearest their part. Values shrink to
# 0.8 mm first, and where a part is boxed in its value may sit nearer a neighbor.
# A reference or marker with no free spot left may move values that were
# staying put out of its way; they then find new spots of their own.
while moving:
    job = moving.pop(0)
    if move(job):
        continue
    nearby = [(j, g) for j, g in kept if j[5] and g.distance(job[2]) < job[3]] if not job[5] else []
    for j, g in nearby:
        placed[side(j[0])].remove(g)
        kept.remove((j, g))
    if nearby and move(job):
        moving[:0] = [j for j, _ in nearby]
        continue
    for j, g in nearby:          # no help: put them back
        placed[side(j[0])].append(g)
        kept.append((j, g))
    failed.append(job[0].GetText())
print('left where they were:', ', '.join(j[0].GetText() for j, _ in kept))

b.Save(BOARD)


def cut_fab_duplicates(path):
    """Deletes footprint user text on F.Fab reading ${REFERENCE} or A."""
    src = open(path).read()
    out, i, n = [], 0, 0
    while True:
        k = src.find('(fp_text user ', i)
        if k < 0:
            break
        depth, j = 0, k
        while True:
            depth += {'(': 1, ')': -1}.get(src[j], 0)
            j += 1
            if depth == 0:
                break
        block = src[k:j]
        if '(layer "F.Fab")' in block and (block.startswith('(fp_text user "${REFERENCE}"') or block.startswith('(fp_text user "A"')):
            start = src.rfind('\n', 0, k)      # take the line's indentation too
            out.append(src[i:start])
            n += 1
        else:
            out.append(src[i:j])
        i = j
    out.append(src[i:])
    open(path, 'w').write(''.join(out))
    return n


print('fab duplicates removed:', cut_fab_duplicates(BOARD))
print('could not place:', ', '.join(failed) if failed else 'nothing')
