# Building one

What to order, what to solder, what to check before the radio is connected,
and how to connect it. You need a TS-850S, a soldering iron for 0603 and
SOIC parts, a multimeter, and a dummy load for the first transmission.

![The author's shield on its Nucleo, cabled up. The resistor lead at the top left goes to TP1 for a test and is not part of the build.](images/shield_on_nucleo.jpg)

## What you need

| Part | Where |
|---|---|
| Nucleo-H743ZI2 | ST distributors |
| The shield | `hardware/`: gerbers in `manufacturing/`, BOM in `ts850_shield.csv`, placement in `bom/ibom.html` |
| The TP4 buffer, for the panadapter only | `hardware/tp4_buffer/`, see below |
| A 6-pin DIN plug (ACC-1), a 13-pin DIN plug (ACC-2), a plug for the KEY jack | for the cables to the radio |
| A Taiko Denki `TMP-K01X-A1` plug on a short pigtail of thin coax (1.5C/1.5D, 2.8–3.2 mm jacket) | into the radio's `CN27` at TP4 |
| `TMP-J01X-V6` jacks | on the buffer board, `J1` in and `J2` out |
| Thin coax with a U.FL plug | from the buffer to the shield's `J8` |
| 13.8 V, only if you power the box from a supply rather than the radio | to `J4` |
| The case, optional | `hardware/case/`: STL files, see below |
| A DIN-6 plug insert, if you print your own ACC-1 plug | `hardware/plugs/din6_insert.stl` |

**Where the author's parts came from**, all in Ukraine, for anyone building
nearby:

- the shield PCB: [pcb24.com.ua](https://pcb24.com.ua/);
- almost every other part: Kosmodrom;
- the C0G capacitors for the sampling stack: Imrad;
- the ES8311 codec: taken off an
  [ES8311 + NS4150B module](https://kosmodrom.ua/index.php/ru/otladochnaya-plata/es8311-ns4150b-mono-audio-codec-module.html)
  from Kosmodrom;
- the ferrite cores: OLX;
- the ACC-2 plug: from UT5RP, a private seller well known among hams
  online;
- the ACC-1 plug (DIN-6): a 3D-printed insert, `hardware/plugs/din6_insert.stl`,
  with everything else taken from an ordinary DIN-5 plug. Only five pins
  are fitted: ACC-1 pin 6 is not connected. UT5RP sells a ready-made plug
  too, at a higher price;
- the cables to the radio, about 1 m: Voron.

## The shield

Order the board from the gerbers and assemble it with `bom/ibom.html` open
beside you; it highlights each part's place by reference. Two pairs of 0 Ω
links decide power and keying. Fit **one of each pair, never both**:

| Link | Choice |
|---|---|
| `R33` | power from the radio over ACC-2 (`J6` pin 11), with the mod below: recommended |
| `R32` | power from a 13.8 V supply on `J4`, without the mod |
| `R31` | CW keying over ACC-2 (`J6` pin 10), with the mod: recommended |
| `R30` | CW keying on the radio's KEY jack (`J5` pin 1), without the mod |

**Solder the through-hole parts well, `T1` most of all.** Learned from
G0UPL: a poor joint on the transformer can significantly worsen I/Q
imbalance, which shows as a mirror of every signal in the waterfall.

`T1` is wound by hand on an FT37-43 core: three 0.36 mm enamelled wires,
23–25 cm long, twisted together with about 60 twists (2.5 per cm), then
11 turns. The two halves of its centre-tapped
secondary must match, or the mismatch shows up as an I/Q error.

### Matching parts for image rejection

The firmware corrects the remaining image per band, but the less it has to
correct, the better. Two groups of parts set it, and an LCR meter beats
buying tighter tolerances: parts from one reel match far better than their
rating, so buy ten and pick.

- **The sampling capacitors, `C40`–`C43`.** Each is a stack of a 22 nF and
  a 10 nF C0G, about 32 nF. What matters is not that all four are equal but
  that the two arms are: `C40 + C41` against `C42 + C43`. Measure every part,
  choose the stacks so that the two arm sums agree, then pair the larger
  22 nF with the smaller 10 nF to even out the four totals. On the author's
  board: 32.39, 32.35, 32.37 and 32.37 nF, both arms 64.74 nF, equal to the
  meter's last digit.
- **The op-amp gain resistors**, `R50`/`R55` (100 Ω) and `R51`, `R52`,
  `R56`, `R57` (470 Ω). They set each channel's gain directly. Match them
  with the meter, or use 0.1 % parts.

The board is for a regulated 13.8 V supply only. Its input fuse is rated
16 V, and it has no input surge protection.

**On the Nucleo, move the power source jumper from STLK to E5V.** As
shipped, the Nucleo takes its 5 V from the ST-LINK USB; on the box, the
shield makes 5 V from 13.8 V and feeds the Nucleo's 5 V pin. Do not power
the Nucleo from `VIN`. With the jumper on E5V, the ST-LINK cable alone no
longer powers the board: the shield needs its 13.8 V for the console to come
up.

## Before the radio

With nothing connected to the radio:

1. **The 5 V from 13.8 V first**, with everything fitted except `FB2`, the
   ferrite bead that joins the regulator's 5 V to the analog 5 V. Feed
   13.8 V and measure the 5 V rail. Only if it reads right, solder `FB2`.
2. **Then USB.** Plug the ST-LINK cable in and watch the console. On a Mac:

   ```sh
   ls /dev/cu.usbmodem*
   screen /dev/cu.usbmodem1103 115200     # your number will differ
   ```

   Quit `screen` with Ctrl-A then K. On Linux with the udev rules, it is
   `screen /dev/ts850-console 115200`.
3. Flash a release (README, "Flashing a release"), and type `show` in the
   console. It reports the version you flashed, and that the radio does not
   answer.

The key and PKS lines have pull-ups on the board, so the radio stays in
receive from power-on until the firmware runs, and after any reset.

## The cables

**ACC-1 to `J5`** (the shield's 10-pin header; even pins are ground):

| Radio ACC-1 (DIN-6) | Signal | Shield `J5` |
|---|---|---|
| 1 | GND | 2 |
| 2 | TXD, from the radio | 3 |
| 3 | RXD, to the radio | 5 |
| 4 | CTS | 7 |
| 5 | RTS | 9 |
| KEY jack tip | CW key | 1 |
| KEY jack sleeve | GND | 4 |

No series resistors in these lines: the radio's inputs have 1 kΩ pull-ups,
and the shield drives them directly.

**ACC-2 to `J6`** (the 12-pin harness header):

| Radio ACC-2 (13-pin DIN) | Signal | Shield `J6` |
|---|---|---|
| 3 | ANO, receive audio | 2 |
| 4 | ANG, receive audio ground | 3 |
| 11 | ANI, transmit audio | 4 |
| 12 | ANIG, transmit audio ground | 5 |
| 9 | PKS, transmit, and mutes the mic | 7 |
| 5 | PSQ, squelch open | 9 |
| 8 | GND | 1, 6, 8, 12 |
| spare pin, with the mod | CW key | 10 |
| spare pin, with the mod | switched 13.8 V | 11 |

## The radio mod: power and keying on ACC-2

The recommended way to connect, though it is a modification to the radio:
two wires, nothing cut. ACC-2 pins 1, 2, 7 and 10 are unused; any two will
do. Inside the radio:

- **Key:** a wire from the middle pin of `SW1` to one spare pin. The box
  then keys through ACC-2 and the front KEY jack stays free for a paddle.
- **Power:** a wire from pin 5 of the `TDA2003` audio amplifier, its supply
  pin, to another spare pin. That is the radio's switched 13.8 V, so the box
  is powered only while the radio is on.

Then fit `R33` and `R31`. With the mod, ACC-1 and ACC-2 are the only cables
to the radio. Not measured yet: how much current that rail can spare beyond
the audio amplifier.

## The RF tap and the buffer

Only the panadapter needs this, and it is the one step inside the radio.

`TP4` on the RF unit is `CN27`, a small TMP coax jack Kenwood fitted as a
service port, a Taiko Denki `TMP-J01X-V6`. A `TMP-K01X-A1` plug on a short
pigtail of thin coax goes into it, so the signal path needs no soldering;
the buffer's power wire (below) does. **Keep that pigtail as short as it will go:** its capacitance sits on
the radio's 5.6 kΩ tap resistor and rolls off the top bands, an estimated
4 dB at 28 MHz for 2 cm and 7 dB for 5 cm. It turns the radio's high-impedance tap into a 50 Ω output
for the shield's `J8`.

**Power** comes from inside the radio: pin 8 of the hybrid IC next to the
tap, the radio's receive 12 V. It is there only while the radio receives, so
the buffer is off during transmit. (The buffer's design notes describe a
phantom feed over the coax; the author's build does not use one, and the
shield does not provide it.)

The buffer in the author's radio is built on a home-made board and works on
the air; nothing about it has been measured yet. Its fab files are a record,
not a ready order: there are no drill files, and the outline is `.gbr`. Build
it from the KiCad project in `hardware/tp4_buffer/`, home-etched or with the
fab files regenerated.

## The case

`hardware/case/` holds the author's case, printed in PETG with a 1 mm fuzzy
skin on the outer surface: `body.stl` (73 × 127.5 × 38 mm), `end.stl`, the
end piece, and `cable_holes.stl`, the small piece for the cable holes.

## First contact

In this order, each one working before the next:

1. **CAT, receive only.** Connect ACC-1 and turn the radio on. `show` reports
   the radio answering, and the console follows the dial.
2. **Keying, into a dummy load.** Connect ACC-2 and KEY. Key the radio from
   a client (WSJT-X Tune, or CW from a logger); it transmits and returns to
   receive.
3. **Audio.** Transmit from a client such as WSJT-X into the dummy load.
   With the shield's component values, the radio's MIC gain at about
   10 o'clock gives the right drive.
4. **The panadapter.** Connect the buffer and point Quisk or SparkSDR at the
   box. A carrier appears at its own frequency.

Then the README covers the clients.
