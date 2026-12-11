#!/usr/bin/env python3
"""Moves every label on the HRT board to a spot where it can be read.

Works on the board file itself (hardware/kicad/HRT.kicad_pcb), not on the
generator, so hand edits survive. Each label goes to the free spot nearest its
part: clear of pads, vias, part outlines, the board edge and the labels already
placed, closer to its own part than to any other. The fab copies of the
references and anode marks are hidden (the silkscreen has them), and the jacks'
values are hidden (the board text MIDI IN / MIDI OUT names them).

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
    if fp.GetReference() in ('J1', 'J2'):
        fp.Value().SetVisible(False)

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


def place(t, owner, anchor, reach=REACH, angles=(0, 90)):
    """Put text t at the free spot nearest anchor (a shapely geometry)."""
    s = side(t)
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
                if not fits(geo, s):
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
failed = []

# Labels that stay where they are: dev board pin and end markers, antenna note.
# USB moves: it sits on the outlines of the dev board's USB sockets.
u1_text = {x.GetText(): x for x in fps['U1'].GraphicalItems() if isinstance(x, pcbnew.PCB_TEXT)}
for name, t in u1_text.items():
    if name != 'USB':
        placed[side(t)].append(rect(t).buffer(TEXT_GAP))
if not place(u1_text['USB'], None, rect(u1_text['USB']), angles=(0,)):
    failed.append('U1 USB')
board_text = {d.GetText(): d for d in b.GetDrawings() if isinstance(d, pcbnew.PCB_TEXT)}
placed['F'].append(rect(board_text['ANTENNA: NO COPPER']).buffer(TEXT_GAP))
placed['F'].append(rect(board_text['HRT']).buffer(TEXT_GAP))

# 1. markers that only mean something next to their pin
for ref in ('D1', 'D2', 'D3', 'D4'):
    fp = fps[ref]
    for t in [x for x in fp.GraphicalItems() if isinstance(x, pcbnew.PCB_TEXT) and x.GetText() == 'A' and x.GetLayerName() == 'F.Silkscreen']:
        if not place(t, ref, pads_of(fp, {'2'}), reach=3.0, angles=(0,)):
            failed.append(ref + ' A')
for ref in ('J1', 'J2'):
    fp = fps[ref]
    for t in [x for x in fp.GraphicalItems() if isinstance(x, pcbnew.PCB_TEXT) and x.GetText() in ('T', 'R')]:
        if not place(t, ref, pads_of(fp, {t.GetText()}), reach=2.5, angles=(0,)):
            failed.append(ref + ' ' + t.GetText())

# 2. references, crowded parts first
order = ['D1', 'D2', 'D3', 'D4', 'R1', 'U2', 'C1', 'R2', 'R3', 'R4', 'SW1', 'J3', 'J1', 'J2', 'U1']
# R1 is boxed in by D1, D2 and U2: its value goes next, before the other
# references take the only free spots near it
EARLY_VALUES = {'R1'}
for ref in order:
    fp = fps[ref]
    if not place(fp.Reference(), ref, pads_of(fp)):
        failed.append(ref)
    if ref in EARLY_VALUES:
        v = fp.Value()
        v.SetTextSize(pcbnew.VECTOR2I(iu(0.8), iu(0.8)))
        v.SetTextThickness(iu(0.12))
        if not place(v, ref, pads_of(fp)):
            failed.append(ref + ' value')

# 3. jack names, then the back-side text
for name, ref in (('MIDI IN', 'J1'), ('MIDI OUT', 'J2')):
    if not place(board_text[name], ref, pads_of(fps[ref])):
        failed.append(name)
if 'HRT v1' in board_text:
    t = board_text['HRT v1']
    if not place(t, None, rect(t), angles=(0,)):
        failed.append('HRT v1')

# 4. values on the fab layer, a size smaller so they fit among the references
for ref in [r for r in order if r not in EARLY_VALUES] + ['H1', 'H2', 'H3']:
    v = fps[ref].Value()
    v.SetTextSize(pcbnew.VECTOR2I(iu(0.8), iu(0.8)))
    v.SetTextThickness(iu(0.12))
    # where a part is boxed in, its value may sit nearer a neighbor
    if v.IsVisible() and not place(v, ref, pads_of(fps[ref])) and not place(v, None, pads_of(fps[ref])):
        failed.append(ref + ' value')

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
