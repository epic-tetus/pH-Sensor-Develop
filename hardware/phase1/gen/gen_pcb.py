"""Build phase1.kicad_pcb (placed, pre-routed critical nets, unrouted rest) from design.py.

Run with KiCad's bundled Python:
  .../KiCad.app/Contents/Frameworks/Python.framework/Versions/Current/bin/python3 gen_pcb.py <footprints dir> <out dir>

Coordinates below are board-local mm (origin = board top-left); OX/OY shift them onto the KiCad sheet.
"""
import os
import sys

import pcbnew

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import design  # noqa: E402
from gen_sch import uid  # noqa: E402  (same UUIDs as the schematic -> schematic parity)

OX, OY = 100.0, 50.0
W, H = 100.0, 72.0
XB = 34.0            # isolation barrier centre line
KEEP = 2.0           # half width of copper keep-out along the barrier (4 mm total)

TRACK = 0.25
CLEAR = 0.2
VIA_D, VIA_H = 0.6, 0.3

# ref: (x, y, rotation_deg)
PL = {
    # ---- cable side (x < XB-KEEP)
    "J1": (6.5, 15.0, 270), "F1": (16.5, 12.0, 90), "D1": (16.5, 19.5, 90), "D2": (21.0, 12.0, 90),
    "C1": (22.0, 20.0, 90), "C2": (30.0, 20.0, 90), "C4": (26.5, 20.0, 90),
    "U2": (17.0, 35.0, 0), "C5": (20.5, 29.5, 0), "R1": (23.0, 33.0, 90), "R2": (23.0, 37.5, 90),
    "D3": (15.0, 28.5, 0), "R3": (11.0, 44.0, 0), "JP1": (6.0, 47.0, 0),
    "U1": (16.0, 53.0, 0), "C3": (21.5, 53.0, 90), "C7": (27.0, 48.0, 90),
    # ---- straddling the barrier
    "PS1": (XB - 7.62, 6.0, 0), "U3": (XB, 40.0, 180),
    # ---- floating side: power + MCU
    "C6": (41.0, 48.0, 90), "C8": (40.0, 14.0, 0), "C9": (44.0, 14.0, 0),
    "U4": (52.0, 8.5, 0), "C10": (48.0, 8.5, 90), "C11": (56.0, 8.5, 90), "FB1": (59.5, 8.5, 0),
    "C12": (63.0, 8.5, 90), "C13": (66.0, 8.5, 90),
    "J3": (46.0, 22.0, 0), "J4": (61.24, 22.0, 0), "R4": (65.5, 40.0, 90), "J7": (39.0, 55.0, 0),
    # ---- floating side: analog front-end (right)
    "J2": (91.5, 15.0, 0), "U5": (77.5, 15.0, 180), "R5": (84.0, 15.0, 180), "C14": (76.5, 9.5, 0),
    "U6": (70.5, 22.0, 0), "C18": (70.5, 18.0, 0), "C19": (74.5, 23.5, 90),
    "U7": (70.5, 29.0, 0), "C20": (70.5, 25.5, 0), "R8": (74.5, 29.0, 90), "C21": (77.0, 26.0, 90),
    "R6": (84.0, 26.0, 0), "R7": (84.0, 29.0, 0), "C15": (88.0, 27.5, 90), "C16": (80.5, 26.0, 90),
    "C17": (80.5, 30.5, 90), "R9": (88.5, 33.5, 90), "J5": (95.5, 30.0, 270),
    "U8": (80.0, 37.0, 0), "C22": (85.5, 37.5, 90), "C23": (88.0, 37.5, 90),
    "R10": (74.0, 43.0, 90), "R11": (74.0, 47.5, 90), "C24": (89.0, 46.0, 90), "J6": (95.5, 46.0, 270),
    "U9": (82.0, 63.0, 0), "C25": (86.2, 63.0, 90), "R12": (78.0, 66.0, 0), "R13": (78.0, 68.5, 0),
    "J8": (70.0, 57.0, 0),
    "H1": (3.5, 3.5, 0), "H2": (3.5, 68.5, 0), "H3": (96.5, 68.5, 0), "H4": (96.5, 3.5, 0),
}

RSOK_MOD = """(footprint "RECOM_RSOK_SIP8"
	(version 20260206)
	(generator "gen_pcb.py")
	(layer "F.Cu")
	(descr "RECOM RSOK-Z isolated DC-DC, SIP8 2.54 mm, pin 4 absent. Body 21.8 x 9.2 x 11.1 mm (RSOK-Z datasheet Rev.3-2026). Body offset across the pin row not verified: courtyard is symmetric and generous.")
	(tags "RECOM RSOK SIP8 DCDC isolated")
	(property "Reference" "REF**" (at 8.89 -5.8 0) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))
	(property "Value" "RECOM_RSOK_SIP8" (at 8.89 5.8 0) (layer "F.Fab") (effects (font (size 1 1) (thickness 0.15))))
	(attr through_hole)
	(fp_rect (start -2.01 -4.6) (end 19.79 4.6) (stroke (width 0.1) (type solid)) (fill no) (layer "F.Fab"))
	(fp_rect (start -2.12 -4.71) (end 19.9 4.71) (stroke (width 0.12) (type solid)) (fill no) (layer "F.SilkS"))
	(fp_rect (start -2.5 -5.1) (end 20.28 5.1) (stroke (width 0.05) (type solid)) (fill no) (layer "F.CrtYd"))
	(fp_text user "IN" (at 2.54 -3.3 0) (layer "F.SilkS") (effects (font (size 0.8 0.8) (thickness 0.12))))
	(fp_text user "OUT (ISO)" (at 15.24 -3.3 0) (layer "F.SilkS") (effects (font (size 0.8 0.8) (thickness 0.12))))
%s)
"""


def write_rsok(outdir):
    pads = []
    for n in (1, 2, 3, 5, 6, 7, 8):
        shape = "rect" if n == 1 else "circle"
        pads.append('\t(pad "%d" thru_hole %s (at %.2f 0) (size 1.8 1.8) (drill 1) (layers "*.Cu" "*.Mask") (remove_unused_layers no))\n'
                    % (n, shape, (n - 1) * 2.54))
    d = os.path.join(outdir, "phase1.pretty")
    os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, "RECOM_RSOK_SIP8.kicad_mod"), "w") as f:
        f.write(RSOK_MOD % "".join(pads))
    return d


def mm(x, y):
    return pcbnew.VECTOR2I_MM(OX + x, OY + y)


def add_seg(board, layer, x1, y1, x2, y2, width=0.1):
    s = pcbnew.PCB_SHAPE(board)
    s.SetShape(pcbnew.SHAPE_T_SEGMENT)
    s.SetLayer(layer)
    s.SetStart(mm(x1, y1))
    s.SetEnd(mm(x2, y2))
    s.SetWidth(pcbnew.FromMM(width))
    board.Add(s)


def add_rect(board, layer, x1, y1, x2, y2, width=0.1):
    for a, b in (((x1, y1), (x2, y1)), ((x2, y1), (x2, y2)), ((x2, y2), (x1, y2)), ((x1, y2), (x1, y1))):
        add_seg(board, layer, a[0], a[1], b[0], b[1], width)


def add_text(board, text, x, y, size=1.0, layer=pcbnew.F_SilkS, angle=0, bold=False):
    t = pcbnew.PCB_TEXT(board)
    t.SetText(text)
    t.SetPosition(mm(x, y))
    t.SetLayer(layer)
    t.SetTextSize(pcbnew.VECTOR2I_MM(size, size))
    t.SetTextThickness(pcbnew.FromMM(size * (0.2 if bold else 0.15)))
    if angle:
        t.SetTextAngleDegrees(angle)
    board.Add(t)


def poly(zone, pts):
    ol = zone.Outline()
    ol.NewOutline()
    for x, y in pts:
        ol.Append(pcbnew.FromMM(OX + x), pcbnew.FromMM(OY + y))


def add_zone(board, net, layer, pts, priority=0, solid=False, clearance=0.3):
    z = pcbnew.ZONE(board)
    z.SetLayer(layer)
    if net:
        z.SetNet(net)
    poly(z, pts)
    z.SetAssignedPriority(priority)
    z.SetLocalClearance(pcbnew.FromMM(clearance))
    z.SetMinThickness(pcbnew.FromMM(0.25))
    if solid:
        z.SetPadConnection(pcbnew.ZONE_CONNECTION_FULL)
    else:
        z.SetPadConnection(pcbnew.ZONE_CONNECTION_THT_THERMAL)
        z.SetThermalReliefGap(pcbnew.FromMM(0.3))
        z.SetThermalReliefSpokeWidth(pcbnew.FromMM(0.4))
    board.Add(z)
    return z


def add_keepout(board, pts, name, layers=(pcbnew.F_Cu, pcbnew.B_Cu), pour=True):
    z = pcbnew.ZONE(board)
    z.SetIsRuleArea(True)
    z.SetZoneName(name)
    ls = pcbnew.LSET()
    for l in layers:
        ls.AddLayer(l)
    z.SetLayerSet(ls)
    z.SetDoNotAllowTracks(True)
    z.SetDoNotAllowVias(True)
    z.SetDoNotAllowZoneFills(pour)
    z.SetDoNotAllowPads(False)
    z.SetDoNotAllowFootprints(False)
    poly(z, pts)
    board.Add(z)
    return z


def track(board, net, pts, layer=pcbnew.F_Cu, width=TRACK, lock=True):
    for (x1, y1), (x2, y2) in zip(pts, pts[1:]):
        t = pcbnew.PCB_TRACK(board)
        t.SetStart(pcbnew.VECTOR2I(int(x1), int(y1)))
        t.SetEnd(pcbnew.VECTOR2I(int(x2), int(y2)))
        t.SetWidth(pcbnew.FromMM(width))
        t.SetLayer(layer)
        t.SetNet(net)
        t.SetLocked(lock)
        board.Add(t)


def via(board, net, x, y, lock=True):
    v = pcbnew.PCB_VIA(board)
    v.SetPosition(pcbnew.VECTOR2I(int(x), int(y)))
    v.SetWidth(pcbnew.FromMM(VIA_D))
    v.SetDrill(pcbnew.FromMM(VIA_H))
    v.SetNet(net)
    v.SetLocked(lock)
    board.Add(v)


def unconnected_nets(netfile):
    """(ref, pin) -> automatic net name for pins the schematic leaves open (from the kicad-cli netlist)."""
    out = {}
    if not os.path.exists(netfile):
        print("warning: %s missing - open pins get no net (schematic parity warnings)" % netfile)
        return out
    import sexpr
    tree = sexpr.parse(open(netfile, encoding="utf-8").read())
    for net in sexpr.walk(tree, "net"):
        name = sexpr.find(net, "name")
        if not name or not str(name[1]).startswith("unconnected-"):
            continue
        for node in sexpr.find_all(net, "node"):
            out[(str(sexpr.find(node, "ref")[1]), str(sexpr.find(node, "pin")[1]))] = str(name[1])
    return out


def build(fpdir, outdir):
    custom = write_rsok(outdir)
    board = pcbnew.NewBoard(os.path.join(outdir, "phase1.kicad_pcb"))
    board.SetCopperLayerCount(2)

    ds = board.GetDesignSettings()
    nc = ds.m_NetSettings.GetDefaultNetclass()
    nc.SetTrackWidth(pcbnew.FromMM(TRACK))
    nc.SetClearance(pcbnew.FromMM(CLEAR))
    nc.SetViaDiameter(pcbnew.FromMM(VIA_D))
    nc.SetViaDrill(pcbnew.FromMM(VIA_H))
    ds.m_TrackMinWidth = pcbnew.FromMM(0.2)
    ds.m_MinClearance = pcbnew.FromMM(0.2)
    ds.m_ViasMinSize = pcbnew.FromMM(0.5)
    ds.m_MinThroughDrill = pcbnew.FromMM(0.3)
    ds.m_CopperEdgeClearance = pcbnew.FromMM(0.4)
    ds.m_HoleToHoleMin = pcbnew.FromMM(0.25)

    tb = board.GetTitleBlock()
    tb.SetTitle(design.TITLE)
    tb.SetRevision(design.REV)
    tb.SetDate(design.DATE)
    tb.SetComment(0, "Generated by hardware/phase1/gen/gen_pcb.py")

    nets = {}
    for name in sorted(design.nets()):
        ni = pcbnew.NETINFO_ITEM(board, "/" + name)
        board.Add(ni)
        nets[name] = ni

    nc_nets = unconnected_nets(os.path.join(os.path.dirname(outdir.rstrip("/")) or ".", "build_logs", "phase1.net"))
    root = str(uid("root"))
    for p in design.P:
        lib, name = p["fp"].split(":")
        path = custom if lib == "phase1" else os.path.join(fpdir, lib + ".pretty")
        fp = pcbnew.FootprintLoad(path, name)
        assert fp is not None, p["fp"]
        fp.SetFPID(pcbnew.LIB_ID(lib, name))
        fp.SetReference(p["ref"])
        fp.SetValue(p["value"])
        fp.SetPath(pcbnew.KIID_PATH("/" + str(uid(p["ref"]))))
        fp.SetSheetname("Root")
        fp.SetSheetfile("phase1.kicad_sch")
        if p["props"].get("DNP") == "yes":
            fp.SetDNP(True)
        x, y, rot = PL[p["ref"]]
        fp.SetPosition(mm(x, y))
        fp.SetOrientationDegrees(rot)
        for pad in fp.Pads():
            num = pad.GetNumber()
            n = p["pins"].get(num)
            if n:
                pad.SetNet(nets[n])
            elif (p["ref"], num) in nc_nets:
                # pins left open get KiCad's automatic "unconnected-(...)" net in the schematic netlist
                ni = pcbnew.NETINFO_ITEM(board, nc_nets[(p["ref"], num)])
                board.Add(ni)
                pad.SetNet(ni)
        for k, v in p["props"].items():
            if k != "DNP":
                fp.SetField(k, v)
                fp.GetField(k).SetVisible(False)
        fp.Reference().SetTextSize(pcbnew.VECTOR2I_MM(0.8, 0.8))
        fp.Reference().SetTextThickness(pcbnew.FromMM(0.12))
        board.Add(fp)
    del root

    # ---- outline, barrier slot, keep-out
    E = pcbnew.Edge_Cuts
    add_rect(board, E, 0, 0, W, H)
    add_rect(board, E, XB - 0.75, 14.5, XB + 0.75, 32.5)      # slot between PS1 and U3
    add_rect(board, E, XB - 0.75, 48.0, XB + 0.75, 64.0)      # slot below U3
    add_keepout(board, [(XB - KEEP, 0), (XB + KEEP, 0), (XB + KEEP, H), (XB - KEEP, H)], "ISOLATION")

    # ---- glass input: hand-routed, guarded
    fpd = {f.GetReference(): f for f in board.GetFootprints()}

    def pad(ref, num):
        return fpd[ref].FindPadByNumber(num).GetPosition()

    u5_1, u5_2, u5_4 = pad("U5", "1"), pad("U5", "2"), pad("U5", "4")
    r5_1, r5_2 = pad("R5", "1"), pad("R5", "2")
    j2_1 = pad("J2", "1")
    track(board, nets["GLASS_IN"], [(u5_1.x, u5_1.y), (r5_2.x - pcbnew.FromMM(1.0), u5_1.y), (r5_2.x, r5_2.y)])
    track(board, nets["GLASS"], [(r5_1.x, r5_1.y), (j2_1.x, j2_1.y)])
    # guard: U5 pin 4 (OUT) -> pin 2 (GRD) around the outside of pin 3
    gx = u5_4.x + pcbnew.FromMM(1.6)
    track(board, nets["GUARD"], [(u5_4.x, u5_4.y), (gx, u5_4.y), (gx, u5_2.y), (u5_2.x, u5_2.y)])
    # guard via into the bottom guard plane
    via(board, nets["GUARD"], gx, (u5_4.y + u5_2.y) // 2)

    # BNC shield pads (all VBIAS): tie together around the outside of the guarded area
    sh = sorted((p.GetPosition() for p in fpd["J2"].Pads() if p.GetNumber() == "2"), key=lambda v: (v.y, v.x))
    tl, tr, bl, br = sh[0], sh[1], sh[2], sh[3]
    track(board, nets["VBIAS"], [(tl.x, tl.y), (tr.x, tr.y), (br.x, br.y), (bl.x, bl.y)], width=0.4)

    # SHT40 (DFN, 0.8 mm pitch): fixed fan-out stubs, the autorouter cannot enter between its pads
    for num, dx, dy in (("1", -1, -1), ("2", -1, 1), ("3", 1, 1), ("4", 1, -1)):
        c = pad("U9", num)
        net = fpd["U9"].FindPadByNumber(num).GetNet()
        x1 = c.x + dx * pcbnew.FromMM(0.9)
        track(board, net, [(c.x, c.y), (x1, c.y), (x1 + dx * pcbnew.FromMM(0.6), c.y + dy * pcbnew.FromMM(0.6))], width=0.2)

    # guard zones (top + bottom) around U5 pin1, R5, the BNC centre pin
    to = lambda v: (pcbnew.ToMM(v.x) - OX, pcbnew.ToMM(v.y) - OY)  # noqa: E731
    ux, uy = to(u5_1)
    jx, jy = to(j2_1)
    gpts = [(ux - 0.8, uy - 1.85), (ux + 1.2, uy - 1.85), (ux + 1.2, jy - 2.0), (jx + 2.0, jy - 2.0),
            (jx + 2.0, uy + 2.4), (ux - 0.8, uy + 2.4)]
    add_zone(board, nets["GUARD"], pcbnew.F_Cu, gpts, priority=10, solid=True, clearance=0.4)
    add_zone(board, nets["GUARD"], pcbnew.B_Cu, gpts, priority=10, solid=True, clearance=0.4)
    # temporary keep-out so the autorouter keeps other nets out of the guarded area (removed after routing)
    add_keepout(board, gpts, "GUARD_TMP", pour=False)

    # ---- ground pours: cable side GNDC, floating side GND (both layers)
    for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
        add_zone(board, nets["GNDC"], layer, [(0.5, 0.5), (XB - KEEP, 0.5), (XB - KEEP, H - 0.5), (0.5, H - 0.5)])
        add_zone(board, nets["GND"], layer, [(XB + KEEP, 0.5), (W - 0.5, 0.5), (W - 0.5, H - 0.5), (XB + KEEP, H - 0.5)])

    # ---- silkscreen
    S = pcbnew.F_SilkS
    j1 = [to(pad("J1", str(i))) for i in range(1, 5)]
    for (x, y), lab in zip(j1, ("V+", "V-", "A", "B")):
        add_text(board, lab, x + 6.3, y, 1.2, bold=True)
    add_text(board, "9-30V / RS485", 6.5, 37.5, 0.9)
    add_text(board, "TERM", 6.0, 52.0, 0.8)
    add_text(board, "CABLE SIDE (GNDC)", 14.0, 66.5, 0.9)
    add_text(board, "ISOLATED SIDE (GND)", 53.6, 66.0, 0.9)
    for y in list(range(13, 32, 3)) + list(range(50, int(H) - 1, 3)):
        add_seg(board, S, XB - 2.4, y, XB - 2.4, y + 1.5, 0.15)
        add_seg(board, S, XB + 2.4, y, XB + 2.4, y + 1.5, 0.15)
    add_text(board, "ISOLATION BARRIER - NO COPPER", XB - 1.4, 56.0, 0.8, angle=90)
    add_text(board, "NUCLEO-G031K8  (remove D2-GND jumper)", 53.6, 18.6, 0.8)
    add_text(board, "CN3", 46.0, 61.5, 0.9, bold=True)
    add_text(board, "CN4", 61.24, 61.5, 0.9, bold=True)
    add_text(board, "pin1", 43.0, 22.0, 0.8)
    add_text(board, "pin1", 64.3, 22.0, 0.8)
    add_text(board, "pH", 91.5, 6.2, 1.5, bold=True)
    add_text(board, "PT1000", 95.0, 53.5, 0.8)
    add_text(board, "SOL GND", 95.0, 37.5, 0.8)
    add_text(board, "3V3 PA0 PA1 GND", 41.4, 58.8, 0.8, angle=270)
    add_text(board, "3V3 GND SCL SDA", 70.0, 66.8, 0.8)
    add_text(board, "pH-Sensor Phase-1 Carrier rev %s  %s" % (design.REV, design.DATE), 76.0, 70.4, 0.9)
    add_text(board, "GUARD: clean + coat", 87.0, 21.3, 0.8)

    r = fpd["PS1"].Reference()
    r.SetPosition(mm(XB - 7.62 - 3.2, 1.6))
    board.Save(os.path.join(outdir, "phase1.kicad_pcb"))
    print("footprints:", len(board.GetFootprints()), "nets:", len(nets))


if __name__ == "__main__":
    build(sys.argv[1], sys.argv[2])
