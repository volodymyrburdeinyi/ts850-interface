# Changelog

What changed for the operator, per firmware release.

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
