"""Compare KiCad's exported schematic netlist with design.py. Exit 1 on any difference.
Usage: python3 check_netlist.py phase1.net
"""
import sys

import design
from sexpr import find, find_all, parse

net = parse(open(sys.argv[1]).read())[0]
got = {}
for n in find_all(find(net, "nets"), "net"):
    name = str(find(n, "name")[1]).lstrip("/")
    nodes = {(str(find(x, "ref")[1]), str(find(x, "pin")[1])) for x in find_all(n, "node")}
    nodes = {x for x in nodes if not x[0].startswith("#")}
    if name.startswith("unconnected-") or name.startswith("Net-("):
        if len(nodes) > 1:
            got["?" + name] = nodes
        continue
    got[name] = nodes

want = {k: set(v) for k, v in design.nets().items()}
bad = 0
for k in sorted(set(want) | set(got)):
    if want.get(k) != got.get(k):
        bad += 1
        print("MISMATCH", k, "want", sorted(want.get(k, [])), "got", sorted(got.get(k, [])))
print("nets compared: %d, mismatches: %d" % (len(want), bad))
sys.exit(1 if bad else 0)
