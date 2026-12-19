#!/usr/bin/env bash
# Export printable STLs and preview PNGs from ph_enclosure.scad.
# Usage: ./build.sh [-D name=value ...]   (extra args go to every openscad call)
set -euo pipefail
cd "$(dirname "$0")"
OS=${OPENSCAD:-openscad}
mkdir -p stl img
for p in body head cap plug guard; do
  "$OS" --backend Manifold -D "part=\"$p\"" "$@" --export-format binstl -o "stl/$p.stl" ph_enclosure.scad
done
png() { "$OS" --backend Manifold --render --colorscheme Tomorrow --imgsize 1000,1600 --viewall --autocenter --projection o "$@" ph_enclosure.scad; }
png -D 'part="assembly"'  --camera 0,0,0,70,0,30,500 -o img/assembly.png
png -D 'part="section"'   --camera 0,0,0,90,0,180,500 -o img/section_front.png
png -D 'part="section_x"' --camera 0,0,0,90,0,90,500  -o img/section_side.png
echo "done: stl/ img/"
