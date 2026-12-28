#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p release src/tmp
cd src
export TMPDIR="$PWD/tmp"
L=dist/usr/lib/maono-link-linux
D=dist/usr/share/doc/maono-link-linux
P=../packaging
mkdir -p "$L" "$D" dist/usr/bin dist/DEBIAN
cp -L /usr/lib/x86_64-linux-gnu/libspeexdsp.so.1 "$L/"
bash build
bash cc tests
bash cc noise_test >tmp/noise.bin
python3 ../protocol/codec.py
python3 - <<'PY'
import json
v=json.load(open('../protocol/vectors.json'))
assert open('tmp/noise.bin','rb').read()==b''.join(bytes.fromhex(v[k]['hex']) for k in ['level'+str(i) for i in range(41)]+['switch0','switch1'])
PY
install -m644 "$P/control" dist/DEBIAN/
install -m755 "$P/postinst" dist/DEBIAN/
install -Dm644 "$P/70-maono-link-linux.rules" dist/usr/lib/udev/rules.d/70-maono-link-linux.rules
install -Dm644 "$P/maono-link-linux.desktop" dist/usr/share/applications/maono-link-linux.desktop
install -Dm644 "$P/maono-link-linux.svg" dist/usr/share/icons/hicolor/scalable/apps/maono-link-linux.svg
cp "$P/SpeexDSP.txt" "$D/"
cp ../LICENSE "$D/"
mkdir -p "$D/packaging"
cp "$P/SpeexDSP.txt" "$D/packaging/"
cat ../LICENSE "$P/SpeexDSP.txt" > "$D/copyright"
cp ../README.md "$D/"
cp -r ../docs ../protocol "$D/"
dpkg-deb --root-owner-group -b dist ../release/maono-link-linux_1.0.0_amd64.deb
cd ..
bash packaging/appimage.sh
(cd release && sha256sum *.deb *.AppImage > SHA256SUMS)
