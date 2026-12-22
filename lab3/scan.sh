#!/usr/bin/env bash
set -euo pipefail
scanner=aquasec/trivy:0.77.0@sha256:6c905f47039ccead7e05e9c452b9a880e02d5a410d7eb6b70fa71fd9f7f54a36
tmp=$(mktemp -d)
trap 'rm -f "$tmp/image.tar"; rmdir "$tmp"' EXIT
: > trivy.json
docker save -o "$tmp/image.tar" "${IMAGE:?}"
docker run --rm -v "$tmp:/input:ro" -v lab3-trivy:/root/.cache/trivy \
  "$scanner" image --input /input/image.tar --scanners vuln \
  --severity HIGH,CRITICAL --format json > trivy.json
bash lab3/summary.sh trivy.json
