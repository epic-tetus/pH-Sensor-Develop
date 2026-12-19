"""Summarise a kicad-cli ERC/DRC report. Library-table warnings (environment only) are counted but not listed.
Usage: python3 report.py erc|drc <report file> [--all]
Exit 1 if any error-severity item remains (DRC: also unconnected items).
"""
import collections
import re
import sys

ENV_ONLY = {"lib_symbol_issues", "footprint_link_issues", "lib_footprint_issues", "lib_footprint_mismatch"}

kind, path = sys.argv[1], sys.argv[2]
text = open(path, encoding="utf-8").read()
items = re.findall(r"\n\[(\w+)\]: ([^\n]*)\n\s*([^\n]*)\n((?:\s+@[^\n]*\n?)*)", text)
cnt = collections.Counter(i[0] for i in items)
errors = 0
shown = 0
for key, msg, sev, where in items:
    if key in ENV_ONLY:
        continue
    is_err = "error" in sev
    if is_err or key == "unconnected_items":
        errors += 1
    if shown < 60 and (is_err or "--all" in sys.argv or key in ("unconnected_items", "courtyards_overlap", "net_conflict",
                                                                  "footprint_symbol_mismatch", "missing_footprint",
                                                                  "extra_footprint", "items_not_allowed")):
        shown += 1
        locs = " | ".join(l.strip() for l in where.strip().splitlines())
        print("  [%s] %s (%s) %s" % (key, msg, sev.split(";")[-1].strip(), locs[:160]))
summary = ", ".join("%s=%d" % (k, v) for k, v in sorted(cnt.items()) if k not in ENV_ONLY)
env = sum(v for k, v in cnt.items() if k in ENV_ONLY)
print("%s: %s  (library-table warnings ignored: %d)  errors/unconnected: %d" % (kind.upper(), summary or "clean", env, errors))
sys.exit(1 if errors else 0)
