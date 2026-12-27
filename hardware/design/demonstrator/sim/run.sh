#!/bin/sh
# Runs every deck and keeps its log. Each takes a few seconds.
cd "$(dirname "$0")" || exit 1
for f in *.cir; do ngspice -b "$f" > "${f%.cir}.log" 2>&1 || echo "FAILED $f"; done
grep -hE '^(CASE|fc|phase|duv|c[0-9]|NOISE|inoise|g10|g1m|f3|cm60|site|..pp)' ./*.log
