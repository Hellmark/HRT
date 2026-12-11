#!/bin/sh
# Regenerates the HRT carrier from generator/design.py, checks it, and writes
# the milling files. Needs KiCad 10 (kicad-cli and its pcbnew Python module),
# numpy, and Inkscape for the pictures.
set -e
cd "$(dirname "$0")/generator"
python3 make_footprints.py
python3 make_pcb.py
python3 fill.py ../kicad/HRT.kicad_pcb          # separate process: filling a fresh board in-process is unreliable
python3 tidy_silk.py ../kicad/HRT.kicad_pcb
python3 make_sch.py
cd ../kicad
kicad-cli sch erc --severity-all --exit-code-violations -o ../erc.txt HRT.kicad_sch
kicad-cli pcb drc --severity-all --schematic-parity --exit-code-violations -o ../drc.txt HRT.kicad_pcb
rm -rf ../gerber && mkdir -p ../gerber
kicad-cli pcb export gerbers --layers F.Cu,B.Cu,Edge.Cuts -o ../gerber/ HRT.kicad_pcb
kicad-cli pcb export drill --format excellon --excellon-units mm --generate-map --map-format pdf -o ../gerber/ HRT.kicad_pcb
kicad-cli sch export pdf -o ../HRT_schematic.pdf HRT.kicad_sch
kicad-cli sch export bom --fields 'Reference,Value,Footprint,${QUANTITY}' --group-by Value,Footprint \
    --exclude-dnp -o ../HRT_BOM.csv HRT.kicad_sch
# Pictures for the README, both seen from the top: the top copper with the labels and part outlines, and the bottom copper alone (labels would sit on its traces)
T=$(mktemp -d)
kicad-cli pcb export svg --layers F.Cu,F.Fab,F.SilkS,Edge.Cuts --mode-single --fit-page-to-board --exclude-drawing-sheet -o "$T/top.svg" HRT.kicad_pcb
kicad-cli pcb export svg --layers B.Cu,Edge.Cuts --mode-single --fit-page-to-board --exclude-drawing-sheet -o "$T/bottom.svg" HRT.kicad_pcb
for s in top bottom; do
    inkscape "$T/$s.svg" --export-type=png --export-width=600 --export-background=white --export-filename="../pcb_$s.png" >/dev/null 2>&1
done
rm -rf "$T"
echo "ERC and DRC clean; milling files in hardware/gerber/"
