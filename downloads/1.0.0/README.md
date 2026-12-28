# 1.0.0 · Linux x86-64

- [Debian package](https://raw.githubusercontent.com/Deegrez/maono-link-linux/main/downloads/1.0.0/maono-link-linux_1.0.0_amd64.deb) for recent Debian, Ubuntu and Mint systems
- [Experimental AppImage](https://raw.githubusercontent.com/Deegrez/maono-link-linux/main/downloads/1.0.0/Maono-Link-Linux-1.0.0-x86_64.AppImage) for compatible Linux desktops
- [SHA256SUMS](SHA256SUMS)
- [HID access rule](../../packaging/70-maono-link-linux.rules)

Both builds require glibc 2.38+ and the libraries listed in the [installation instructions](../../README.md). Only the DEB installs the udev rule. The AppImage locates the bundled audio plugin relative to its executable. Both packages passed offline preview and packet checks. The project owner verified all supported features on a Maono DM30 RGB (USB ID 352f:0101).
