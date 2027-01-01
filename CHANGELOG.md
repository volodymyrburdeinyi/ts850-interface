# Changelog

What changed for the operator, per firmware release.

## [Unreleased]

## [1.3.0] — 2027-01-01

### Added
- **FT8 and FT4 in the web page**, from the Digital button, with no PC program:
  - decodes in the browser, with a Stations list and a This frequency list
    that names each station's country;
  - RX and TX offsets on the waterfall, which holds two periods;
  - Generate messages, Enable TX and Stop TX, answering a station by itself
    and giving up after 10 repeats;
  - a TX level slider in dB, and station filters by continent and country.
- **Wait&call** calls the DX station when it finishes, three calls at most.
- **Fake It** keeps the transmit tone at 1500-2000 Hz by moving the dial, and
  puts the dial back after, also after a reload.
- **A QSO log** kept in the browser: Log QSO by hand or Auto log, ADIF import
  and export. The country file is downloaded with one Update button.
- **`ts850.local`**: the box answers to its name on the local network, and
  sends it as its DHCP host name. The name and the reply can be changed in
  Config, Network. Renaming and switching it off are not flown.
- **Recordings survive a closed tab:** the browser keeps a copy while
  recording and offers it back (not flown).
- **A Reload button** when the box serves a newer page than the one open.
- **My station** (call sign and grid) in Settings; Settings is marked yellow
  until a call sign is set.

### Changed
- The Mic button is yellow while switching the microphone on is all PTT waits
  for.
- FT stations stay listed for a number of periods instead of minutes.
- Enable TX turns yellow when there is a station to answer.
- A digital over keeps running when the tab is hidden.
- The digital TX level starts at 0 dB.
- The 455 kHz filter row is refused while on the air.
- A radio keyed by the hand mic now shows as on the air, in the page and to
  TCI clients, and turns Enable TX off.
- Mode, band and memory presses are refused while the page is keying. A press
  during an FT over stops it and moves after the unkey.
- A mode press for FT8 or FT4 tunes to the usual frequency.
- The page's audio controls are hidden while the Digital panel is open.
- The waterfall covers 50 dB and keeps its history when the span changes.

### Fixed
- RR73 is sent again when the DX station repeats its report because it missed
  ours.
- SAM keeps its dial through a dragged over, a dragged carrier and a memory
  recall, and keys only where you are.
- A transmit hold stays until the unkey is confirmed.
- A silent TCI link is dropped and reconnected.

## [1.2.0] — 2026-12-28

### Added
- **A web page served by the box**, on port 80 and on HTTPS 443 (a
  self-signed certificate; `show` prints its fingerprint and Config, Network
  makes a new key). No install and no password. One page session at a time; a phone gets
  one column (not flown). Both ports can be switched off in Config, Network.
  The microphone, noise reduction and the device pickers need HTTPS.
- **Tuning on the page:** a mode row (LSB, USB, CW, AM, FM; CW twice gives
  CW-R), band buttons with three places that remember the mode, quick memo
  M.IN and MR, an editable VFO B with an A↔B swap and an A→B copy, Split,
  RIT and XIT with CLR and an offset slider, filter buttons and two slope
  sliders, S, SWR and ALC meters with a Meter button, a spot list with
  Tune, and a CW panel with macros, F-keys and remembered calls.
- **The scope:** spectrum, waterfall or both, with a CW pitch marker and a
  CW pitch popover. Scope trails can be switched on in Settings, RX.
  Double-click in any mode to retune, or drag the scope in steps of 100 Hz in
  SSB, 50 Hz in CW, 1 kHz in AM.
- **Receive audio:** LISTEN/STOP on the scope, volume and mute, SAM on a
  second press of AM (both sidebands, upper or lower), a squelch for FM, and
  a CW audio filter around your Pitch.
- **Noise reduction:** four methods behind two buttons, `Off` and `NR1` to
  `NR4`, each remembering its own level. NR3 (RNNoise) is for voice only;
  NR4 is libspecbleach's adaptive noise reduction.
- **Notch:** one button cycles OFF, AUTO and MANUAL, with a width slider;
  the manual notch is drawn on the scope and dragged there.
- **Transmit:** hold-to-talk by pointer, button or space bar, a microphone
  switch, a mic gain slider and VOX. The page's microphone chain has a
  high-pass, phase rotator, gate, tone, Leveler, clipper and limiter.
- **A Tune button:** press to select the radio's TUNE mode, then PTT sends a
  carrier of about 10 W for a tuner; press Tune again to return.
- **A receive recorder:** Record and Stop, three qualities, the file saved to
  Downloads and named in UTC with frequency and mode. Leaving the page while
  recording asks first. If the link to the box is lost for 30 s, the recording
  is stopped and saved.
- **Device pickers** for the page's audio output and microphone.
- **A Help tab** in Settings, in plain words.
- **Around the page:** an error log with Copy, banners for lost connections,
  blocks that fold, close and reorder, and Night and Day themes.
- **FM-N and USB-D (digital) modes:**
  - FM pressed twice gives FM-N, FM with the 455 filter at 6 kHz; the 8.83
    filter row is disabled in FM.
  - USB pressed twice gives USB-D, USB with the digital filter pair (8.83 at
    2.7 kHz, 455 at 6 kHz). A mode change, from a client or the radio's front
    panel, ends it; a filter change does not.
  - While USB-D is set the page's microphone chain steps aside (not flown).
  - WSJT-X sets it with Data/Pkt over TCI (`digu`), over the rigctl LAN server
    (`PKTUSB`) and over the USB CAT port (`MDD;`), and the box reports it back.
- **TCI:** RIT and XIT offsets, sensors, the METER button, CW-R as `cwl`.
  `tx-audio` in Config picks TCI or USB as the transmit audio source.

### Fixed
- **WSJT-X over USB CAT** with Mode Data/Pkt no longer says "Radio mode not
  ready" and transmits. Mode USB worked before.
- **FM** no longer moves the 8.83 filter.
- **WSJT-X** no longer reports "TCI failed to enable split".

## [1.1.0] — 2026-12-09

### Added
- **TCI server on port 40001:**
  - WSJT-X decodes from the box's TCI audio and transmits through it;
  - the dial follows the front panel;
  - Split = Rig works;
  - the four CW commands loggers send are understood;
  - receive audio runs alongside the USB sound card.
- **TCI I/Q** at 192 ksps for skimmers and SDR software, alongside Hermes
  (HPSDR Protocol 1) when their rates agree.
- **A password for the telnet console**, set only from the ST-LINK port
  (Config → Security). Until one is set, telnet 4534 refuses everyone; a
  wrong password makes the next attempt wait, doubling up to a minute.
- **Network services can be switched off** in Config → Network: console,
  tci, rigctl, status, cwdaemon and panadapter. The setting survives a
  reboot, and switching off the console from telnet asks first.
- **The TUI on telnet 4534**, the same screen as the ST-LINK console. The
  newest connection wins, and a client that stops reading is dropped after
  5 s.
- **A WSPR beacon** with its own TUI page:
  - it schedules itself by band;
  - it keys the radio and shows its progress;
  - the stop button stops it, and the level is settable.
- **IC-7410 support** over CI-V. Choosing the wrong radio says so instead of
  going quiet.
- **Status LED:** LD1, or an LED wired in parallel at the box edge, shows:
  - a flicker while starting;
  - steady while transmitting;
  - a flash every 2 s when the radio doesn't answer;
  - two gaps a second with no network;
  - one gap a second when all is well.
- **Version and identity:** `firmware.version` in `show` and on the About
  tab, and `whoami`, which says whether a command came from the ST-LINK or
  the network.
- **More to read in `show`:** the clock section, both supply rails, which
  radio is being driven, telnet connections, and refusals.
- **The clock:** it keeps time from the RTC with NTP optional, and measures
  and corrects the RTC's rate.
- **Quisk:** a bridge so it follows the dial when something else moves it,
  and a proxy so it can read the skimmer's spots.
- **udev rules for Linux** (`udev/`): `/dev/ts850-cat`,
  `/dev/ts850-winkeyer` and `/dev/ts850-console` survive a replug,
  ModemManager leaves the ports alone, and openocd runs without sudo.
- **Full break-in** as a setting.

### Changed
- **The browser protections:**
  - a web page in your browser can no longer drive the radio, because TCI
    refuses connections from other websites;
  - rigctl and the telnet TUI drop connections that start like a web
    request.
- **The box answers with the radio's state:**
  - a TCI request the radio refuses is answered with the current state, not
    ignored;
  - reverse split is refused, with the reason given;
  - a tune or mode the radio never confirmed is reported as unconfirmed, and
    keying no longer trusts it.

### Fixed
- **TCI transmit audio:** the hum and crackle are gone, and the jitter
  buffer rebuilds after an underrun.
- **Not1MM works:** rigctl speaks Hamlib's extended response protocol.
- **cwdaemon:** its UDP port is actually bound on the device.
- **The CAT and WinKeyer serial ports** now appear on Linux.
- **A client that disconnects while transmitting** no longer leaves the box
  claiming to transmit.
- **`show` over the serial console** is no longer cut short.
- **`M CW 2700`** selects the 2700 Hz filter.
- **A sound from the host** no longer disturbs a beacon transmission.

## [1.0.0] — 2026-11-27

The first release.

### Added
- **Rig control over ACC-1:**
  - a Hamlib `rigctld` server on TCP 4532 for WSJT-X, fldigi and loggers;
  - a Kenwood CAT serial port over USB, answering as the radio would.
- **A USB sound card** at 48 kHz, for receive and transmit audio through
  ACC-2, with settable microphone gain (0–30 dB) and headphone level.
- **CW keying:**
  - a WinKeyer serial port over USB;
  - cwdaemon on UDP 6789;
  - one timing engine behind both, so their texts never interleave, and a
    paddle on the radio takes precedence over the box.
- **Transmit safety:** the radio is not keyed until the link to it is up, a
  deadman and a silence timer drop a stuck transmission, and no network
  client can hold PTT forever.
- **An SDR panadapter** over openHPSDR Protocol 1 on UDP 1024, discovered by
  SparkSDR as a Hermes-Lite 2:
  - 192 kHz of I/Q from the RF tap, 160 m to 10 m;
  - the client can tune the radio;
  - image correction per band, calibrated against an internal test tone,
    held across retunes.
- **The console** on the ST-LINK serial port: Config, status and graph
  pages, plus `spectrum`, a tone sweep and an image-rejection measurement.
- **A status page** on TCP 4533: `nc HOST 4533` prints one page and closes.
- **Settings saved in flash** with `save`; they survive a reboot and future
  firmware updates.

### Known problems in this release
Fixed in 1.1.0:
- the CAT and WinKeyer serial ports do not appear on Linux;
- cwdaemon's UDP port is not bound on the device;
- a client that disconnects while transmitting leaves the box claiming to
  transmit;
- `show` on the serial console is cut short.
