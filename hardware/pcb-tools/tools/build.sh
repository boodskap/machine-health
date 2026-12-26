#!/bin/bash
# Builds one board from start to finish:  bash build.sh BOARD_FOLDER [--keep]
#   (no option)  board.py -> schematic -> checks -> board -> routing -> checks -> files and pictures
#   --draft      the same without files and with one quick picture per side: use it while you place the parts
#   --keep       checks, files and pictures only: use it after changing the board by hand in KiCad
# Needs docker and Java 21. Everything else is fetched once into ~/.cache/boodskap-pcb.
set -euo pipefail
main() {
KIT=$(cd "$(dirname "$0")/.." && pwd); SRC=$(cd "$1" && pwd); MODE=${2:-}
IMG=kicad/kicad:9.0.9; CACHE=$HOME/.cache/boodskap-pcb; mkdir -p "$CACHE/3dmodels"
docker info >/dev/null 2>&1 || { (dockerd >/tmp/dockerd.log 2>&1 &); for i in $(seq 20); do docker info >/dev/null 2>&1 && break; sleep 1; done; }
docker image inspect $IMG >/dev/null 2>&1 || docker pull -q $IMG
FR=$CACHE/freerouting-2.1.0.jar
[ -s "$FR" ] || curl -sSfL -o "$FR" https://github.com/freerouting/freerouting/releases/download/v2.1.0/freerouting-2.1.0.jar
# Work on the local disk: the shared folder is slow and can lag
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cp -rL "$KIT/tools" "$KIT/lib" "$W/"; mkdir "$W/board"; cp -rL "$SRC/." "$W/board/"
N=$(sed -n 's/.*Board("\([^"]*\)".*/\1/p' "$W/board/board.py" | head -1); [ -n "$N" ] || { echo "board.py has no Board(\"name\"...)"; exit 1; }
k() { docker run --rm -u 0 -e HOME=/home/kicad -e KICAD9_3DMODEL_DIR=/models -e BOARD_DIR=/w/board -e PYTHONPATH=/w/tools -e PYTHONDONTWRITEBYTECODE=1 -v "$W":/w -v "$CACHE/3dmodels":/models -w /w/board $IMG sh -c "$1"; }
back() { rm -rf "$W/board/build"; cp -r "$W/board/." "$SRC/"; }
if [ "$MODE" != --keep ]; then
  k "python3 board.py schematic && kicad-cli sch erc --severity-all --exit-code-violations --format report -o build/erc.txt $N.kicad_sch >/dev/null || { cat build/erc.txt; exit 1; }"
  echo "Electrical rule check: no errors, no warnings"
  k "kicad-cli sch export netlist --format kicadsexpr -o build/netlist.net $N.kicad_sch >/dev/null && python3 board.py board" 2>&1 | grep -v -E "^$|wxWidgets|memory leak|Debug: Adding" || true
  test -s "$W/board/build/board.dsn"
  # Three tries side by side: one routes ground too, the others leave it to the copper areas
  # (it stops 25 s after the first result, because either is good enough)
  for v in board board2 board3; do (cd "$W/board/build" && exec timeout 240 java -Djava.awt.headless=true -jar "$FR" --gui.enabled=false -de $v.dsn -do $v.ses -mp 60 -mt 1 -da > route_$v.txt 2>&1) & R="${R:-} $!"; done
  for i in $(seq 240); do sleep 1; ls "$W"/board/build/*.ses >/dev/null 2>&1 && break; kill -0 $R 2>/dev/null || break; done
  for i in $(seq 60); do sleep 1; [ -s "$W/board/build/board.ses" ] && [ -s "$W/board/build/board2.ses" ] && [ -s "$W/board/build/board3.ses" ] && break; done; kill $R 2>/dev/null || true; wait $R 2>/dev/null || true
  k "python3 board.py finish" 2>&1 | grep -v -E "^$|memory leak|Debug: Adding"
else
  mkdir -p "$W/board/build"; k "kicad-cli sch erc --severity-all --exit-code-violations --format report -o build/erc.txt $N.kicad_sch >/dev/null || { cat build/erc.txt; exit 1; }"
fi
# 3D models of the standard parts, only the ones in use (KiCad's library, CC-BY-SA 4.0 with an exception for designs)
grep -oE '\$\{KICAD9_3DMODEL_DIR\}/[^"]+' "$W/board/$N.kicad_pcb" | sort -u | sed 's/.*DIR}\///' | while read -r m; do
  for f in "${m%.*}.step"; do [ -s "$CACHE/3dmodels/$f" ] || { mkdir -p "$CACHE/3dmodels/$(dirname "$f")"; curl -sSf -o "$CACHE/3dmodels/$f" "https://gitlab.com/kicad/libraries/kicad-packages3D/-/raw/9.0.0/$f" || echo "No 3D model for $f"; }; done; done
OK=0; k "kicad-cli pcb drc --severity-all --schematic-parity --exit-code-violations --format report -o build/drc.txt $N.kicad_pcb >/dev/null" || OK=1
if [ $OK = 1 ]; then cat "$W/board/build/drc.txt"; else echo "Design rule check: no errors, no warnings, nothing unconnected, board matches schematic"; fi
if [ "$MODE" = --draft ]; then
  k "for s in top bottom; do kicad-cli pcb render --side \$s --background opaque --quality basic -w 1500 --height 1100 --zoom 0.95 -o build/draft_\$s.png $N.kicad_pcb >/dev/null; done"
  mkdir -p "$SRC/draft"; cp "$W/board/build/"{draft_top.png,draft_bottom.png,drc.txt,erc.txt} "$W/board/$N.kicad_pcb" "$W/board/$N.kicad_sch" "$SRC/draft/"; echo "Draft in $SRC/draft"; exit $OK
fi
rm -rf "$W/board/fabrication" "$W/board/images"; mkdir -p "$W/board/fabrication/gerbers" "$W/board/images"
k "kicad-cli pcb export gerbers -l F.Cu,B.Cu,F.Paste,F.Silkscreen,B.Silkscreen,F.Mask,B.Mask,Edge.Cuts --subtract-soldermask --no-protel-ext -o fabrication/gerbers/ $N.kicad_pcb >/dev/null
 kicad-cli pcb export drill --format excellon --excellon-separate-th --generate-map --map-format pdf -o fabrication/gerbers/ $N.kicad_pcb >/dev/null
 kicad-cli pcb export pos --format csv --units mm --exclude-dnp -o build/pos.csv $N.kicad_pcb >/dev/null
 kicad-cli sch export bom --fields 'Reference,Value,Footprint,MPN,Description,\${QUANTITY}' --labels 'Ref,Value,Footprint,MPN,Description,Qty' --group-by 'Value,Footprint,MPN' --exclude-dnp -o build/bom.csv $N.kicad_sch >/dev/null
 kicad-cli pcb export svg --mode-single -l F.Fab,F.Mask,Edge.Cuts --page-size-mode 2 --exclude-drawing-sheet --drill-shape-opt 0 -o build/assembly.svg $N.kicad_pcb >/dev/null
 kicad-cli sch export pdf -o fabrication/${N}_schematic.pdf $N.kicad_sch >/dev/null" & 
k "kicad-cli pcb export step --subst-models --no-dnp --user-origin 150x100mm -f -o $N.step $N.kicad_pcb >/dev/null 2>&1; kicad-cli pcb export stl --subst-models --no-dnp --user-origin 150x100mm -f -o build/$N.stl $N.kicad_pcb >/dev/null 2>&1" &
python3 -c 'import PIL, cairosvg' 2>/dev/null || pip install -q pillow cairosvg
# The flat pictures leave out the two radio boards, so that the board under them can be seen
sed 's/XIAO_nRF52840.step/none.step/; s/Wio-SX1262_FaceDown.step/none.step/' "$W/board/$N.kicad_pcb" > "$W/board/build/bare.kicad_pcb"
# Draws a picture, and again from further away while a corner of the board is cut off
shot() { local out=$1 file=$2 z; shift 2; for z in "$@"; do k "kicad-cli pcb render $VIEW --background transparent --quality high -w 2000 --height 1500 --zoom $z -o build/$out.png $file >/dev/null"; python3 "$KIT/tools/edge.py" "$W/board/build/$out.png" && return; done; echo "PICTURE: $out.png is cut off at the edge"; }
{ VIEW="--side top"; shot top build/bare.kicad_pcb 0.9 0.75 0.6; VIEW="--side bottom"; shot bottom build/bare.kicad_pcb 0.9 0.75 0.6; } &
{ VIEW="--side top --rotate '-50,0,25' --perspective"; shot angle $N.kicad_pcb 0.85 0.7 0.58 0.48; } &
wait
[ ! -f "$W/board/fit.json" ] || python3 -c 'import cadquery, trimesh, manifold3d' 2>/dev/null || pip install -q cadquery trimesh manifold3d
python3 "$KIT/tools/finish_files.py" "$W/board" "$N"
if [ -f "$W/board/fit.json" ]; then python3 "$KIT/tools/fit_check.py" "$W/board" "$N" "$SRC" || OK=1; fi
cp "$W/board/build/"{erc,drc}.txt "$W/board/fabrication/" 2>/dev/null || true
[ $OK = 0 ] && back || { mkdir -p "$SRC"; back; echo "NOT READY: fix the points above"; exit 1; }
echo "Done: $SRC"
}
main "$@"; exit
