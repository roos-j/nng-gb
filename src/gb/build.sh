#!/bin/sh
# Builds the ROM: build.py does the work. (On Windows python3 may be there and only lead to a shop, so it is tried first.)
for p in python3 python; do "$p" -c '' 2>/dev/null && exec "$p" "$(dirname "$0")/build.py" "$@"; done
echo "Python 3 is missing"; exit 1
