#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
make build/hne_demo
build/hne_demo --csv > docs/scenarios.csv
sed '/^@@CSV@@$/{
r docs/scenarios.csv
d
}' docs/replay.in > docs/HNE-Replay.html
