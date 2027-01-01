"""titan-power v3 — single-row right-angle headers on two opposite edges (option A).

Former header:
"""
"""titan-power v2 — smaller inside board, right-angle-header ready.

Same circuit as v1 (build_pcb.py):
  J1 (1x3, LEFT edge, pins point left)  : 1 GPIO_A (GPIO4), 2 GND, 3 GPIO_B (GPIO5)
  J2 (2x4, RIGHT edge, pins point right): inner column (odd pads) = MOTHERBOARD, outer column (even) = CASE plugs
        row 1: SW+   (pads 1,2)     row 2: SW-  (pads 3,4; MB SW- = motherboard GND pin)
        row 3: pad 5 = MB PLED+, pad 6 = CASE LED+  (U2 LED in series between them)
        row 4: LED-  (pads 7,8: MB PLED- straight through to CASE LED-)
Straight headers use the same holes. Run: python3 build_pcb_v2.py
"""
import pcbnew
from pcbnew import FromMM, VECTOR2I

FP = "/usr/share/kicad/footprints"
OUT = "titan-power-v3.kicad_pcb"
TW = 0.5        # default track width
TW_THIN = 0.3   # for squeezing between header pads

board = pcbnew.BOARD()
P = lambda x, y: VECTOR2I(FromMM(x), FromMM(y))
nets, fps = {}, {}

def net(name):
    if name not in nets:
        n = pcbnew.NETINFO_ITEM(board, name); board.Add(n); nets[name] = n
    return nets[name]

def place(ref, lib, name, x, y, rot=0, value=""):
    fp = pcbnew.FootprintLoad(f"{FP}/{lib}.pretty", name)
    fp.SetReference(ref); fp.SetValue(value or name)
    fp.SetPosition(P(x, y)); fp.SetOrientationDegrees(rot)
    fp.Reference().SetVisible(False); fp.Value().SetVisible(False)
    board.Add(fp); fps[ref] = fp

def pad(ref, num): return fps[ref].FindPadByNumber(str(num))
def pos(ref, num):
    p = pad(ref, num).GetPosition(); return (pcbnew.ToMM(p.x), pcbnew.ToMM(p.y))
def connect(netname, *pins):
    for r, n in pins: pad(r, n).SetNet(net(netname))

def route(netname, layer, *pts, w=TW):
    xy = [pos(*p) if isinstance(p[0], str) else p for p in pts]
    for a, b in zip(xy, xy[1:]):
        t = pcbnew.PCB_TRACK(board)
        t.SetStart(P(*a)); t.SetEnd(P(*b)); t.SetWidth(FromMM(w))
        t.SetLayer(layer); t.SetNet(net(netname)); board.Add(t)

def text(s, x, y, size=0.8, layer=pcbnew.F_SilkS, rot=0, bold=False, mirror=None):
    t = pcbnew.PCB_TEXT(board)
    t.SetText(s); t.SetPosition(P(x, y)); t.SetLayer(layer)
    t.SetTextSize(VECTOR2I(FromMM(size), FromMM(size)))
    t.SetTextThickness(FromMM(size * (0.2 if bold else 0.15)))
    if rot: t.SetTextAngleDegrees(rot)
    if layer == pcbnew.B_SilkS: t.SetMirrored(True)
    board.Add(t)

def edge(x0, y0, x1, y1):
    for a, b in [((x0, y0), (x1, y0)), ((x1, y0), (x1, y1)), ((x1, y1), (x0, y1)), ((x0, y1), (x0, y0))]:
        s = pcbnew.PCB_SHAPE(board); s.SetShape(pcbnew.SHAPE_T_SEGMENT)
        s.SetStart(P(*a)); s.SetEnd(P(*b)); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(FromMM(0.1))
        board.Add(s)

# ---------------- placement (mm; U1 pin 1 at origin) ----------------
# LEFT edge : J1 1x3 right-angle, pins point LEFT  (top->bottom: IO4, GND, IO5)
# RIGHT edge: four 1x2 right-angle headers, pins point RIGHT, one row, top->bottom:
#   PWR SW : J2 = MB (+,-)   J3 = CASE (+,-)
#   PWR LED: MB (+,-) then CASE (+,-)  (same order as PWR SW)          square pad = + on every pair
HDR = "Connector_PinHeader_2.54mm"
RES = "R_Axial_DIN0207_L6.3mm_D2.5mm_P7.62mm_Horizontal"
XL, XJ = -14.5, 18.5
place("U1", "Package_DIP", "DIP-4_W7.62mm", 0, 0, value="PC817")
place("U2", "Package_DIP", "DIP-4_W7.62mm", 7.62, 16.51, rot=180, value="PC817")  # pin2 at y=13.97, pin1 at 16.51
place("R1", "Resistor_THT", RES, -10.62, 0, value="1k")     # pad1 GPIO_A, pad2 -> U1 pin 1
place("R2", "Resistor_THT", RES, -10.62, 5.08, value="10k") # pad1 GPIO_A, pad2 GND
place("J1", HDR, "PinHeader_1x03_P2.54mm_Horizontal", XL, 12.7, rot=180, value="ESP32")  # pad1 bottom
place("J2", HDR, "PinHeader_1x04_P2.54mm_Horizontal", XJ, 0, value="PWR SW: MB+ MB- CASE+ CASE-")
place("J3", HDR, "PinHeader_1x04_P2.54mm_Horizontal", XJ, 12.7, value="PWR LED: MB+ MB- CASE+ CASE-")
place("H1", "MountingHole", "MountingHole_3.2mm_M3", -6.0, 13.6, value="M3")

# ---------------- nets ----------------
connect("GPIO_A", ("J1", 3), ("R1", 1), ("R2", 1))
connect("LED_DRV", ("R1", 2), ("U1", 1))
connect("GND_ESP", ("J1", 2), ("R2", 2), ("U1", 2), ("U2", 3))
connect("GPIO_B", ("J1", 1), ("U2", 4))
connect("PWR_SW+", ("U1", 4), ("J2", 1), ("J2", 3))
connect("PWR_SW-", ("U1", 3), ("J2", 2), ("J2", 4))
connect("PLED+", ("U2", 1), ("J3", 1))
connect("CASE_LED+", ("U2", 2), ("J3", 3))
connect("PLED-", ("J3", 2), ("J3", 4))

# ---------------- routing ----------------
# Front copper is kept OUT of the label strips (x 12.5..17.3 on the right, x < -10.9 on the left):
# pad fan-out runs on the back; the few crossings jump to the front through vias at x = 11.
F, B = pcbnew.F_Cu, pcbnew.B_Cu
def via(netname, x, y):
    v = pcbnew.PCB_VIA(board); v.SetPosition(P(x, y))
    v.SetDrill(FromMM(0.4)); v.SetWidth(FromMM(0.8)); v.SetNet(net(netname))
    v.SetViaType(pcbnew.VIATYPE_THROUGH); v.SetLayerPair(F, B); board.Add(v)
# ESP side
route("LED_DRV", F, ("R1", 2), ("U1", 1))
route("GPIO_A", B, ("J1", 3), (-10.62, 7.62), ("R2", 1))
route("GPIO_A", F, ("R2", 1), ("R1", 1))
route("GND_ESP", B, ("U1", 2), (0.0, 5.08), ("U2", 3))
route("GND_ESP", B, ("R2", 2), (0.0, 5.08))
route("GND_ESP", B, ("J1", 2), (-3.0, 10.16), ("R2", 2))
route("GPIO_B", B, ("J1", 1), (-12.7, 12.7), (-9.0, 16.51), ("U2", 4))
# titan side: power switch
route("PWR_SW+", B, ("U1", 4), ("J2", 1))
route("PWR_SW+", F, ("U1", 4), (9.8, 0.0), (9.8, 5.08), (11.0, 5.08)); via("PWR_SW+", 11.0, 5.08)
route("PWR_SW+", B, (11.0, 5.08), ("J2", 3))
route("PWR_SW-", B, ("U1", 3), ("J2", 2))
route("PWR_SW-", F, ("U1", 3), (8.6, 3.5), (8.6, 7.62), (11.0, 7.62)); via("PWR_SW-", 11.0, 7.62)
route("PWR_SW-", B, (11.0, 7.62), ("J2", 4))
# titan side: power LED
route("PLED+", F, ("U2", 1), (9.0, 16.51), (9.0, 12.7), (11.0, 12.7)); via("PLED+", 11.0, 12.7)
route("PLED+", B, (11.0, 12.7), ("J3", 1))
route("CASE_LED+", B, ("U2", 2), (10.0, 13.97), (10.0, 17.78), ("J3", 3))
route("PLED-", B, ("J3", 2), (11.0, 15.24)); via("PLED-", 11.0, 15.24)
route("PLED-", F, (11.0, 15.24), (11.0, 20.32)); via("PLED-", 11.0, 20.32)
route("PLED-", B, (11.0, 20.32), ("J3", 4))

# ---------------- outline ----------------
X0, X1 = XL - 4.05, XJ + 4.05     # right-angle plastic bodies end at the edges
Y0, Y1 = -3.4, 23.0
edge(X0, Y0, X1, Y1)

# ---------------- silkscreen ----------------
def rtext(s, x, y, size=0.8, layer=pcbnew.F_SilkS, bold=False):
    t = pcbnew.PCB_TEXT(board); t.SetText(s); t.SetPosition(P(x, y)); t.SetLayer(layer)
    t.SetTextSize(VECTOR2I(FromMM(size), FromMM(size))); t.SetTextThickness(FromMM(size * (0.2 if bold else 0.15)))
    if layer == pcbnew.B_SilkS:
        t.SetMirrored(True); t.SetHorizJustify(pcbnew.GR_TEXT_H_ALIGN_LEFT)
    else:
        t.SetHorizJustify(pcbnew.GR_TEXT_H_ALIGN_RIGHT)
    board.Add(t)
text("titan-power v3", -6.0, 20.6, 0.9, bold=True)
text("U1", 3.81, 1.27, 0.9); text("U2", 3.81, 15.24, 0.9)
text("1k", -6.81, -1.9, 0.8); text("10k", -6.81, 3.2, 0.8)
text("ESP32", XL - 0.3, 5.3, 0.9, bold=True)
for y, lab in [(7.62, "IO4"), (10.16, "GND"), (12.7, "IO5")]:
    text(lab, XL + 2.35, y, 0.8)
text("PWR SW  (MB- = GND pin)", 9.0, -2.4, 0.9, bold=True)
text("PWR LED", 14.5, 10.3, 0.9, bold=True)
for y, lab in [(0, "MB +"), (2.54, "MB -"), (5.08, "CASE +"), (7.62, "CASE -"),
               (12.7, "MB +"), (15.24, "MB -"), (17.78, "CASE +"), (20.32, "CASE -")]:
    rtext(lab, XJ - 1.2, y, 0.8)
# back side copies (front labels sit under right-angle bodies / traces)
text("PWR SW", 14.5, -2.4, 0.9, layer=pcbnew.B_SilkS)
text("PWR LED", 14.5, 10.3, 0.9, layer=pcbnew.B_SilkS)
for y, lab in [(7.62, "IO4"), (10.16, "GND"), (12.7, "IO5")]:
    text(lab, XL - 2.4, y, 0.8, layer=pcbnew.B_SilkS)
text("MB SW- = motherboard GND pin", 2.0, 21.9, 0.8, layer=pcbnew.B_SilkS)

# drop header silk that runs past the board edge (right-angle pins overhang the edge)
for ref in ("J1", "J2", "J3"):
    fp = fps[ref]
    for item in list(fp.GraphicalItems()):
        if item.GetLayer() in (pcbnew.F_SilkS, pcbnew.B_SilkS):
            bb = item.GetBoundingBox()
            if pcbnew.ToMM(bb.GetLeft()) < X0 + 0.3 or pcbnew.ToMM(bb.GetRight()) > X1 - 0.3:
                fp.Remove(item)

# (new boards default to 2 copper layers)
pcbnew.SaveBoard(OUT, board)
print(f"board {X1 - X0:.2f} x {Y1 - Y0:.2f} mm")
