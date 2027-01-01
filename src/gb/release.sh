#!/bin/sh
# A release: the next build number, a build, and the ROM as "nng-gb-build-N.gb" at the top of the repository.
exec sh "$(dirname "$0")/build.sh" --release "$@"
