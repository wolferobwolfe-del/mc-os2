#!/bin/sh
# Build from Git Bash:  sh os2/build.sh [wmake arguments]
cd "$(dirname "$0")" && . ./env.sh && exec wmake -h "$@"
