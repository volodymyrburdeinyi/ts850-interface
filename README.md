# TS-850 interface

![The TS-850S's rear-panel connectors and RF tap go to the box, which serves a PC over USB and Ethernet and can run a WSPR beacon on its own](images/overview.svg)

**Give your TS-850 what today's radios have.** Watch the band as a live
waterfall. Click a CW skimmer spot and hear the radio land on it. Run FT8
over one network cable. Leave a WSPR beacon putting your call on maps around
the world while the PC is switched off. And because the box sits on your
network, you can operate from another room, or from farther away through
remote-access software of your choice.

Your radio keeps what made it worth keeping: its receiver, its filters, its
sound. The box adds the rest from outside, on the standard rear-panel
connectors, a plug-in tap and a few wires, so nothing is cut and nothing is
lost. It
has already worked 9–10 hours of CQ WW CW without a hitch, and you build it
yourself from the files here.

In detail: an interface box for the Kenwood TS-850S, built as a shield on a
Nucleo-H743ZI2. It gives a PC rig control, audio both ways, PTT and CW
keying over USB and Ethernet, and an SDR panadapter speaking openHPSDR
Protocol 1 and TCI. Nothing needs a driver on Linux, macOS or Windows, and
nothing sits between the box and your programs: no virtual audio cables, no
virtual serial ports, no CAT splitter. A TCI client and the radio follow
each other's dial on their own.

![The shield on the Nucleo-H743ZI2, with the radio cables, the RF coax and Ethernet connected](images/shield_on_nucleo.jpg)

This repo holds the hardware (KiCad projects, BOMs, gerbers), the firmware as
release binaries, and the udev rules. How to build one is in
[BUILD.md](BUILD.md).

## How it connects

| Radio | What it carries |
|---|---|
| **ACC-1** (rear, DIN-6) | rig control (CAT), 4800 8N2, already at logic level |
| **ACC-2** (rear, 13-pin) | receive audio, transmit audio, PTT; and on two spare pins, the CW key and the radio's 13.8 V to power the box |
| **KEY** jack | CW keying, only if you skip the ACC-2 mod |
| **TP4** (inside) | RF for the panadapter, through the `tp4_buffer` board |

**The recommended way is ACC-2 for everything:** two short wires inside the
radio put the CW key line and the switched 13.8 V on ACC-2's unused pins.
Then ACC-1 and ACC-2 are the only cables to the radio, the box needs no
supply of its own and switches on with the radio, and the front KEY jack
stays free for a paddle. Without the mod, key through the KEY jack and power
the box from a 13.8 V supply.

The panadapter needs the lid off once. The signal needs no soldering: TP4 is
a small jack Kenwood fitted on the RF board, and the buffer plugs into it.
Its power does: one wire from the radio's receive 12 V, next to the tap.

Two pairs of 0 Ω links on the shield choose:

| Link | Choice |
|---|---|
| `R33` | power from the radio over ACC-2 (with the mod) |
| `R32` | power from a 13.8 V supply on `J4` (no mod) |
| `R31` | CW keying over ACC-2 (with the mod) |
| `R30` | CW keying on the KEY jack (no mod) |

Fit one of each pair, never both. [BUILD.md](BUILD.md) has the mod and the
wiring.

## Flashing a release

Download the files from the
[Releases page](https://github.com/volodymyrburdeinyi/ts850-interface/releases)
and check them with `sha256sum -c SHA256SUMS`. Then:

- **Easiest:** copy `ts850-interface-vX.Y.Z.bin` onto the `NOD_H743ZI2` drive
  that appears when the ST-LINK cable is plugged in. The board resets itself
  when the copy finishes.
- **STM32CubeProgrammer:** open the `.hex` or `.elf`, then Download.
- **openocd:** `openocd -f interface/stlink-dap.cfg -c "set DUAL_BANK 1"
  -f target/stm32h7x.cfg -c "program ts850-interface-vX.Y.Z.elf verify reset exit"`.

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
echo show | nc HOST 4533    # one page of status, then the connection closes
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

**Panadapter over Protocol 1:** the client tunes the radio, but the
protocol cannot tell it when the knob moves, so after a turn of the knob its
frequency label stays put. The waterfall always shows the radio's real
passband. Over TCI the label follows.

**Split:** with WSJT-X's TCI build, set Settings → Radio → Split Operation to
**Rig**. The box uses the radio's own split, so the dial stays put.

## The web page

Open `http://HOST/` or `https://HOST/` in a browser: tuning, the waterfall,
receive audio with noise reduction, transmit, and a recorder, with nothing to
install. The microphone, noise reduction and the audio device pickers need
`https`. The certificate is the box's own, so the browser warns once; compare
its SHA-256 fingerprint with the one `show` prints before accepting it.

**The page has no password.** Anyone who can reach the box on your network can
use it. Switch `web` and `https` off in Config → Network if that is not what
you want.

## The console

Every setting is on one console screen, the same on the ST-LINK serial port
and on `telnet HOST 4534`. A key from either moves both.

**Telnet needs a password, and the password is set only from the ST-LINK
port:** Config → Security → `password`. Until one is set, 4534 refuses every
connection. A wrong password makes the next attempt wait, doubling up to a
minute. One telnet session at a time; a newer login takes over and the old
session is told who took it.

Port 4533 is not the console: it takes one command, answers, and closes.
`echo show | nc HOST 4533` prints the status page, and a bare
`nc HOST 4533` prints the list of commands. It accepts the same commands as
the console's `:` line, settings included, except the password. It has no
password of its own, so switch it off (`status`) if you don't use it.

**Any network service can be switched off** in Config → Network: `console`,
`tci`, `rigctl`, `status`, `cwdaemon`, `panadapter`, `web` and `https`. The setting
survives a reboot. Switching off the console from telnet asks first, since
it ends your own session; the ST-LINK port can always switch it back on.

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

The firmware binaries include third-party software, among it lwIP, TinyUSB,
Mbed TLS, Lit, WDSP, libspecbleach, RNNoise and KissFFT; each licence is in
`NOTICE`. The source of the WDSP WebAssembly modules is in
[wdsp-wasm](https://github.com/volodymyrburdeinyi/wdsp-wasm).
