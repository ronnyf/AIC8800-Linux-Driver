#!/bin/sh
# #145 review: DC/DW row must link the armbian aic8800DC source and
# the D80X2 row must state there is no public source.
set -eu
readme=$1
grep -q "armbian/firmware/tree/master/aic8800/USB/aic8800DC" "$readme" \
	|| { echo "DC/DW row does not link armbian aic8800DC" >&2; exit 1; }
grep -q "D80X2.*No public source known" "$readme" \
	|| { echo "D80X2 row does not state no public source is known" >&2; exit 1; }
grep -q "armbian/firmware/tree/master/aic8800/USB/aic8800)" "$readme" \
	|| { echo "base AIC8800 armbian link missing" >&2; exit 1; }
echo "README firmware check ok"
