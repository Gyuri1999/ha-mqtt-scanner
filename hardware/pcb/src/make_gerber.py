# Βγάζει τα αρχεία κατασκευής (Gerber + τρύπες) για το JLCPCB από το carrier_lora_zigbee.brd.
# Χρήση: python3 make_gerber.py <αρχείο.brd> <φάκελος εξόδου>
# Θέλει: pip install shapely matplotlib
#
# Τι βγαίνει (ονόματα "Protel", που το JLCPCB αναγνωρίζει μόνο του):
#   .GTL χαλκός πάνω    .GBL χαλκός κάτω (με το επίπεδο γείωσης)
#   .GTS μάσκα πάνω     .GBS μάσκα κάτω      .GTO γράμματα (silkscreen) πάνω
#   .GKO περίγραμμα     -PTH.DRL τρύπες με χαλκό    -NPTH.DRL τρύπες στήριξης χωρίς χαλκό
import sys, os, math, re
import xml.etree.ElementTree as ET
from shapely.geometry import Point, LineString, Polygon, MultiPolygon, box
from shapely.ops import unary_union
from shapely import affinity

brd, out = sys.argv[1:3]
os.makedirs(out, exist_ok=True)
NAME = "carrier_lora_zigbee"
b = ET.parse(brd).getroot().find("drawing/board")

ISO = 0.30            # απόσταση του επιπέδου γείωσης από χαλκό άλλου δικτύου
HOLE_KEEP = 3.0       # ακτίνα χωρίς χαλκό γύρω από τις τρύπες M3 (να μην ακουμπάει η βίδα)
SPOKE = 0.5           # πλάτος των "ακτίνων" που ενώνουν τα pads GND με το επίπεδο (thermals)
MASK = 0.05           # η μάσκα ανοίγει τόσο πιο φαρδιά από κάθε pad
SILK_MIN = 0.15       # ελάχιστο πάχος γραμμής στα γράμματα (όριο JLCPCB)

# ---------------- ανάγνωση του .brd ----------------
outline = [w for w in b.find("plain") if w.tag == "wire" and w.get("layer") == "20"]
xs = [float(w.get(k)) for w in outline for k in ("x1", "x2")]; ys = [float(w.get(k)) for w in outline for k in ("y1", "y2")]
BW, BH = max(xs) - min(xs), max(ys) - min(ys)
holes = [(float(h.get("x")), float(h.get("y")), float(h.get("drill"))) for h in b.find("plain").iter("hole")]
pk = {p.get("name"): p for p in b.iter("package")}
netof = {}
for s in b.iter("signal"):
    for c in s.findall("contactref"): netof[(c.get("element"), c.get("pad"))] = s.get("name")

pads = []    # (x, y, drill, dia, shape, net)
silk = []    # σχήματα shapely για τα γράμματα
texts = []   # (x, y, κείμενο, ύψος, align)
for e in b.iter("element"):
    ex, ey, en = float(e.get("x")), float(e.get("y")), e.get("name")
    for p in pk[e.get("package")]:
        if p.tag == "pad":
            pads.append((round(ex + float(p.get("x")), 3), round(ey + float(p.get("y")), 3), float(p.get("drill")),
                         float(p.get("diameter")), p.get("shape", "round"), netof.get((en, p.get("name")))))
        elif p.get("layer") == "21" and p.tag == "wire":
            silk.append(LineString([(ex + float(p.get("x1")), ey + float(p.get("y1"))), (ex + float(p.get("x2")), ey + float(p.get("y2")))])
                        .buffer(max(float(p.get("width")), SILK_MIN) / 2, cap_style="round"))
        elif p.get("layer") == "21" and p.tag == "circle":
            c = Point(ex + float(p.get("x")), ey + float(p.get("y"))); r = float(p.get("radius")); wd = max(float(p.get("width")), SILK_MIN)
            silk.append(c.buffer(r + wd / 2).difference(c.buffer(r - wd / 2)))
        elif p.tag == "text" and p.get("layer") in ("21", "25"):
            s = p.text.replace(">NAME", en)
            texts.append((ex + float(p.get("x")), ey + float(p.get("y")), s, float(p.get("size")), p.get("align", "bottom-left"), p.get("layer") == "25"))
for t in b.find("plain"):
    if t.tag == "text" and t.get("layer") == "21":
        texts.append((float(t.get("x")), float(t.get("y")), t.text, float(t.get("size")), t.get("align", "bottom-left"), False))
wires = {"1": [], "16": []}   # (net, width, a, b)
for s in b.iter("signal"):
    for w in s.findall("wire"):
        wires[w.get("layer")].append((s.get("name"), float(w.get("width")),
                                      (float(w.get("x1")), float(w.get("y1"))), (float(w.get("x2")), float(w.get("y2")))))
gpoly = [v for s in b.iter("signal") for v in s.iter("polygon")]
assert len(gpoly) == 1 and gpoly[0].get("layer") == "16"
pour_outline = Polygon([(float(v.get("x")), float(v.get("y"))) for v in gpoly[0].findall("vertex")]).buffer(float(gpoly[0].get("width")) / 2, join_style="mitre")

def pad_shape(x, y, dia, shape, grow=0.0):
    d = dia + 2 * grow
    if shape == "square": return box(x - d / 2, y - d / 2, x + d / 2, y + d / 2)
    if shape == "long":   return LineString([(x - dia / 2, y), (x + dia / 2, y)]).buffer(d / 2)   # EAGLE "long" = 2 x διάμετρος
    return Point(x, y).buffer(d / 2, quad_segs=32)
def wire_shape(wd, a, b_, grow=0.0): return LineString([a, b_]).buffer(wd / 2 + grow, quad_segs=16)

# ---------------- επίπεδο γείωσης κάτω (όπως το "Ratsnest" του EAGLE) ----------------
other = [pad_shape(x, y, d, s, ISO) for x, y, dr, d, s, n in pads if n != "GND"]
other += [wire_shape(wd, a, c, ISO) for n, wd, a, c in wires["16"] if n != "GND"]
keep = [Point(x, y).buffer(HOLE_KEEP) for x, y, d in holes]
gnd_pads = [(x, y, d, s) for x, y, dr, d, s, n in pads if n == "GND"]
rings = [pad_shape(x, y, d, s, ISO) for x, y, d, s in gnd_pads]
blocked = unary_union(other + keep)
pour = pour_outline.difference(unary_union(other + keep + rings))
pour = pour.buffer(-0.15).buffer(0.15)                      # σβήνει λωρίδες στενότερες από 0,3 mm
spokes = []
for x, y, d, s in gnd_pads:
    L = d / 2 + ISO + 0.6 + (d / 2 if s == "long" else 0)
    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        sp = LineString([(x, y), (x + dx * L, y + dy * L)]).buffer(SPOKE / 2, cap_style="flat")
        spokes.append(sp.difference(blocked).intersection(pour_outline))   # όχι πέρα από την άκρη
pour = unary_union([pour] + spokes + [pad_shape(x, y, d, s) for x, y, d, s in gnd_pads] + [wire_shape(wd, a, c) for n, wd, a, c in wires["16"] if n == "GND"])
pieces = list(pour.geoms) if isinstance(pour, MultiPolygon) else [pour]
gp = [Point(x, y) for x, y, d, s in gnd_pads]
kept = [g for g in pieces if any(g.intersects(p) for p in gp)]           # κομμάτια χωρίς pad GND = "νησιά", φεύγουν
dropped = sum(g.area for g in pieces) - sum(g.area for g in kept)
pour = unary_union(kept)

# ---------------- γράμματα (silkscreen) από γραμματοσειρά ----------------
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
FONT = FontProperties(family="DejaVu Sans", weight="bold")
CAP = TextPath((0, 0), "H", size=1, prop=FONT).get_extents().height
def text_poly(x, y, s, size, align, sx=1.0):
    tp = TextPath((0, 0), s, size=size / CAP, prop=FONT)          # ύψος κεφαλαίων = size, όπως στο EAGLE
    ext = tp.get_extents()
    g = None
    for ring in tp.to_polygons():
        if len(ring) < 3: continue
        p = Polygon(ring).buffer(0)
        g = p if g is None else g.symmetric_difference(p)
    if g is None: return None
    v, h = (align.split("-") + ["left"])[:2] if "-" in align else ("bottom", "left")
    dx = {"left": 0, "center": -ext.width / 2, "right": -ext.width}[h]
    dy = {"bottom": 0, "center": -size / 2, "top": -size}[v]
    g = affinity.translate(g, x + dx - ext.x0 * (h != "left"), y + dy)
    if sx != 1.0:                                               # στένεμα γύρω από το σημείο αγκύρωσης
        g = affinity.scale(g, sx, 1, origin=(x, y))
    return g

# Τοποθέτηση γραμμάτων χωρίς να πέφτουν πάνω σε pads, έξω από την πλακέτα ή πάνω σε άλλα γράμματα:
#  - τα σταθερά κείμενα (ονόματα pins, τίτλοι) μένουν στη θέση τους και αν χρειαστεί ΣΤΕΝΕΥΟΥΝ,
#  - τα ονόματα εξαρτημάτων (R1, C1, ...) αν δεν χωράνε, μετακινούνται λίγο, αλλιώς παραλείπονται.
mask_top = unary_union([pad_shape(x, y, d, s, MASK) for x, y, dr, d, s, n in pads])
keepout = unary_union([mask_top.buffer(0.15)] + [Point(x, y).buffer(d / 2 + 0.3) for x, y, d in holes])
inside = box(0.4, 0.4, BW - 0.4, BH - 0.4)
placed = unary_union(silk)
# τα κουτιά των εξαρτημάτων "γεμάτα": ένα όνομα δεν πρέπει να καταλήξει ΜΕΣΑ σε ξένο κουτί
_u = unary_union(silk); _u = list(_u.geoms) if hasattr(_u, "geoms") else [_u]
boxes = unary_union([Polygon(i) for g in _u if g.geom_type == "Polygon" for i in g.interiors])
plain_words = {t[2].split()[0] for t in texts if not t[5]}
log = []
def fits(g, is_name):
    if not inside.contains(g) or g.intersects(keepout) or g.buffer(0.06).intersects(placed): return False
    return not (is_name and g.intersects(boxes))
for x, y, txt, size, al, is_name in sorted(texts, key=lambda t: t[5]):          # πρώτα τα σταθερά
    if is_name and txt in plain_words: continue                                 # π.χ. "SW1": υπάρχει ήδη "SW1 LoRa"
    choice = None
    tries = [(0, 0, f) for f in (1.0, 0.9, 0.8)]
    tries += [(-d, 0, f) for d in (1, 2, 3, 4) for f in (1.0, 0.9)]             # λίγο αριστερά (π.χ. ο τίτλος στην άκρη)
    if is_name:
        tries = [(0, 0, 1.0), (0, 0, 0.9)] + [(dx, dy, f) for f in (1.0, 0.85) for d in (0.6, 1.2, 1.8, 2.6, 3.2, 3.8)
                                             for dx, dy in ((0, d), (0, -d), (d, 0), (-d, 0), (d, d), (-d, d), (d, -d), (-d, -d))]
    else:
        tries += [(0, 0, 0.7), (0, 0, 0.62)]
    for dx, dy, f in tries:
        g = text_poly(x + dx, y + dy, txt, size, al, f)
        if g is not None and fits(g, is_name): choice = (g, dx, dy, f); break
    if choice is None:
        if is_name: log.append(f"παραλείφθηκε: {txt}"); continue
        choice = (text_poly(x, y, txt, size, al, 0.62), 0, 0, 0.62); log.append(f"δεν χωράει ολόκληρο: {txt}")
    g, dx, dy, f = choice
    if f != 1.0 or dx or dy: log.append(f"{txt}: " + (f"στένεμα {f:.2f} " if f != 1.0 else "") + (f"μετακίνηση ({dx:+.1f}, {dy:+.1f}) mm" if dx or dy else ""))
    placed = placed.union(g)
silk_all = placed.difference(mask_top.buffer(0.1)).intersection(inside)       # ποτέ μελάνι πάνω σε pad

# ---------------- γράψιμο Gerber (RS-274X, X2) ----------------
def fmt(v): return str(int(round(v * 1e6)))
class G:
    def __init__(self, fn, func, pol="Positive"):
        self.fn, self.L, self.ap = fn, [], {}
        self.L += ["%TF.GenerationSoftware,thesis-lora-zigbee,make_gerber.py,1*%", f"%TF.FileFunction,{func}*%",
                   f"%TF.FilePolarity,{pol}*%", "%FSLAX46Y46*%", "%MOMM*%", "%LPD*%", "G01*"]
        self.body = []
    def aperture(self, kind, *dims):
        k = (kind,) + tuple(round(d, 4) for d in dims)
        if k not in self.ap:
            self.ap[k] = 10 + len(self.ap)
            self.L.append(f"%ADD{self.ap[k]}{kind},{'X'.join(f'{d:.4f}' for d in dims)}*%")
        return self.ap[k]
    def flash(self, x, y, kind, *dims):
        self.body += [f"D{self.aperture(kind, *dims)}*", f"X{fmt(x)}Y{fmt(y)}D03*"]
    def line(self, a, c, wd):
        self.body += [f"D{self.aperture('C', wd)}*", f"X{fmt(a[0])}Y{fmt(a[1])}D02*", f"X{fmt(c[0])}Y{fmt(c[1])}D01*"]
    def region(self, ring, clear=False):
        pts = list(ring.coords)
        self.body += ["%LPC*%" if clear else "%LPD*%", "G36*", f"X{fmt(pts[0][0])}Y{fmt(pts[0][1])}D02*"]
        self.body += [f"X{fmt(x)}Y{fmt(y)}D01*" for x, y in pts[1:]] + ["G37*"]
        if clear: self.body.append("%LPD*%")
    def polys(self, geom):
        # Σχήματα με "τρύπες" (γράμμα O, κουτί, επίπεδο γείωσης γύρω από pads) τα κόβουμε σε κομμάτια
        # ΧΩΡΙΣ τρύπες, που ακουμπάνε ακριβώς μεταξύ τους. Έτσι δεν χρειάζεται "σβήσιμο" (LPC),
        # που μερικά προγράμματα προβολής το δείχνουν λάθος.
        todo = list(geom.geoms) if hasattr(geom, "geoms") else [geom]
        while todo:
            g = todo.pop()
            if g.is_empty or g.geom_type not in ("Polygon", "MultiPolygon", "GeometryCollection"): continue
            if g.geom_type != "Polygon": todo += list(g.geoms); continue
            if not g.interiors:
                self.region(Polygon(g.exterior.coords).exterior); continue
            hx = Polygon(g.interiors[0]).representative_point().x                 # κάθετη τομή μέσα από την πρώτη τρύπα
            x0, y0, x1, y1 = g.bounds
            left = g.intersection(box(x0 - 1, y0 - 1, hx, y1 + 1)); right = g.intersection(box(hx, y0 - 1, x1 + 1, y1 + 1))
            todo += [left, right]
    def pad(self, x, y, dia, shape, grow=0.0):
        d = dia + 2 * grow
        if shape == "square": self.flash(x, y, "R", d, d)
        elif shape == "long": self.flash(x, y, "O", dia * 2 + 2 * grow, d)
        else: self.flash(x, y, "C", d)
    def save(self):
        open(os.path.join(out, self.fn), "w").write("\n".join(self.L + self.body + ["M02*"]) + "\n")

top = G(f"{NAME}.GTL", "Copper,L1,Top")
for x, y, dr, d, s, n in pads: top.pad(x, y, d, s)
for n, wd, a, c in wires["1"]: top.line(a, c, wd)
top.save()
bot = G(f"{NAME}.GBL", "Copper,L2,Bot")
bot.polys(pour)
for x, y, dr, d, s, n in pads: bot.pad(x, y, d, s)
for n, wd, a, c in wires["16"]: bot.line(a, c, wd)
bot.save()
for fn, func in ((f"{NAME}.GTS", "Soldermask,Top"), (f"{NAME}.GBS", "Soldermask,Bot")):
    m = G(fn, func, "Negative")
    for x, y, dr, d, s, n in pads: m.pad(x, y, d, s, MASK)
    for x, y, d in holes: m.flash(x, y, "C", d + 0.2)
    m.save()
so = G(f"{NAME}.GTO", "Legend,Top")
so.polys(silk_all); so.save()
ko = G(f"{NAME}.GKO", "Profile,NP")
for w in outline: ko.line((float(w.get("x1")), float(w.get("y1"))), (float(w.get("x2")), float(w.get("y2"))), 0.1)
ko.save()

def excellon(fn, items, plated):
    tools = sorted({d for x, y, d in items})
    L = ["M48", f"; {'PLATED' if plated else 'NON-PLATED'} holes, thesis-lora-zigbee make_gerber.py", "FMAT,2", "METRIC,TZ"]
    L += [f"T{i + 1}C{d:.3f}" for i, d in enumerate(tools)] + ["%"]
    for i, d in enumerate(tools):
        L.append(f"T{i + 1}")
        L += [f"X{x:.3f}Y{y:.3f}" for x, y, dd in items if dd == d]
    L += ["T0", "M30"]
    open(os.path.join(out, fn), "w").write("\n".join(L) + "\n")
excellon(f"{NAME}-PTH.DRL", [(x, y, dr) for x, y, dr, d, s, n in pads], True)
excellon(f"{NAME}-NPTH.DRL", holes, False)

# ---------------- έλεγχοι ----------------
errs = []
copper_other = unary_union([pad_shape(x, y, d, s) for x, y, dr, d, s, n in pads if n != "GND"] +
                           [wire_shape(wd, a, c) for n, wd, a, c in wires["16"] if n != "GND"])
gnd_pad_shapes = unary_union([pad_shape(x, y, d, s) for x, y, d, s in gnd_pads])
gap = pour.difference(gnd_pad_shapes.buffer(0.01)).distance(copper_other)   # τα pads GND έχουν τις δικές τους αποστάσεις (έλεγχος make_pcb.py)
if gap < ISO - 0.01: errs.append(f"επίπεδο GND πολύ κοντά σε άλλο δίκτυο: {gap:.3f} mm")
pb = pour.difference(gnd_pad_shapes).bounds
edge = min(pb[0], pb[1], BW - pb[2], BH - pb[3])
if edge < 0.3: errs.append(f"χαλκός πολύ κοντά στην άκρη: {edge:.2f} mm")
# συνδεσιμότητα GND: επίπεδο (κάτω) + γραμμές GND (πάνω) + pads (διαμπερή)
gshapes = list(pour.geoms) if isinstance(pour, MultiPolygon) else [pour]
gshapes += [wire_shape(wd, a, c) for n, wd, a, c in wires["1"] if n == "GND"]
gshapes += [pad_shape(x, y, d, s) for x, y, d, s in gnd_pads]
par = list(range(len(gshapes)))
def f(i):
    while par[i] != i: i = par[i]
    return i
for i in range(len(gshapes)):
    for j in range(i + 1, len(gshapes)):
        if gshapes[i].intersects(gshapes[j]): par[f(i)] = f(j)
groups = {f(i) for i in range(len(gshapes))}
if len(groups) != 1: errs.append(f"η γείωση είναι σε {len(groups)} κομμάτια που δεν ενώνονται")
print(f"πλακέτα {BW:.2f} x {BH:.2f} mm · pads {len(pads)} · τρύπες με χαλκό {len(pads)} · τρύπες στήριξης {len(holes)}")
print(f"επίπεδο GND: {pour.area:.0f} mm² (αφαιρέθηκαν νησιά {dropped:.0f} mm²) · ελάχιστη απόσταση από άλλο δίκτυο {gap:.3f} mm · από την άκρη {edge:.2f} mm")
for l in log: print("  γράμματα:", l)
print("ΣΦΑΛΜΑΤΑ:" if errs else "έλεγχοι Gerber: ΟΚ (απόσταση, άκρη, γείωση ενωμένη)")
for e in errs: print("  -", e)
print("αρχεία:", " ".join(sorted(os.listdir(out))))
