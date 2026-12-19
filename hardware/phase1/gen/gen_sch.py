"""Generate phase1.kicad_sch + phase1.kicad_sym + library tables from design.py.

Each pin gets a net label (or a no-connect flag) at its connection point, so connectivity is exact
without drawing wires. Parts are flowed into one framed area per functional block.
Run with any Python 3: python3 gen_sch.py <kicad SharedSupport/symbols dir> <out dir>
"""
import os
import sys
import uuid

import design
from sexpr import Q, dump, find, find_all, parse, walk

NS = uuid.UUID("6b1e1f5e-8f39-4d7a-9a0e-5f2b7c3d9e01")
G = 2.54
FONT = 1.27


def uid(s):
    return Q(str(uuid.uuid5(NS, s)))


def snap(v, g=G):
    return round(v / g) * g


def effects(size=FONT, justify=None, hide=False, bold=False):
    font = ["font", ["size", size, size]]
    if bold:
        font.append(["bold", "yes"])
    e = ["effects", font]
    if justify:
        e.append(["justify"] + justify.split())
    return e


def prop(name, value, x, y, ang=0, hide=False, size=FONT):
    p = ["property", Q(name), Q(value), ["at", x, y, ang]]
    if hide:
        p.append(["hide", "yes"])
    p += [["show_name", "no"], ["do_not_autoplace", "no"], effects(size)]
    return p


# ---------------------------------------------------------------- symbol libraries
class StockLibs:
    def __init__(self, root):
        self.root = root
        self.cache = {}

    def get(self, lib_id):
        lib, name = lib_id.split(":")
        if lib not in self.cache:
            with open(os.path.join(self.root, lib + ".kicad_sym")) as f:
                self.cache[lib] = parse(f.read())[0]
        for s in find_all(self.cache[lib], "symbol"):
            if s[1] == name:
                assert find(s, "extends") is None, "derived symbol not supported: " + lib_id
                node = [x for x in s]
                node[1] = Q(lib_id)
                return node
        raise KeyError(lib_id)


def custom_symbol(name, spec):
    left, right = spec.get("left", []), spec.get("right", [])
    top, bottom = spec.get("top", []), spec.get("bottom", [])
    rows = max(len(left), len(right), 1)
    cols = max(len(top), len(bottom), 1)
    namelen = max([len(p[1]) for p in left] + [0]) + max([len(p[1]) for p in right] + [0])
    half_w = max(snap((namelen * 0.75 * FONT + 3) / 2 + 1.27), snap((cols + 1) * G / 2), 2 * G)
    y_top = snap((rows - 1) * G / 2 + 0.01) if rows > 1 else 0
    half_h_top = y_top + G
    half_h_bot = (rows - 1) * G - y_top + G
    pins = []

    def pin(p, x, y, ang):
        num, pname, ptype = p
        style = "line"
        pins.append(["pin", ptype, style, ["at", x, y, ang], ["length", G],
                     ["name", Q(pname), effects()], ["number", Q(num), effects()]])

    for i, p in enumerate(left):
        pin(p, -half_w - G, y_top - i * G, 0)
    for i, p in enumerate(right):
        pin(p, half_w + G, y_top - i * G, 180)
    for i, p in enumerate(top):
        x = snap(-(len(top) - 1) * G / 2) + i * G * 2 if len(top) > 1 else 0
        pin(p, x, half_h_top + G, 270)
    for i, p in enumerate(bottom):
        x = snap(-(len(bottom) - 1) * G) + i * G * 2 if len(bottom) > 1 else 0
        pin(p, x, -half_h_bot - G, 90)
    full = "phase1:" + name
    return ["symbol", Q(full), ["pin_names", ["offset", 0.508]],
            ["exclude_from_sim", "no"], ["in_bom", "yes"], ["on_board", "yes"],
            prop("Reference", "U", 0, half_h_top + 1.5 * G),
            prop("Value", name, 0, -half_h_bot - 1.5 * G),
            prop("Footprint", "", 0, 0, hide=True),
            prop("Datasheet", "", 0, 0, hide=True),
            prop("Description", spec.get("desc", ""), 0, 0, hide=True),
            ["symbol", Q(name + "_0_1"),
             ["rectangle", ["start", -half_w, half_h_top], ["end", half_w, -half_h_bot],
              ["stroke", ["width", 0.254], ["type", "default"]], ["fill", ["type", "background"]]]],
            ["symbol", Q(name + "_1_1")] + pins,
            ["embedded_fonts", "no"]]


def sym_pins(sym):
    out = {}
    for p in walk(sym, "pin"):
        if len(p) > 3 and isinstance(p[3], list) and p[3][0] == "at":
            num = find(p, "number")[1]
            at = p[3]
            out.setdefault(str(num), (float(at[1]), float(at[2]), int(float(at[3]) if len(at) > 3 else 0)))
    return out


def sym_bbox(sym):
    xs, ys = [], []
    for key in ("xy", "start", "end", "center"):
        for n in walk(sym, key):
            try:
                xs.append(float(n[1]))
                ys.append(float(n[2]))
            except (ValueError, IndexError):
                pass
    for (x, y, _a) in sym_pins(sym).values():
        xs.append(x)
        ys.append(y)
    if not xs:
        return -G, -G, G, G
    return min(xs), min(ys), max(xs), max(ys)


def sym_prop_at(sym, name):
    for p in find_all(sym, "property"):
        if p[1] == name:
            at = find(p, "at")
            return float(at[1]), float(at[2])
    return 0.0, 0.0


# ---------------------------------------------------------------- schematic
LABEL_ANG = {0: 180, 180: 0, 90: 270, 270: 90}
LABEL_JUST = {0: "left bottom", 180: "right bottom", 90: "left bottom", 270: "right bottom"}


def label_len(net):
    return len(net) * FONT * 0.72 + 2.0


def build(symdir, outdir):
    libs = StockLibs(symdir)
    lib_symbols = {}
    for name, spec in design.SYMBOLS.items():
        lib_symbols["phase1:" + name] = custom_symbol(name, spec)
    for p in design.P:
        if p["sym"] not in lib_symbols:
            lib_symbols[p["sym"]] = libs.get(p["sym"])
    lib_symbols["power:PWR_FLAG"] = libs.get("power:PWR_FLAG")

    root = uid("root")
    items = []
    texts = []

    # block regions on A2 (594 x 420): 3 columns x 3 rows
    blocks = []
    for p in design.P:
        if p["block"] not in blocks:
            blocks.append(p["block"])
    blocks.append("10 Power flags")
    col_w, row_h, x0, y0 = 188.0, 118.0, 12.7, 17.78
    regions = {}
    for i, b in enumerate(blocks[:9]):
        cx, cy = i % 3, i // 3
        regions[b] = (x0 + cx * (col_w + 5.08), y0 + cy * (row_h + 7.62))
    # mechanical + power flags share the last cell
    regions["10 Power flags"] = (regions[blocks[8]][0], regions[blocks[8]][1] + 40)

    cursor = {}
    placed = {}

    def place(block, w, h):
        rx, ry = regions[block]
        cx, cy, rowh = cursor.get(block, (rx + 5.08, ry + 12.7, 0))
        if cx + w > rx + col_w - 2.54:
            cx, cy, rowh = rx + 5.08, cy + rowh + 7.62, 0
        pos = (cx, cy)
        cursor[block] = (cx + w, cy, max(rowh, h))
        return pos

    for b in blocks[:9]:
        rx, ry = regions[b]
        texts.append(["rectangle", ["start", rx, ry], ["end", rx + col_w, ry + row_h],
                      ["stroke", ["width", 0.254], ["type", "dash"]], ["fill", ["type", "none"]],
                      ["uuid", uid("rect" + b)]])
        texts.append(["text", Q(b), ["exclude_from_sim", "no"], ["at", rx + 2.54, ry + 6.35, 0],
                      effects(2.54, "left bottom", bold=True), ["uuid", uid("title" + b)]])

    def emit_symbol(ref, lib_id, value, fp, pins_nets, block, props, key):
        sym = lib_symbols[lib_id]
        x1, y1, x2, y2 = sym_bbox(sym)
        pins = sym_pins(sym)
        lmax_l = max([label_len(n) for pn, n in pins_nets.items() if n and pins[pn][2] == 0] + [0])
        lmax_r = max([label_len(n) for pn, n in pins_nets.items() if n and pins[pn][2] == 180] + [0])
        lmax_t = max([label_len(n) for pn, n in pins_nets.items() if n and pins[pn][2] == 270] + [0])
        lmax_b = max([label_len(n) for pn, n in pins_nets.items() if n and pins[pn][2] == 90] + [0])
        w = (x2 - x1) + lmax_l + lmax_r + 12.7
        h = (y2 - y1) + lmax_t + lmax_b + 10.16
        cx, cy = place(block, w, h)
        X = snap(cx + lmax_l - x1 + 2.54)
        Y = snap(cy + lmax_t + y2 + 2.54)
        rx_, ry_ = sym_prop_at(sym, "Reference")
        vx_, vy_ = sym_prop_at(sym, "Value")
        node = ["symbol", ["lib_id", Q(lib_id)], ["at", X, Y, 0], ["unit", 1], ["body_style", 1],
                ["exclude_from_sim", "no"], ["in_bom", "no" if ref.startswith("#") or lib_id.startswith("Mechanical:") else "yes"],
                ["on_board", "no" if ref.startswith("#") else "yes"], ["in_pos_files", "yes"],
                ["dnp", "yes" if props.get("DNP") == "yes" else "no"], ["uuid", uid(key)],
                prop("Reference", ref, X + rx_, Y - ry_, hide=ref.startswith("#")),
                prop("Value", value, X + vx_, Y - vy_),
                prop("Footprint", fp, X, Y, hide=True),
                prop("Datasheet", "", X, Y, hide=True),
                prop("Description", "", X, Y, hide=True)]
        for k, v in props.items():
            if k != "DNP":
                node.append(prop(k, v, X, Y, hide=True))
        for pn in sorted(pins, key=lambda s: (len(s), s)):
            node.append(["pin", Q(pn), ["uuid", uid(key + "pin" + pn)]])
        node.append(["instances", ["project", Q("phase1"), ["path", Q("/" + root), ["reference", Q(ref)], ["unit", 1]]]])
        items.append(node)
        for pn, (px, py, pa) in pins.items():
            ax, ay = round(X + px, 4), round(Y - py, 4)
            net = pins_nets.get(pn)
            if net:
                la = LABEL_ANG[pa % 360]
                items.append(["label", Q(net), ["at", ax, ay, la],
                              ["effects", ["font", ["size", FONT, FONT]], ["justify"] + LABEL_JUST[la].split()],
                              ["uuid", uid(key + "lbl" + pn)]])
            else:
                items.append(["no_connect", ["at", ax, ay], ["uuid", uid(key + "nc" + pn)]])
        placed[ref] = (X, Y)

    for p in design.P:
        pins_nets = dict(p["pins"])
        sym = lib_symbols[p["sym"]]
        for pn in sym_pins(sym):
            pins_nets.setdefault(pn, None)
        if not p["pins"] and p["sym"] == "Mechanical:MountingHole":
            pins_nets = {}
        emit_symbol(p["ref"], p["sym"], p["value"], p["fp"], pins_nets, p["block"], p["props"], p["ref"])

    for i, n in enumerate(design.POWER_FLAGS):
        emit_symbol("#FLG%02d" % (i + 1), "power:PWR_FLAG", "PWR_FLAG", "", {"1": n}, "10 Power flags", {},
                    "flag" + n)

    tb = ["title_block", ["title", Q(design.TITLE)], ["date", Q(design.DATE)], ["rev", Q(design.REV)],
          ["company", Q("pH-Sensor-Develop")],
          ["comment", 1, Q("Generated by hardware/phase1/gen/gen_sch.py from design.py - edit design.py, not this file")],
          ["comment", 2, Q("Pinouts checked against manufacturer datasheets (see design.py header)")],
          ["comment", 3, Q("Cable side ground = GNDC, floating side ground = GND (isolation barrier)")]]

    sch = ["kicad_sch", ["version", 20260306], ["generator", Q("eeschema")], ["generator_version", Q("10.0")],
           ["uuid", root], ["paper", Q("A2")], tb,
           ["lib_symbols"] + list(lib_symbols.values())] + texts + items + [
        ["sheet_instances", ["path", Q("/"), ["page", Q("1")]]], ["embedded_fonts", "no"]]

    os.makedirs(outdir, exist_ok=True)
    with open(os.path.join(outdir, "phase1.kicad_sch"), "w") as f:
        f.write(dump(sch) + "\n")

    lib = ["kicad_symbol_lib", ["version", 20251024], ["generator", Q("gen_sch.py")], ["generator_version", Q("10.0")]]
    for name, spec in design.SYMBOLS.items():
        s = custom_symbol(name, spec)
        s[1] = Q(name)
        lib.append(s)
    with open(os.path.join(outdir, "phase1.kicad_sym"), "w") as f:
        f.write(dump(lib) + "\n")
    with open(os.path.join(outdir, "sym-lib-table"), "w") as f:
        f.write('(sym_lib_table\n\t(version 7)\n\t(lib (name "phase1")(type "KiCad")(uri "${KIPRJMOD}/phase1.kicad_sym")'
                '(options "")(descr "Phase-1 custom symbols"))\n)\n')
    with open(os.path.join(outdir, "fp-lib-table"), "w") as f:
        f.write('(fp_lib_table\n\t(version 7)\n\t(lib (name "phase1")(type "KiCad")(uri "${KIPRJMOD}/phase1.pretty")'
                '(options "")(descr "Phase-1 custom footprints"))\n)\n')
    print("schematic: %d parts, %d labels/no-connects" % (len(placed), len([i for i in items if i[0] != "symbol"])))


if __name__ == "__main__":
    build(sys.argv[1], sys.argv[2])
