# Somfy RTS Remote — Flipper Zero app

A Flipper Zero application that emulates **Somfy RTS** awning/blind remotes over
Sub-GHz (433.42 MHz, rolling code). Unlike replaying captured `.sub` files, this
app models each remote correctly: **one serial + one rolling counter**, where
Up/My/Down all advance the *same* counter, which is saved after every send. That
keeps the Flipper in sync with the motor.

## Features

- **My remotes** — pick a stored remote and send **Up / My(Stop) / Down**. The
  counter increments and is persisted immediately after every transmission.
- **Learn new remote**
  - **Virtual** — generate a brand-new random serial with the counter starting
    at 1. You then pair it into the motor with **PROG** (see below). This is the
    clean, recommended approach: the Flipper owns its own identity and counter,
    so it never fights your physical wall remotes.
  - **Spoof** — clone an existing remote by entering its **serial** and current
    **counter** (e.g. the values your stock Sub-GHz read-out showed). The app
    then impersonates that remote.
- **PROG** — guided pairing: step-by-step on-screen instructions to register the
  remote into a motor, with confirmation after sending.
- **Set counter** — manually set the rolling counter (e.g. to push a spoofed
  remote ahead of the motor's window if it has fallen behind).
- **Rename / Delete** stored remotes.

## Build & install

Requires [`ufbt`](https://github.com/flipperdevices/flipperzero-ufbt).

```sh
# from this directory
ufbt                 # build -> dist/somfy_rts.fap
ufbt launch          # build, upload to a connected Flipper and run
# or copy dist/somfy_rts.fap to SD: /ext/apps/Sub-GHz/ on the Flipper
```

The app appears under **Apps → Sub-GHz → Somfy RTS Remote**.

## Usage

### Control a remote
`My remotes` → select → D-pad **Up** = Up, **Down** = Down, **OK** = My/Stop.
Press **Right** for Options (Send PROG / Rename / Delete). The counter shown on
screen advances and is saved on every send.

### Auto-pair (enrol a new virtual remote using a spoofed one)
If you have a remote stored that the motor already trusts (a spoof/clone of a
working remote, with a counter that's currently accepted), the Flipper can pair
itself with **no physical button press on a real remote**:

1. Open that trusted remote → **Right → Auto-pair new remote → Start**.
2. The Flipper sends PROG **as the trusted remote**, which puts the motor into
   programming mode — the awning **jogs**.
3. Confirm the jog → **Enrol**. The Flipper immediately generates a fresh virtual
   remote and sends its PROG, registering it with the motor.
4. Done — the new virtual remote is saved and selected. Test Up/Down; rename it
   via Options.

If the awning doesn't jog at step 2, the trusted remote's counter is behind the
motor — use **Retry** a few times, or **Set counter** to push it ahead.

### Add a virtual remote and pair it manually
1. `Learn new remote` → `Virtual (new ID)` → name it. A random serial is created
   with counter = 1, and you land on the control screen.
2. On a remote **already paired** to that motor, hold its **PROG** button (~2 s)
   until the awning jogs.
3. On the Flipper: **Right → Send PROG**. The motor registers the Flipper as a
   new remote. Now Up/My/Down work, with the Flipper keeping its own counter.

### Spoof (clone) an existing remote
Two ways:

**From a captured `.sub`** (recommended — uses what you already read with Sub-GHz):
1. `Learn new remote` → `Spoof from .sub file`.
2. Pick a capture from `/ext/subghz/` (it must be a **Somfy Telis** read, not a
   raw recording). The app parses the file, de-obfuscates the frame, and
   extracts the serial + counter automatically.
3. Name it and save. (The counter is stored one ahead of the capture so the
   first command is accepted — see the caveat below.)

**Manual entry:**
1. `Learn new remote` → `Spoof (manual entry)`.
2. Enter the **serial** (24-bit, e.g. `0A BC DE` for `0x0ABCDE`).
3. Enter the **counter** (16-bit, e.g. `00 01` for `0x0001`).
4. Name it and save.

> **Rolling-code caveat (spoofing):** the motor only accepts a counter at or
> ahead of the last value it saw. If you keep using the physical remote, its
> counter advances past your stored value and the motor will ignore the Flipper
> until you set the counter higher. Spoofing is best for a remote you will then
> stop using; otherwise prefer the **virtual + PROG** approach.

## On-disk format

One file per remote under `/ext/apps_data/somfy_rts/<name>.somfy`:

```
Filetype: Somfy RTS Remote
Version: 1
Name: Group 1
Serial: 703710         # 0x0ABCDE
Counter: 1             # 0x0001
Frequency: 433420000
```

## Protocol notes

Somfy RTS frame = 7 bytes (56 bits), MSB-first, OOK/Manchester at 433.42 MHz.

```
byte0 = 0xA<seed>                 # high nibble fixed 0xA, low nibble rolling key
byte1 = <command><<4 | checksum>  # cmd: My=1 Up=2 Down=4 Prog=8
byte2..3 = counter                # big-endian (16-bit)
byte4..6 = serial                 # big-endian (24-bit)

checksum = XOR over all bytes of (byte ^ (byte>>4)), low nibble, with byte1's
           checksum nibble = 0 during the calculation.
obfuscation: for i in 1..6: byte[i] ^= byte[i-1]   (forward chained XOR)
```

RF timing (µs): wake-up 9415 high / 89565 low (once); hardware sync 2416/2416
(×2 first frame, ×7 repeats); software sync 4550/604; data Manchester with a
604 µs half-symbol (bit 1 = low→high, bit 0 = high→low); 30415 inter-frame gap.

The encoder is verified byte-for-byte against synthetic test vectors — see
`protocol/test_frame.c`:

```sh
cc -Wall -o /tmp/test_frame protocol/test_frame.c && /tmp/test_frame
```

## Source layout

```
application.fam              app manifest
somfy.h                      shared data model (SomfyRemote, commands)
somfy_app.{c,h}/somfy_app_i.h app context, view dispatcher + scene wiring
protocol/somfy_protocol.c    frame build + obfuscation + raw OOK Sub-GHz TX
protocol/test_frame.c        host-side encoder test (NOT compiled into the FAP)
storage/somfy_storage.c      FlipperFormat persistence + counter saving
scenes/                      one file per scene + the custom control view
```

## Legal

For use only on Somfy equipment you own or are authorised to operate.

## License

Licensed under the **GNU General Public License v3.0** — see [LICENSE](LICENSE).
