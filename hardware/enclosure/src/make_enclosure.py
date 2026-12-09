# Κουτί για εκτύπωση 3D, για την πλακέτα-βάση (carrier v3, 117.78 x 50 mm).
# Βγάζει τρία αρχεία STL: μία βάση (ίδια για Node A και Node B) και δύο καπάκια.
# Χρήση: python3 make_enclosure.py <φάκελος εξόδου>      (θέλει: pip install manifold3d numpy matplotlib)
# Όλες οι διαστάσεις σε mm. Αν κάτι δεν ταιριάζει στο δικό σου υλικό, άλλαξε τους αριθμούς εδώ και ξανατρέξε.
import sys, os, struct
import numpy as np
from manifold3d import Manifold

# ---------- Η πλακέτα (ίδιες συντεταγμένες με το hardware/pcb/src/make_pcb.py) ----------
PCB_W, PCB_H, PCB_T = 117.78, 50.0, 1.6
HOLES = [(3.5, 3.5), (3.0, 47.5), (114.28, 3.5), (114.28, 46.5)]     # τρύπες στήριξης M3
SW1, SW2 = (106.78, 38.0), (106.78, 16.0)                            # κέντρα των δύο κουμπιών 12x12
RGB = (90.17, 16.51)                                                 # κέντρο του RGB LED (D1)
USB_X0, USB_X1 = 22.5, 46.0          # από πού ως πού πιάνουν οι δύο θύρες USB της DevKitM-1 (κάτω άκρη)
RA02_X = 81.3                        # κέντρο του Ra-02 (για την τρύπα της κεραίας του)
ANT_OVER = 5.6                       # πόσο προεξέχει η κεραία της DevKitM-1 πάνω από την πλακέτα

# ---------- Το κουτί ----------
WALL, FLOOR, LID = 2.4, 2.0, 2.4
GAP = 0.5                            # αέρας γύρω από την πλακέτα
BAY = 30.0                           # επιπλέον "θάλαμος" αριστερά: ποτενσιόμετρο / LED και καλώδια
STAND = 5.0                          # ύψος των στηριγμάτων κάτω από την πλακέτα
ABOVE = 22.0                         # ελεύθερο ύψος πάνω από την πλακέτα (DevKitM-1 πάνω σε θηλυκά headers ~14 mm)
LIP = 2.0                            # πόσο μπαίνει το καπάκι μέσα στη βάση
FIT = 0.25                           # ανοχή εκτύπωσης ανάμεσα σε καπάκι και βάση

IN_W = BAY + GAP + PCB_W + GAP                  # εσωτερικό πλάτος (x)
IN_D = GAP + PCB_H + ANT_OVER + GAP             # εσωτερικό βάθος (y)
IN_H = STAND + PCB_T + ABOVE                    # εσωτερικό ύψος (z)
OUT_W, OUT_D, OUT_H = IN_W + 2 * WALL, IN_D + 2 * WALL, IN_H + FLOOR
PX, PY = WALL + BAY + GAP, WALL + GAP           # πού πέφτει η γωνία (0,0) της πλακέτας μέσα στο κουτί
PCB_Z = FLOOR + STAND                           # κάτω όψη της πλακέτας

def box(w, d, h, x=0, y=0, z=0): return Manifold.cube([w, d, h]).translate([x, y, z])
def cyl(r, h, x, y, z=0, n=64): return Manifold.cylinder(h, r, r, n).translate([x, y, z])
def cyl_y(r, length, x, y, z, n=48):            # κύλινδρος κατά μήκος του άξονα y (τρύπα σε τοίχωμα)
    return Manifold.cylinder(length, r, r, n).rotate([-90, 0, 0]).translate([x, y, z])

def make_base():
    m = box(OUT_W, OUT_D, OUT_H) - box(IN_W, IN_D, IN_H + 1, WALL, WALL, FLOOR)
    for hx, hy in HOLES:                                             # στηρίγματα με τρύπα-οδηγό για βίδα M3
        m += cyl(3.5, STAND, PX + hx, PY + hy, FLOOR)
        m -= cyl(1.4, STAND + FLOOR - 0.8, PX + hx, PY + hy, 0.8)
    # άνοιγμα για τις δύο θύρες USB της DevKitM-1 (τοίχωμα y = 0)
    usb_z = PCB_Z + PCB_T + 8.5 + 1.6 + 1.6                          # header 8.5 + πλακέτα DevKit 1.6 + μισό βύσμα
    m -= box(USB_X1 - USB_X0, WALL + 2, 9.0, PX + USB_X0, -1, usb_z - 4.5)
    # τρύπα για την κεραία / το καλώδιο κεραίας του Ra-02 (πίσω τοίχωμα)
    m -= cyl_y(3.5, WALL + 2, PX + RA02_X, OUT_D - WALL - 1, PCB_Z + PCB_T + 12.0)
    # εγκοπή για τα καλώδια των αισθητήρων (αριστερό τοίχωμα, ανοιχτή προς τα πάνω)
    m -= box(WALL + 2, 16.0, 7.0, -1, OUT_D / 2 - 8.0, OUT_H - 7.0)
    # σχισμές αερισμού στο πάτωμα, κάτω από τον θάλαμο
    for i in range(4): m -= box(18.0, 2.0, FLOOR + 2, WALL + 6, WALL + 10 + i * 9.0, -1)
    return m

def make_lid(node):
    """Το καπάκι σχεδιάζεται ΑΝΑΠΟΔΑ (η έξω όψη στο z = 0), όπως θα τυπωθεί."""
    m = box(OUT_W, OUT_D, LID)
    lip = box(IN_W - 2 * FIT, IN_D - 2 * FIT, LIP, WALL + FIT, WALL + FIT, LID) \
        - box(IN_W - 2 * FIT - 3.2, IN_D - 2 * FIT - 3.2, LIP + 1, WALL + FIT + 1.6, WALL + FIT + 1.6, LID)
    m += lip
    # σωλήνες που κατεβαίνουν ως την πλακέτα: η ίδια βίδα M3 κρατάει καπάκι + πλακέτα + βάση
    tube = ABOVE - 0.3
    for hx, hy in HOLES:
        x, y = PX + hx, OUT_D - (PY + hy)                            # το y καθρεφτίζεται επειδή το καπάκι είναι ανάποδα
        m += cyl(2.8, tube, x, y, LID)
        m -= cyl(1.7, tube + LID + 2, x, y, -1)
        m -= cyl(3.1, 1.6, x, y, -0.01)                              # φωλιά για το κεφάλι της βίδας
    holes = []
    bay_x = WALL + BAY / 2
    if node == "A":
        holes.append((bay_x, OUT_D / 2, 5.0))                        # ποτενσιόμετρο: τρύπα 10 mm (σπείρωμα 3/8")
        for sx, sy in (SW1, SW2): holes.append((PX + sx, PY + sy, 6.5))   # κουμπιά: τρύπες 13 mm για τα καπελάκια
    else:
        for k in (-1, 0, 1): holes.append((bay_x, OUT_D / 2 + k * 14.0, 2.6))   # τρία LED 5 mm: LoRa, Zigbee, alarm
        holes.append((PX + RGB[0], PY + RGB[1], 3.0))                # RGB LED πάνω στην πλακέτα
    for x, y, r in holes: m -= cyl(r, LID + 2, x, OUT_D - y, -1)
    return m

def write_stl(m, path):
    mesh = m.to_mesh()
    v = np.asarray(mesh.vert_properties)[:, :3].astype(np.float32); f = np.asarray(mesh.tri_verts)
    tri = v[f]; n = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
    ln = np.linalg.norm(n, axis=1); n[ln > 0] /= ln[ln > 0, None]
    with open(path, "wb") as o:
        o.write(b"thesis lora zigbee enclosure".ljust(80, b" ")); o.write(struct.pack("<I", len(tri)))
        for nn, t in zip(n, tri): o.write(struct.pack("<12fH", *nn, *t.ravel(), 0))
    b = v.min(0), v.max(0)
    print(f"{os.path.basename(path):22s} {len(tri):6d} τρίγωνα · {b[1][0]-b[0][0]:.1f} x {b[1][1]-b[0][1]:.1f} x {b[1][2]-b[0][2]:.1f} mm · όγκος {m.volume()/1000:.1f} cm3 · κομμάτια {len(m.decompose())}")
    return tri

def render(tri, col, W=760, Hh=520, elev=52, azim=-58):
    """Μικρός δικός μας renderer με z-buffer (η matplotlib δεν έχει, και τα κοίλα σχήματα βγαίνουν λάθος)."""
    a, e = np.radians(azim), np.radians(elev)
    Rz = np.array([[np.cos(a), -np.sin(a), 0], [np.sin(a), np.cos(a), 0], [0, 0, 1]])
    Rx = np.array([[1, 0, 0], [0, np.cos(e), -np.sin(e)], [0, np.sin(e), np.cos(e)]])
    P = (tri.reshape(-1, 3) - tri.reshape(-1, 3).mean(0)) @ Rz.T @ Rx.T
    P = P.reshape(-1, 3, 3)
    mn, mx = P.reshape(-1, 3).min(0), P.reshape(-1, 3).max(0)
    sc = min((W - 40) / (mx[0] - mn[0]), (Hh - 40) / (mx[1] - mn[1]))
    X = (P[:, :, 0] - (mn[0] + mx[0]) / 2) * sc + W / 2; Y = Hh / 2 - (P[:, :, 1] - (mn[1] + mx[1]) / 2) * sc; Z = P[:, :, 2]
    nrm = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); ln = np.linalg.norm(nrm, axis=1); ln[ln == 0] = 1; nrm /= ln[:, None]
    light = np.array([0.35, 0.45, 0.82]); shade = 0.35 + 0.65 * np.abs(nrm @ light)
    img = np.full((Hh, W, 3), 255, np.uint8); zb = np.full((Hh, W), -1e9)
    base = np.array([int(col[k:k + 2], 16) for k in (1, 3, 5)], float)
    for t in range(len(P)):
        x, y, z = X[t], Y[t], Z[t]
        x0, x1 = max(int(x.min()), 0), min(int(x.max()) + 1, W - 1); y0, y1 = max(int(y.min()), 0), min(int(y.max()) + 1, Hh - 1)
        if x1 < x0 or y1 < y0: continue
        gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        d = (y[1] - y[2]) * (x[0] - x[2]) + (x[2] - x[1]) * (y[0] - y[2])
        if abs(d) < 1e-9: continue
        w0 = ((y[1] - y[2]) * (gx - x[2]) + (x[2] - x[1]) * (gy - y[2])) / d
        w1 = ((y[2] - y[0]) * (gx - x[2]) + (x[0] - x[2]) * (gy - y[2])) / d
        w2 = 1 - w0 - w1
        zz = w0 * z[0] + w1 * z[1] + w2 * z[2]
        sub = zb[y0:y1 + 1, x0:x1 + 1]
        ok = (w0 >= -1e-6) & (w1 >= -1e-6) & (w2 >= -1e-6) & (zz > sub)
        sub[ok] = zz[ok]; img[y0:y1 + 1, x0:x1 + 1][ok] = (base * shade[t]).astype(np.uint8)
    return img

def preview(parts, path):
    import matplotlib; matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    fig, axs = plt.subplots(1, len(parts), figsize=(16, 4.4))
    for ax, (title, tri, col) in zip(axs, parts):
        ax.imshow(render(tri, col)); ax.set_axis_off(); ax.set_title(title, fontsize=11)
    fig.tight_layout(); fig.savefig(path, dpi=130); plt.close(fig)

if __name__ == "__main__":
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    print(f"εξωτερικές διαστάσεις κουτιού: {OUT_W:.1f} x {OUT_D:.1f} x {OUT_H + LID:.1f} mm (με το καπάκι)")
    t1 = write_stl(make_base(), os.path.join(out, "kouti_vasi.stl"))
    t2 = write_stl(make_lid("A"), os.path.join(out, "kapaki_node_a.stl"))
    t3 = write_stl(make_lid("B"), os.path.join(out, "kapaki_node_b.stl"))
    preview([("Βάση (ίδια και για τα δύο)", t1, "#9fb8d0"), ("Καπάκι Node A (ανάποδα, όπως τυπώνεται)", t2, "#e8c27a"),
             ("Καπάκι Node B (ανάποδα, όπως τυπώνεται)", t3, "#a8d5a2")], os.path.join(out, "kouti_proepiskopisi.png"))
