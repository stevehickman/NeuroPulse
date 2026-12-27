#!/bin/sh
# Writes the fault deck, runs every deck and keeps its log. About ten seconds in all.
cd "$(dirname "$0")" || exit 1
python3 faults.py > faults-hand.log || echo "FAILED faults.py"
for f in *.cir; do
  ngspice -b "$f" > "${f%.cir}.log" 2> notes.tmp || echo "FAILED $f"
  sort -u notes.tmp >> "${f%.cir}.log"; rm notes.tmp            # apart, or the notes land inside the figures
done
python3 contact.py > contact-error.log || echo "FAILED contact.py"
grep -hE '^(CASE|FAULT|bound|fc|phase|duv|c[0-9]|NOISE|inoise|g10|g1m|f3|cm60|site|bias|ref|sense|CONTACT|CHOICE|cut-off|D6|RAMP|atfresh|opens|avmin|avpp|vomax|voend|..pp|vimin)' ./*.log
