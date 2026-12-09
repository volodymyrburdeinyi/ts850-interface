# TS-850 interface

![The TS-850S's rear-panel connectors and RF tap go to the box, which serves a PC over USB and Ethernet and can run a WSPR beacon on its own](images/overview.svg)

An interface box for the Kenwood TS-850S. It gives a PC rig control, audio
both ways, PTT and CW keying over USB and Ethernet, and an SDR panadapter that
speaks openHPSDR Protocol 1. It also runs a standalone WSPR beacon, keying the
radio on its own schedule with no PC connected.

The box is a shield on a Nucleo-H743ZI2 and connects to the radio's own
connectors. Nothing needs a driver on Linux, macOS or Windows, and nothing
sits between the box and your programs: no virtual audio cables, no virtual
serial ports, no CAT splitter.

**The dial stays in step without them.** A TCI client follows the radio both
ways: turn the knob and the client moves, tune the client and the radio
moves. An openHPSDR Protocol 1 client (Quisk, SparkSDR on Protocol 1) tunes
the radio too, but that protocol cannot tell it when the knob moves: after
a turn of the knob its frequency label stays put, though the waterfall
always shows the radio's real passband.

![The shield on the Nucleo-H743ZI2, with the radio cables, the RF coax and Ethernet connected](images/shield_on_nucleo.jpg)

This repo holds the hardware (KiCad projects, BOMs, gerbers), the firmware as
release binaries, and the udev rules. How to build one is in
[BUILD.md](BUILD.md).

## How it connects

| Radio | What it carries |
|---|---|
| **ACC-1** (rear, DIN-6) | rig control (CAT), 4800 8N2, already at logic level |
| **ACC-2** (rear, 13-pin) | receive audio, transmit audio, PTT |
| **KEY** jack | CW keying |
| **TP4** (inside) | RF for the panadapter, through the `tp4_buffer` board |

Rig control, audio and keying need only the rear panel. The panadapter needs
the lid off once: TP4 is a small jack Kenwood fitted on the RF board, so the
buffer plugs in and nothing is soldered to the radio.

**Power and keying through ACC-2.** Two of ACC-2's unused pins can carry the
radio's switched 13.8 V and the CW key line. That takes a small internal mod
to the radio, two wires. With it, ACC-1 and ACC-2 are the only cables to the
radio, then USB or Ethernet to the PC.

Two pairs of 0 Ω links on the shield choose:

| Link | Choice |
|---|---|
| `R33` (as shipped) | power from the radio over ACC-2; needs the mod |
| `R32` | power from a 13.8 V supply on `J4`, no mod |
| `R30` (as shipped) | CW keying on the KEY jack |
| `R31` | CW keying over ACC-2; needs the mod |

Fit one of each pair, never both. [BUILD.md](BUILD.md) has the mod and the
wiring.

## Flashing a release

**The first binary release is not up yet:** it goes on the Releases page
once its build has been tested on the radio. When it is, download the files
and check them with `sha256sum -c SHA256SUMS`. Then:

- **Easiest:** copy `ts850-interface-vX.Y.Z.bin` onto the `NOD_H743ZI2` drive
  that appears when the ST-LINK cable is plugged in. The board resets itself
  when the copy finishes.
- **STM32CubeProgrammer:** open the `.hex` or `.elf`, then Download.
- **openocd:** `openocd -f interface/stlink-dap.cfg -f target/stm32h7x.cfg
  -c "program ts850-interface-vX.Y.Z.elf verify reset exit"`.

`show` on the console reports the version you flashed.

## Setting up a PC

### Which cable is which

| Cable | What appears |
|---|---|
| **CN13**, the user USB | the CAT and WinKeyer serial ports, and the `TS-850 Audio` sound card |
| **CN1**, the ST-LINK | the console, a serial port at 115200 8N1, and firmware updates |
| **Ethernet** | every network service below, and the console on `telnet HOST 4534` |

A logger only needs CN13. With only the ST-LINK cable plugged in, Linux shows
a single `/dev/ttyACM0`, and that is the console, not CAT.

### Linux

```sh
sudo cp udev/99-ts850-*.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules && sudo udevadm trigger
```

That gives `/dev/ts850-cat`, `/dev/ts850-winkeyer` and `/dev/ts850-console`,
names that survive a replug, and openocd without sudo. The rules also keep
ModemManager off the ports. Without that, rig control fails for a few seconds
after every plug-in and then works for no visible reason.

macOS and Windows need nothing; on macOS the ports are `/dev/cu.usbmodem*`.

### Finding it on the network

It takes an address by DHCP, so the address can move. Find it by its MAC
rather than a remembered address:

```sh
arp -a | grep -i <the box's MAC>
nc HOST 4533            # one page of status, then the connection closes
```

Or give it a fixed address on the console: Config, `dhcp` off, `net-ip`.

### What to point each client at

| Client | Setting |
|---|---|
| WSJT-X, TCI build | Rig **TCI**, `HOST:40001` |
| WSJT-X or fldigi over the network | Rig **Hamlib NET rigctl**, `HOST:4532` |
| fldigi over USB | `/dev/ts850-cat`, 4800 8N2 |
| CW from a logger | WinKeyer on `/dev/ts850-winkeyer`, or cwdaemon on UDP 6789 |
| Panadapter | openHPSDR Protocol 1, UDP 1024 |
| Audio | the `TS-850 Audio` USB sound card |

**Tested with:** WSJT-X (Hamlib, and TCI in 3.3.0-beta11; other versions'
TCI struggled with transmit audio), fldigi (the USB sound card and the
USB CAT port), Quisk and SparkSDR for the
panadapter, [skimmer-for-linux](https://github.com/OK1BR/skimmer-for-linux)
(OK1BR's CW skimmer, over TCI), and the contest loggers tlf (rigctl and
cwdaemon) and Not1MM (rigctl).

**Split:** with WSJT-X's TCI build, set Settings → Radio → Split Operation to
**Rig**. The box uses the radio's own split, so the dial stays put.

## The console

Every setting is on one console screen, the same on the ST-LINK serial port
and on `telnet HOST 4534`. A key from either moves both.

**Telnet needs a password, and the password is set only from the ST-LINK
port:** Config → Security → `password`. Until one is set, 4534 refuses every
connection. A wrong password makes the next attempt wait, doubling up to a
minute. One telnet session at a time; a newer login takes over and the old
session is told who took it.

Port 4533 is not the console. It prints one page of status and closes, and
changes nothing.

## Status

The box receives, streams and keys on the author's TS-850S. It ran through
CQ WW CW 2026, about 9–10 hours of operating, with Not1MM for logging and
keying and skimmer-for-linux on the panadapter, and everything worked as
expected.

Not measured yet: the shield's input-referred noise, the `tp4_buffer`
board's response (it works on the air), and the receiver's noise floor with
the box installed. The panadapter's tilt across the HF bands, about 7 dB, is
not yet corrected.

## Acknowledgements

- **Hans Summers, G0UPL, of [QRP Labs](https://qrp-labs.com/).** Beyond the
  exceptional QMX+, he sparked people's interest and gathered a community
  around it. This project took its inspiration from that.
- **[UR5FFR](https://www.ur5ffr.com/).** He shares his projects on his site
  and the [QRZ.UA forum](https://www.qrzua.club/), explaining every choice:
  the cause, the technical reason, the result to expect. That has gathered a
  Ukrainian community of people who love building electronics.

## Licence

**GPL-3.0-or-later**, text in `LICENSE`. Copyright © 2026 Volodymyr Burdeinyi.

The firmware binaries include lwIP (BSD-3-Clause), TinyUSB (MIT) and
STMicroelectronics register definitions (BSD-3-Clause); their notices are in
`NOTICE`.
