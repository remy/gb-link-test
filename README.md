# gb-link-test

A DMG Game Boy ROM for testing the link cable. The screen is split in half:

- **Left ("ME")**: shows local button presses and per-button press counts
- **Right ("REMOTE")**: shows the other Game Boy's button presses and counts

A label is bracketed (`[A ]`) while the button is held, plain (` A `) while released.
The bottom line shows the role indicator and a `tx` heartbeat that ticks once per
completed link transfer.

## Build

```
make
```

Requires GBDK at `/opt/gbdk` (override with `GBDK_HOME=...`). Outputs `link-test.gb`.

## Usage

Flash `link-test.gb` to two cartridges (or run two emulator instances with link
emulation, e.g. BGB), connect the link cable, then on **one** of the two units:

- Hold **SELECT + START + A** → become master (drives the clock, status shows `[M]`)
- Hold **SELECT + START + B** → become slave (status shows `[S]`, the default)

Both units boot as slave. Exactly one unit must be master for the link to tick.

Press any button on either unit; counts on the other unit's right column should
increment, and the `tx` counter on both should advance every frame the master is
running.

## Wire protocol

One byte per transfer = the sender's joypad bitmap (`J_A | J_B | …`). Each serial
exchange is bidirectional, so both ends see the other's bitmap on completion.
The master triggers one transfer per VBlank; the slave's SIO ISR re-arms after
every completed transfer. Press-count edges are detected locally on the received
byte stream.
