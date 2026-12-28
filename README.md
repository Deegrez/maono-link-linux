# Maono Link Linux

An independent Linux desktop controller for Maono USB microphones. Adjust microphone settings over HID, listen through the physical input, or route a processed mono signal into OBS and calls through PipeWire.

**1.0.0 · Linux x86-64** · [Downloads](downloads/1.0.0) · [USB protocol](docs/protocol.md) · [Device catalog](docs/devices.md)

![Advanced view with hardware noise reduction, compressor and limiter. Demo values.](docs/dynamics.png)

## Which microphones work?

Check the USB ID with `lsusb -d 352f:`. Retail names overlap. Only one physical microphone has been tested by the project owner.

| USB ID | Microphone | Evidence and scope |
|---|---|---|
| `352f:0101` | DM30 with RGB lighting, shown as DM30 RGB | **Hardware tested** on Linux Mint. Firmware 1.2.9 and DSP 7.2.0. HID access, lighting, EQ readback, a basic EQ gain change and hardware noise control confirmed. Seven-band writes still need a separate device report. |
| `352f:0106` | DM30 RGB variant | **Expected, untested.** Tone, base gain, compressor, limiter, lighting and legacy EQ selection. No seven-band editor or hardware noise switch enabled. |
| `352f:0104` | PD200X | **Expected, untested.** Same control groups as 0106 with a different lighting range. |
| `352f:0100` | PD400X | **Expected, untested.** Tone, base gain, compressor and limiter. No lighting or hardware EQ editor in this client. |
| [27 further IDs](docs/devices.md) | Wave receivers, PD wireless, DGM20W, DM40 Live and others | **Identification only.** No model-specific HID writes. PC filters require a working capture source. |

These reports describe controls tested during development. The 1.0.0 packages were checked offline. Please report your USB ID, firmware, distro, and which controls survived a fresh read. Remove serial numbers and personal paths before sharing diagnostics.

## Install

Download one build from the download folder. Quit any old instance from the tray first. Verify downloaded files against SHA256SUMS. Both builds require a recent x86-64 Linux system with glibc 2.38+, compatible libstdc++, GTK 3, X11 or XWayland, Cairo, ALSA tools, PulseAudio client libraries and a working PipeWire session with its filter-chain and SPA modules. SpeexDSP and the voice plugin are included. No EasyEffects setup is required.

### Debian, Ubuntu and Mint

```bash
sudo apt install ./maono-link-linux_1.0.0_amd64.deb
maono-link-linux --probe
maono-link-linux
```

The DEB installs the launcher and a udev rule. Reconnect the microphone if access is missing.

### Other distributions

```bash
chmod +x Maono-Link-Linux-1.0.0-x86_64.AppImage
./Maono-Link-Linux-1.0.0-x86_64.AppImage --probe
./Maono-Link-Linux-1.0.0-x86_64.AppImage
```

This experimental Type 1 AppImage uses an ISO 9660 payload and a small extract-and-run launcher. No FUSE mount is needed. It requires an executable temporary directory. If your system blocks execution there, use `--appimage-extract` in a fresh directory, then run `./squashfs-root/AppRun`. Host libraries still apply. The AppImage does not install udev rules or enable automatic startup.

If HID access is missing, review [the four-device rule](packaging/70-maono-link-linux.rules) and run the following from the source checkout. Unplug and reconnect the device in your active desktop session.

```bash
sudo install -Dm644 packaging/70-maono-link-linux.rules /etc/udev/rules.d/70-maono-link-linux.rules
sudo udevadm control --reload-rules
```

Run the application as your normal user. Check `access_rw=1` in the probe. The rule indicator checks the packaged location only.

## First recording

1. Select the physical microphone on the left. Microphone gain changes ALSA capture level. Headphone volume controls the jack on the mic.
2. Use **Basic** for Tone and lighting. Open **Advanced** for model-specific controls. Read the current values before editing. **Apply audio** writes changed dynamics settings and verifies each by reading it back. Interrupted writes can be partial.
3. For hardware-only use, select the physical input in your calling app. For PC filters, enable **Post-processing** and choose **Maono Link Linux** in OBS or your calling app. Avoid capturing both sources simultaneously.
4. Record speech and keyboard noise in **Voice test**. For 0101, compare hardware noise reduction on and off before adding PC suppression. A software mute only affects the virtual input.
5. Use **Quit** in the tray to stop the app. User settings live under `$XDG_CONFIG_HOME/maono-link-linux` or `~/.config/maono-link-linux`.

## Build and test

On Debian 13 amd64, install the runtime dependencies listed in [control](packaging/control) plus build-essential, dpkg-dev, Python 3, libarchive13t64 and libspeexdsp1. Run the following in a clean checkout.

```bash
bash package.sh
python3 protocol/codec.py
(cd release && sha256sum -c SHA256SUMS)
```

The build checks HID descriptors and replies, runs the offline codec suite and compares all 43 Noise packets with the reference set. Output goes to release/. For additional headless tests see [src/BUILD](src/BUILD). The source keeps legacy profile identifiers to read existing settings.

## License

The original code and documentation are available under the [MIT License](LICENSE). Bundled SpeexDSP retains its [BSD-3-Clause license and copyright notices](packaging/SpeexDSP.txt).

This independent project is unaffiliated with Maono. It does not update firmware.
