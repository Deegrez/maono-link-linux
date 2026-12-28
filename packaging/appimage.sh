#!/bin/bash
set -eu
export TMPDIR="$PWD/src/tmp"
mkdir -p "$TMPDIR/AppDir"
cp -r src/dist/usr "$TMPDIR/AppDir/"
cp packaging/maono-link-linux.{svg,desktop} "$TMPDIR/AppDir/"
sed -i 's/^Exec=.*/Exec=AppRun/' "$TMPDIR/AppDir/maono-link-linux.desktop"
printf '%s\n' '#!/bin/sh' 'exec "$(dirname "$0")/usr/bin/maono-link-linux" "$@"' > "$TMPDIR/AppDir/AppRun"
chmod +x "$TMPDIR/AppDir/AppRun"
python3 packaging/iso.py
