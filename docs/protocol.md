# USB HID reference for Maono Link Linux

This document describes the client in this repository. Evidence comes from device observations on 352f:0101, static analysis of desktop and Android clients, and offline packet tests. Only the hardware observations listed in the [compatibility table](../README.md) establish actual device behavior. A PID match alone cannot certify another firmware revision.

## Transport

USB Audio carries samples. ALSA exposes gain, playback and mute. Vendor HID carries separate controls. Resolve the capture card to its USB parent in sysfs and match the hidraw device to that parent. Recheck the VID, PID, report descriptor and path after opening. Ignore stale replies on reconnect. Never assume hidraw0.

On the observed DM30 RGB, interface 03 exposes usage page 0xFF01. ID 0x4B carries 63 bytes plus the ID, both input and output. ID 0x54 has ten payload bytes. ID 1 handles consumer controls. The following format applies only to the 0x4B path. See [models.h](../src/models.h) for matching and readback.

| Offset | Bytes | Meaning |
|---|---|---|
| 0 | 1 | HID report ID 4B |
| 1 | 1 | Marker C4 |
| 2 | 2 | L, bytes from C4 through checksum inclusive |
| 4 | 1 | Zero |
| 5 | 1 | Operation |
| 6 through L−2 | variable | Unsigned little-endian 16-bit words |
| L−1 through L | 2 | Little-endian negative byte sum, modulo 65536 |
| L+1 through 63 | variable | Zero padding on output |

For a 64-byte report p, require odd L in 7…63. Compute `(-sum(p[1:L-1])) & 65535`. The ID, checksum and padding are excluded. This detects some transmission errors and provides no authentication.

| Op | Request words | Verification |
|---|---|---|
| 04 | address | Response repeats address then one value |
| 06 | start, count | Response repeats both then count values |
| 03 | one or more address/value pairs | Read the affected fields again. L = 7 + 4 × number of pairs |

The client polls at 25 ms intervals with a 420 ms deadline per query. A normal write checks the previously displayed value, waits 80 ms, writes 64 bytes, waits 120 ms and reads again. These are implementation timings. Stop on unknown values, changed device identity, a stale snapshot or mismatched readback. A successful write syscall alone does not confirm the value.

## DM30 RGB 352f:0101 register map

Addresses below are hexadecimal. Each address represents one word.

| Address | Field | Representation |
|---|---|---|
| 2023 | Base gain | 0…100, distinct from ALSA gain |
| 2025 | EQ mode | Decimal 4 for three bands, 20 for seven |
| 2026 / 2027 | Compressor enable / threshold | 0 or 1, −80…0 dB |
| 202C / 202D | Limiter enable / threshold | 0 or 1, −40…0 dB |
| 2032 | Tone | 0…3. Preset response curves are unknown |
| 2036 / 2037 / 2038 | Light enable / brightness / index | 0 or 1, 0…100, 0…7 |
| 203A / 203B | Hardware noise enable / strength | 0 or 1, strength 0…40 |

Thresholds use `raw = 2000 + 10 * dB`. Noise uses `raw = 1200 + 10 * strength`. Reject off-grid responses. Observed words at 2039…203D were 17, 0, 1550, 98, 67 in decimal. This means disabled at strength 35. A strength of zero encodes 1200. Disable with the separate flag. Preserve the three surrounding words.

Read lighting as three words starting at 2036. On 0101 the indices represent red, orange, yellow, green, cyan, blue, purple, then a firmware effect. The 0106 mapping starts with the effect. Do not copy color indices across PIDs.

## Native EQ

Read 2025 directly and compare against word 4 (one-based) of the ten-word block at 2022. Require mode 4 or 20. For zero-based j = 0…9 use B = 0x203E + 5j. B is the enable flag, B+2 the frequency in Hz, B+3 the gain encoded as 2000 plus signed tenths of a dB. Preserve B+1 and B+4.

| Mode | Active indices | Frequencies in order |
|---|---|---|
| 4 | 0…2 | 100, 1000, 10000 |
| 20 | 3…9 | 63, 160, 400, 1000, 2500, 6300, 16000 |

Check every frequency, gain and flag, then reread the mode. Accept 1880…2120 on read. Limit edits to ±6 dB on active bands. Compare the entire original snapshot before applying. First send mode plus ten gain pairs, including unchanged inactive gains. On mode changes send mode plus ten enable pairs next. Both reports use L=51. Wait 150 ms before each and 400 ms before full readback. This sequence is not atomic. See [nativeeq.h](../src/nativeeq.h) and [transferCurve](../src/models.h).

## Independent checks

The reference unit responded to operation 06 at 000B and 0010 with three words each, yielding firmware 1.2.9 and DSP 7.2.0. Reading version fields does not retrieve flash contents. No bootloader or firmware update commands are implemented.

The analyzed Windows executable had SHA-256 `81e07ba732858d0dab03b05744faa1e6c39ca829cda597611ed9326f63d4b462`. Functions at 0x140116760 and 0x140117330 construct Noise enable and strength packets. Addresses are build-specific. Other branches reuse register numbers for unrelated purposes. For example, the PD400X EQ range overlaps the DM30 Noise fields. Wireless receivers may represent multiple transmitters. Do not route these packets to a receiver or infer write support from an Android symbol.

Run `python3 protocol/codec.py` without a microphone. The [vectors](../protocol/vectors.json) include computed examples, observed replies and mutually exclusive EQ configurations. Never replay the full set. The codec performs no USB I/O.

## Example reports

Hex bytes through the checksum, before right-padding to 64 bytes. Write examples are test fixtures.

| Action | Bytes |
|---|---|
| fw | `4b c4 0b 00 00 06 0b 00 03 00 1d ff` |
| fw_reply | `4b c4 11 00 00 06 0b 00 03 00 01 00 02 00 09 00 0b ff` |
| dsp | `4b c4 0b 00 00 06 10 00 03 00 18 ff` |
| dsp_reply | `4b c4 11 00 00 06 10 00 03 00 07 00 02 00 00 00 09 ff` |
| read_enable | `4b c4 09 00 00 04 3a 20 d5 fe` |
| read_strength | `4b c4 09 00 00 04 3b 20 d4 fe` |
| reply35 | `4b c4 0b 00 00 04 3b 20 0e 06 be fe` |
| switch0 | `4b c4 0b 00 00 03 3a 20 00 00 d4 fe` |
| switch1 | `4b c4 0b 00 00 03 3a 20 01 00 d3 fe` |
| level35 | `4b c4 0b 00 00 03 3b 20 0e 06 bf fe` |
| light_block | `4b c4 0b 00 00 06 36 20 03 00 d2 fe` |
| mode_block | `4b c4 0b 00 00 06 22 20 0a 00 df fe` |
