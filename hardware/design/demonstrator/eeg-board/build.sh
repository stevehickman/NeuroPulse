#!/bin/sh
# Rebuilds the schematic, netlist, pictures and parts list, then checks the connections.
set -e
cd "$(dirname "$0")"
python3 make_schematic.py
kicad-cli sch export netlist --format kicadxml -o np-eeg-demo.net.xml np-eeg-demo.kicad_sch
kicad-cli sch export pdf -o np-eeg-demo.pdf np-eeg-demo.kicad_sch > /dev/null
kicad-cli sch export svg -o svg np-eeg-demo.kicad_sch > /dev/null
python3 check_netlist.py --selftest
python3 place.py
kicad-cli pcb export svg --page-size-mode 2 --exclude-drawing-sheet -l F.Cu,F.SilkS,Edge.Cuts,F.Courtyard -o placement.svg np-eeg-demo-placement.kicad_pcb > /dev/null
