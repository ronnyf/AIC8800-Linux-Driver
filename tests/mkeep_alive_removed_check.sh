#!/bin/sh
# #143 review: keep-alive is unimplemented, so no handler, policy,
# vendor command, feature bit, or parser may remain; cfg80211
# rejects unregistered vendor subcommands with -EOPNOTSUPP.
set -eu
if grep -qi "mkeep_alive" "$1" "$2"; then
	echo "mkeep_alive still present in vendor code" >&2; exit 1
fi
if grep -q "aic_vendor_parse" "$3"; then
	echo "aic_vendor_parse still built" >&2; exit 1
fi
test ! -e "$(dirname "$1")/aic_vendor_parse.c"
test ! -e "$(dirname "$1")/aic_vendor_parse.h"
echo "mkeep_alive removal check ok"
