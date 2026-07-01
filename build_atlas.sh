#!/bin/bash

/Applications/Aseprite.app/Contents/MacOS/aseprite -b \
  assets/aseprite_files/*.aseprite \
  --sheet assets/master_atlas.png \
  --data assets/master_atlas.json \
  --format json-array \
  --sheet-pack \
  --extrude=1 \
  --border-padding=2 \
  --shape-padding=2 \
  --sheet-width=2048