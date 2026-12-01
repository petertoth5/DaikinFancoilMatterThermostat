# RS485 module: MAX485-M (current build)

Audience: builder and maintainer. Status 2026-12-01 (task 026 partial pass). Wiki: [max485](../../Knowledgebase/wiki/entities/max485.md) = max485; [firmware-architecture](../../Knowledgebase/wiki/concepts/firmware-architecture.md) = arch. Wiring: [wiring.md](../../docs/hardware/wiring.md) section 2.

**Status:** the current build module (D23 amended 2026-11-30; user: "Currently we are working with the MAX485 board, there is no 3.3V compatible one. Work with this currently, keep the 3.3V option."). Run on the bench and on site at 3.3 V from the board 3V3 pin. The risk of this combination was accepted again by the user (PR10, arch s8).

## Module facts (max485, photo read visually)
- A breakout board (small blue PCB), not a bare chip.
- U1: SO-8 IC with an illegible marking. Chip type and manufacturer unconfirmed (MAX485 assumed from the name; MAX3485 / SP485 not excluded).
- Logic header: RO, RE, DE, DI; DE and RE on separate pins; no auto-direction circuitry visible *(inferred)*.
- Bus side: a header with "GND" readable (the rest VCC / A / B *inferred*), 2-pole screw terminal (A / B *inferred*).
- Supply voltage of the module: not determined. If U1 is a 5 V MAX485 part, 3.3 V is **outside the chip's 5 V +-5 % rating** *(inferred)*; the chip's absolute maximum is 12 V.

## Measurements B.2 (user, bare unpowered module, 2026-11-27)
Same readings with both lead polarities.

| Between | Reading |
|---|---|
| RO, /RE, DE, DI (each) - VCC | about 10 kΩ |
| RO, /RE, DE, DI (each) - GND | about 40 kΩ |
| VCC - GND | 30 kΩ |
| A - VCC | 20 kΩ |
| B - GND | 10 kΩ |
| A - B | 120 Ω |

## Resistors (photo, designators *inferred*)
- R1..R4: 10 kΩ pull-ups to VCC, one on each logic pin (RO = R1, RE = R2, DE = R3, DI = R4; position high confidence, electrical connection inferred).
- R5 / R6: tentatively 20 kΩ (bias network, low confidence).
- **R7 = 120 Ω** across A-B, fitted (A-B = 120 Ω measured). Therefore **no separate 120 Ω** is fitted on this module.
- R8: illegible, likely the LED series resistor *(inferred)*.

## Consequences (max485, arch s4 / s8; *inferred*)
- DE and /RE are tied, so two 10 kΩ pull-ups (about 5 kΩ to VCC) fight the single 10 kΩ pull-down: **DE is high while GPIO6 floats** (about 2.2 V at 3.3 V supply, above V_IH). The transmitter is enabled for about 0.3 s per power-up or reset, and unbounded while EN / RST is held, in download mode, or in a boot loop before `app_main`. DI is pulled up, so the driver sends a steady mark.
- This boot-window risk was **accepted by the user** (OS2, D8 unchanged). It is why the rules say: BOOT only while the node runs; flash and factory reset only with A / B disconnected.
- RO goes direct to GPIO4: the module's R1 pull-up to 3.3 V holds the line; the external 20 kΩ pull-up was removed on site 2026-11-28 (B.16 PASS with A / B open; for a live bus still inferred). Never run the module at 5 V in this wiring (OS4).
- A 10k / 20k RO divider is rejected (RX undefined while RO is high-Z).
- The DI pull-up to the supply injects a small current into GPIO5 at a 5 V supply; moot at 3.3 V *(inferred)*.

## Fail-safe idle
With R7 fitted the bias is **not sufficient on this module** (bench 2026-11-27: A 1.14 V, B 1.14 V, A-B 0.01 V, far below the 200 mV receiver threshold). On site the panel biases the line itself (A-B -1.26 V idle with the node not wired), so the node relies on the panel (*inferred*). A boot-time silence check may latch on a noisy idle; see arch s7 / s8.

## Dimensions
`TBD (worksheet W2)`: outline, holes, screw-terminal and header positions.

## TBD list
- U1 marking and the module's supply rating: TBD (illegible; user may re-check).
- Dimensions: TBD (worksheet W2).
- Header order and which header carries VCC / GND / A / B: TBD (worksheet W2).
