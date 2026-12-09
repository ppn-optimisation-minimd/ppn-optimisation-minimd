#!/usr/bin/env bash
# miniMD dont la pression au pas 100 est légèrement altérée (2e-5 relatif)
"$(dirname "$0")/../miniMD/miniMD_openmpi" "$@" | awk '$1 == "100" && NF == 5 { $4 = sprintf("%e", $4 * (1 + 2e-5)) } { print }'
