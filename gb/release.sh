#!/bin/sh
# A release: the next build number, a build, and the ROM as "nng-gb-build-N.gb" next to this folder.
set -e
cd "$(dirname "$0")"
N=$(( $(cat BUILD) + 1 ))
echo $N > BUILD
./build.sh > /tmp/release_build.log 2>&1 || { echo "build $N FAILED, see /tmp/release_build.log"; echo $((N - 1)) > BUILD; exit 1; }
(cd .. && python3 -m tools.texts export > /dev/null)      # the texts, for the user to edit
rm -f ../nng-gb-build-*.gb
cp nng4.gb "../nng-gb-build-$N.gb"
echo "build $N: ../nng-gb-build-$N.gb"
