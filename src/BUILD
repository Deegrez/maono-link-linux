Build on amd64 Debian 13 or comparable Mint. Install g++ and the shared libraries
listed in the package metadata. In a writable copy of this directory run
mkdir -p tmp dist/usr/{lib/maono-link-linux,bin}
cp -L /usr/lib/x86_64-linux-gnu/libspeexdsp.so.1 dist/usr/lib/maono-link-linux/
bash build
bash cc tests
bash cc check
cp test-client.conf tmp/client.conf
PIPEWIRE_CONFIG_DIR=$PWD/tmp LADSPA_PATH=$PWD/dist/usr/lib/maono-link-linux bash cc graph
The GUI locates voice.so relative to the installed executable.

Test window restoration using simulated GTK state and real GLib timers:
export L=$PWD/dist/usr/lib/maono-link-linux TMPDIR=$PWD/tmp
bash traybuild && LD_LIBRARY_PATH=$L ./tray_test
bash sheetbuild && LD_LIBRARY_PATH=$L ./sheet_test
