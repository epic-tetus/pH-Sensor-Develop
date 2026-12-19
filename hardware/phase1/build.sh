#!/bin/bash
# Phase-1 carrier board: regenerate schematic + PCB, route, check, and export fabrication files.
#   ./build.sh place    schematic + ERC + netlist check + placed (unrouted) PCB
#   ./build.sh route    + Freerouting autoroute, zone fill
#   ./build.sh all      + DRC + gerbers/drill/BOM/PDF into fab/   (default)
# Needs KiCad 10 (KICAD_APP) and, for routing, Java 17 + freerouting-1.9.0.jar (FREEROUTING_JAR).
set -euo pipefail
cd "$(dirname "$0")"

KICAD_APP="${KICAD_APP:-$HOME/Applications/KiCad/KiCad.app}"
[ -d "$KICAD_APP" ] || KICAD_APP=/Applications/KiCad/KiCad.app
KCLI="$KICAD_APP/Contents/MacOS/kicad-cli"
KPY="$KICAD_APP/Contents/Frameworks/Python.framework/Versions/Current/bin/python3"
SHARE="$KICAD_APP/Contents/SharedSupport"
JAVA="${JAVA:-$(command -v java || echo /opt/homebrew/opt/openjdk@17/bin/java)}"
FREEROUTING_JAR="${FREEROUTING_JAR:-}"
STAGE="${1:-all}"
OUT=kicad
FAB=fab
LOG=build_logs
mkdir -p "$LOG"
quiet() { grep -v -e Fontconfig -e "traits" || true; }

echo "== schematic"
python3 gen/gen_sch.py "$SHARE/symbols" "$OUT"
"$KCLI" sch erc --severity-all -o "$LOG/erc.rpt" "$OUT/phase1.kicad_sch" 2>&1 | quiet >/dev/null
python3 gen/report.py erc "$LOG/erc.rpt"
"$KCLI" sch export netlist --format kicadsexpr -o "$LOG/phase1.net" "$OUT/phase1.kicad_sch" 2>&1 | quiet >/dev/null
python3 gen/check_netlist.py "$LOG/phase1.net"

echo "== pcb placement"
"$KPY" gen/gen_pcb.py "$SHARE/footprints" "$OUT" 2>&1 | quiet
[ "$STAGE" = place ] && exit 0

echo "== routing"
[ -n "$FREEROUTING_JAR" ] || { echo "set FREEROUTING_JAR=/path/freerouting-1.9.0.jar"; exit 1; }
"$KPY" gen/route.py export "$OUT/phase1.kicad_pcb" "$LOG/phase1.dsn" 2>&1 | quiet
"$JAVA" -jar "$FREEROUTING_JAR" -de "$LOG/phase1.dsn" -do "$LOG/phase1.ses" -mp 40 \
    > "$LOG/freerouting.log" 2>&1 || true
[ -s "$LOG/phase1.ses" ] || { echo "freerouting produced no SES - see $LOG/freerouting.log"; exit 1; }
"$KPY" gen/route.py import "$OUT/phase1.kicad_pcb" "$LOG/phase1.ses" 2>&1 | quiet
[ "$STAGE" = route ] && exit 0

echo "== DRC"
"$KCLI" pcb drc --schematic-parity --severity-all --refill-zones -o "$LOG/drc.rpt" "$OUT/phase1.kicad_pcb" 2>&1 | quiet >/dev/null || true
python3 gen/report.py drc "$LOG/drc.rpt"

echo "== fabrication outputs"
rm -rf "$FAB" && mkdir -p "$FAB/gerber"
"$KCLI" pcb export gerbers --subtract-soldermask --no-protel-ext -l "F.Cu,B.Cu,F.Paste,B.Paste,F.SilkS,B.SilkS,F.Mask,B.Mask,Edge.Cuts" \
    -o "$FAB/gerber/" "$OUT/phase1.kicad_pcb" 2>&1 | quiet >/dev/null
"$KCLI" pcb export drill --format excellon --excellon-separate-th --generate-map --map-format pdf \
    -o "$FAB/gerber/" "$OUT/phase1.kicad_pcb" 2>&1 | quiet >/dev/null
"$KCLI" pcb export pos --format csv --units mm --side front -o "$FAB/phase1-pos.csv" "$OUT/phase1.kicad_pcb" 2>&1 | quiet >/dev/null
"$KCLI" sch export bom --fields "Reference,Value,Footprint,MPN,DNP,\${QUANTITY}" --group-by "Value,Footprint,MPN,DNP" \
    -o "$FAB/phase1-bom.csv" "$OUT/phase1.kicad_sch" 2>&1 | quiet >/dev/null
"$KCLI" sch export pdf -o "$FAB/phase1-schematic.pdf" "$OUT/phase1.kicad_sch" 2>&1 | quiet >/dev/null
"$KCLI" pcb export pdf -l "F.Cu,F.SilkS,Edge.Cuts" --mode-single --scale 0 -o "$FAB/phase1-pcb-top.pdf" "$OUT/phase1.kicad_pcb" 2>&1 | quiet >/dev/null
"$KCLI" pcb export pdf -l "B.Cu,B.SilkS,Edge.Cuts" --mode-single --mirror --scale 0 -o "$FAB/phase1-pcb-bottom.pdf" "$OUT/phase1.kicad_pcb" 2>&1 | quiet >/dev/null
"$KCLI" pcb render --side top --quality high -w 1800 -h 1300 -o "$FAB/phase1-3d-top.png" "$OUT/phase1.kicad_pcb" 2>&1 | quiet >/dev/null || true
(cd "$FAB/gerber" && zip -q -r ../phase1-gerbers.zip .)
ls -1 "$FAB" "$FAB/gerber"
