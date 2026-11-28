#!/usr/bin/env bash
# Lane B for this project: PSP Street, port 10000, root /home/psp/psp-lanes/street.
# Lane A (PSP-1000, port 11000) belongs to the raylib-psp project; never use it here.
#
#   source scripts/env-lane-b.sh
#   scripts/live-capture.sh --port "$PSP_STUDIO_PORT" --root "$PSP_STUDIO_ROOT" ...
#
# Device work still needs the user's approval and the lane lock:
#   export PSP_LANE_OWNER=studio-1
#   /home/psp/raylib-psp/tools/psp-lane.sh --lane b status
#   /home/psp/raylib-psp/tools/psp-lane.sh --lane b lock --purpose "<task>"

export PSPDEV=/home/psp/toolchains/pspdev-street
export PSP_STUDIO_PORT=10000
export PSP_STUDIO_ROOT=/home/psp/psp-lanes/street

# shellcheck source=env-psp.sh
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/env-psp.sh"
