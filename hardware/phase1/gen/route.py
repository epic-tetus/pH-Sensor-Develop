"""Autorouting glue (run with KiCad's Python).
  route.py export <board.kicad_pcb> <out.dsn>   Specctra DSN for Freerouting
  route.py import <board.kicad_pcb> <in.ses>    import routes, drop temporary keep-outs, fill zones, save
"""
import sys

import pcbnew

mode, pcb, f = sys.argv[1], sys.argv[2], sys.argv[3]
board = pcbnew.LoadBoard(pcb)
if mode == "export":
    # copper pours are added back by the board file itself: hide them so the router connects every pad with tracks
    for z in list(board.Zones()):
        if not z.GetIsRuleArea():
            board.Remove(z)
    ok = pcbnew.ExportSpecctraDSN(board, f)
    print("DSN export:", ok)
    sys.exit(0 if ok else 1)

ok = pcbnew.ImportSpecctraSES(board, f)
print("SES import:", ok)
if not ok:
    sys.exit(1)
for z in list(board.Zones()):
    if z.GetIsRuleArea() and z.GetZoneName().endswith("_TMP"):
        board.Remove(z)
pcbnew.ZONE_FILLER(board).Fill(board.Zones())
board.Save(pcb)
