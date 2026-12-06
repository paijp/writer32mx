# writer32mx

**▶ [Open the web page](https://paijp.github.io/writer32mx/)** - write a `.hex` (or the sample) through writer32mxcdc from Chrome / Edge. See [web/README.md](web/README.md).

A PIC32MX270F256B-to-PIC32MX270F256B flash programmer via 2-wire Enhanced ICSP.
Both the writer and the target use PIC32MX270F256B.

## Files

| File | Description |
|---|---|
| `writer32mxuart.c` | Receives Intel HEX via UART2 and programs the target |
| `writer32mxcdc.c` | Receives Intel HEX via USB CDC and programs the target |
| `writer32mxcdc2.c` | USB CDC version for a board with a 16 MHz crystal, target on RB0 (PGC/U2TX), RB1 (PGD/U2RX), RB2 (MCLR) |
| `writer32mxcdcquad.c` | USB CDC version for 4 targets (see below) |
| `writer32mx-wroom-c20p1305-barcodeuart.c` | Receives Intel HEX over Wi-Fi (ESP-WROOM-02 + ChaCha20-Poly1305); pairing barcodes from a 9600 bps serial reader |
| `writer32mx-wroom-c20p1305-barcodehid.c` | Same, pairing barcodes from a USB-HID reader in keyboard mode |
| `web/` | Browser page (Web Serial / WebUSB) for `writer32mxcdc.c`: write HEX, reset, serial log; optional server relay. See [web/README.md](web/README.md) |
| `test/` | Target test programs (PIC32MX270 and PIC12F1822) and an XC8 container definition. See [test/README.md](test/README.md) |
| `c20p1305.h` | ChaCha20-Poly1305 single-file implementation, copied from [paijp/single-file-chacha20poly1305](https://github.com/paijp/single-file-chacha20poly1305) (MIT / public domain) |

## Hardware

### Requirements

- **writer**: PIC32MX270F256B
- **target**: PIC32MX270F256B
- **Crystal**: 4 MHz (required for USB; CDC version only)

### Pin connections

| Writer pin | Target pin | ICSP | Debug serial 115200 8N1 |
|---|---|---|---|
| RB2 | RB10 (PGED2 / UTX2) | ICSP data | target TX -> writer |
| RA0 | RB11 (PGEC2 / URX2) | ICSP clock | writer -> target RX |
| RA1 | MCLR | Reset control | |

## Build

Build with MPLAB X IDE and the XC32 compiler.
Each version is a single self-contained source file
(`writer32mxuart.c` or `writer32mxcdc.c`).

The Dockerfile at https://github.com/paijp/mplabx can be used to build
in a containerized environment.

### 4-target CDC version (writer32mxcdcquad.c)

| target | PGC | MCLR | PGD |
|---|---|---|---|
| 0 | RA0 | RA1 | RB2 |
| 1 | RB4 | RB14 | RA4 |
| 2 | RB7 | RB8 | RB5 |
| 3 | RB15 | RB9 | RB13 |

- `:ff` resets all four targets.
- `:feXY` selects target X (0-3) whose serial is sent to USB and which is
  programmed by HEX data, and the bitmask Y (0-f) of targets receiving the
  USB serial.  E.g. `:fe25` reads target 2 and sends to targets 0 and 2.
  Refused (`sel error`) while HEX data is pending.  Default is `:fe01`.

## Build (GitHub Actions)

`.github/workflows/build.yml` builds every source with the XC32 v1.42
container from [paijp/xc32](https://github.com/paijp/xc32); the `.hex`
files are available as the `firmware` artifact of each run, and pushes
to `main` commit them into `rel/`.

## Operation

Data sent to the writer (via CDC or UART) is forwarded to the target at
115200 bps 8N1 on the PGC pin.  Data received from the target on the PGD
pin is returned to the host via CDC or UART.  This allows the host to
interact with a bootloader or debug output running on the target using a
plain serial terminal.

If the incoming data contains a `:` character (Intel HEX record start
code), the writer switches to programming mode and writes the HEX data to
the target flash via ICSP.

### Commands

A line starting with one of these is taken by the writer, not forwarded
(all versions but the 4-target one, which uses `:FE` for target select):

| Line | Action |
|---|---|
| `:FF` | reset the target (replies `mclr ( :f0 ---- help)` / `run`) |
| `:F0` | list these commands |
| `:F1` | read the target's ID only, nothing erased or written: `IDCODE:` for PIC32 (on PIC32MM also `DEVID:` read through serial execution), `PIC12 DEVID:` for a PIC12F1822-family device, else `IDCODE invalid`; then `run` |

### Note on DEVCFG0

The DEBUG field in DEVCFG0 must be set to `11b` (debugger disabled,
ICSP accessible) for the target to run correctly after programming.
Some programmers silently modify this field; see
http://www.ze.em-net.ne.jp/~kenken/bbs/817.html for details.
The writer sets bit 1:0 of the DEVCFG0 block to `11b` before writing
(`p->d[0x3fc] |= 3`).

## Usage

### UART version (writer32mxuart.c)

```sh
# Monitor target output
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0

# In another terminal, send HEX file to program the target
cp test.hex /dev/ttyUSB0
```

### CDC version (writer32mxcdc.c)

Connect the writer to a PC via USB. It appears as `/dev/ttyACM0`.

```sh
# Terminal 1: monitor target output
stty -F /dev/ttyACM0 raw -echo
cat /dev/ttyACM0

# Terminal 2: send HEX file to program the target
cp test.hex /dev/ttyACM0
```

When programming is complete the target resets and starts the new program.

### Wi-Fi versions (writer32mx-wroom-c20p1305-*.c)

The host link moves to Wi-Fi: an ESP-WROOM-02 (AT firmware, 115200 bps)
on UART1 (UTX1=RPB15, U1RX=RPB13) talks to the PHP receiver from
[paijp/single-file-chacha20poly1305](https://github.com/paijp/single-file-chacha20poly1305)
`sample-host/`, authenticated and encrypted with ChaCha20-Poly1305.
The target side uses the same PGE\*2 pins as the CDC/UART versions, so
unmodified targets (e.g. ones printing debug on UTX2/RPB10) work as-is;
the writer side moves to UART2-capable pins:

| Writer pin | Target pin | ICSP | Debug serial 115200 8N1 |
|---|---|---|---|
| RB8 (P1) | RB10 (PGED2 / UTX2) | ICSP data | target TX -> writer |
| RB9 (P10) | RB11 (PGEC2 / URX2) | ICSP clock | writer -> target RX |
| RA1 (P3) | MCLR | Reset control | |

UART1 carries the WROOM link full-time; UART2 carries the target link
(U2RX=RPB8, UTX2=RPB9), so the target's debug output is captured even
while a server exchange is in flight.

Pairing follows the wroomc20p1305 samples: for 10 s after boot two
barcodes may be scanned and are persisted to flash (CP=ON):

```
WIFI:T:WPA;S:<ssid>;P:<password>;;
C20P:K:<64 hex key>;U:<URL up to "key0c20=">;;
```

- `-barcodeuart`: a 9600 bps serial reader wired through a weak resistor
  onto the WROOM->PIC32 line (the WROOM's TX pin is parked as GPIO input
  during the window).  Local debug log on UTX2/RPB0 (P4).
- `-barcodehid`: a USB-HID reader in keyboard mode on RB10/RB11 (US and
  JIS layouts auto-detected).  Local debug log on UTX2/RPB0 (P4).

The local debug log goes quiet once the writer loop starts (UART2 then
belongs to the target).  After the window closes and the Wi-Fi
association completes, the writer loop runs forever:

- The target's debug serial is buffered continuously - including during
  Wi-Fi accesses - and sent to the server as the encrypted request
  payload.  It appears on the server's `keys/from_<id>` FIFO.
- The decrypted reply (drained from `keys/to_<id>`, up to ~2 KB per
  exchange) is fed to the same Intel HEX parser as the CDC/UART
  versions: non-HEX bytes are echoed to the target UART, HEX records
  program the target via ICSP with mid-stream flushing.
- If both the send buffer and the previous exchange were empty, the
  next server access waits 2 s (aborted early as soon as target data
  arrives); otherwise it happens immediately, so queued HEX data drains
  at full rate.

To program a target, write a HEX file into the receiver's FIFO:

```sh
cat test.hex > keys/to_<id>
```

The `mclr`/`run`/`writing`/`IDCODE:xxxxxxxx` status messages that the
CDC/UART versions print to the host appear in `keys/from_<id>`,
interleaved with the target's debug output.

Note: re-programming the *writer* itself erases its nonce-counter flash
pages, so its nonces restart near zero while the server's
`keys/<id>.state` still holds the previous session's (higher) nonce.
The receiver then rejects every request (HTTP 200 with an empty body)
as a replay.  After re-flashing a writer that keeps its key, delete the
server-side `keys/<id>.state` file - or pair a fresh key by barcode.

## PIC32MM (writer32mxcdc.c, writer32mxcdc2.c, writer32mxuart.c)

A target whose IDCODE says PIC32MM (DEVID 0x6Bxx GPL, 0x77xx GPM) is
programmed per DS60001364: the same ICSP entry, chip erase and serial
execution as PIC32MX, then each 64-word row is loaded into the target's
SRAM and written with the spec's microMIPS instruction sequences, and read
back (`verify ok` / `verify NG`).  Notes from bring-up on a
PIC32MM0032GPL028:

- Reads use a store to the debug segment answered through the ETAP Data
  register; the spec's FASTDATA read never got PrAcc here.
- The config row (0x1FC017xx) is written before the boot Flash's first
  row: written after it, the first row (reset vector) did not take.
- FSIGN / AFSIGN bit 31 reads 0 after programming and is not verified.
- The PIC32MX DEVCFG0 DEBUG fix-up is not applied.

## PIC12F1822 (LVP)

All versions also program a PIC12F1822 by low-voltage programming
(DS41390: "MCHP" key with MCLR low, 6-bit commands).  The protocol is
chosen from the HEX addresses: an image below 0x01000000 is taken as
PIC12 (program words at 0x0000-, user ID/config at 0x10000-, EEPROM at
0x1E000-), anything else as PIC32.  The writer reads the device ID
(`PIC12 DEVID:`), bulk-erases, writes and verifies program memory in
16-word rows, writes user ID and config (printed as `CONFIG1:` /
`CONFIG2:`), writes EEPROM if the HEX has it, and prints `verify ok` or
`verify NG`.  The LVP bit must stay on in the image's config.

| Writer | PIC12F1822 |
|---|---|
| PGC pin | RA1 / ICSPCLK (pin 6) |
| PGD pin | RA0 / ICSPDAT (pin 7) |
| MCLR pin | RA3 / MCLR (pin 4) |

With this wiring the PIC12's EUSART (TX=RA0, RX=RA1) also reaches the
host through the writer after programming.


Uses the 2-wire Enhanced ICSP defined in DS60001145
(PIC32 Flash Programming Specification), 4-phase clock mode,
serial execution without a Programming Executive (PE).

## Authors

Developed by paijp in collaboration with Anthropic's Claude (Sonnet 4.6,
Opus 4.8, and Fable 5).
The requirements, hardware bring-up, and final design decisions were made
by paijp; Claude drafted and iterated on the source code based on that
feedback. All testing was performed on real hardware.

## Related projects

- [sergev/pic32prog](https://github.com/sergev/pic32prog) (GPL v2) --
  A full-featured PIC32 programmer. Referenced for ICSP protocol details
  (MTAP command register width, serial execution sequence).
- [paijp/pic32mx-usb-minimal](https://github.com/paijp/pic32mx-usb-minimal)
  (Apache 2.0) -- Minimal USB CDC driver for PIC32MX270F256B. The USB CDC
  implementation in `writer32mxcdc.c` and the USB host in
  `writer32mx-wroom-c20p1305-barcodehid.c` are taken from this repository.
- [paijp/single-file-chacha20poly1305](https://github.com/paijp/single-file-chacha20poly1305)
  (MIT / public domain) -- `c20p1305.h` and the WROOM-02 pairing /
  transport scheme used by the Wi-Fi versions come from this repository.

## License

Apache License 2.0
