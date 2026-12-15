#!/bin/sh
set -e
# Refresh the bundled gettext templates without replacing our INSTALL guide.
AUTOPOINT="autopoint --force" autoreconf --install
if [ -z "$NOCONFIGURE" ]; then
    ./configure "$@"
fi
