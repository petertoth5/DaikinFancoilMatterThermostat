# hardware/

Audience: maintainer who adds a board or an RS485 module. Status 2026-12-01 (task 026 partial pass).

## Folder map
- `boards/<id>/board.md`: one page per board type. `<id>` equals the firmware overlay folder name. Template: [yd-esp32-s3-n16r8](boards/yd-esp32-s3-n16r8/board.md).
- `rs485/<module>.md`: one page per RS485 module type: [max485-m](rs485/max485-m.md), [max3485](rs485/max3485.md).
- Related, outside this folder:
  - wiring and pin tables: [docs/hardware/wiring.md](../docs/hardware/wiring.md);
  - BOM: [docs/hardware/BOM.md](../docs/hardware/BOM.md);
  - user worksheet: [docs/hardware/measurement-worksheet.md](../docs/hardware/measurement-worksheet.md);
  - firmware board overlay: `firmware/matter/boards/<id>/sdkconfig.board`, how-to in `firmware/matter/boards/README.md` (`TBD (023)`: not written yet);
  - enclosure parameters (task 027): `enclosure/params/<board>-<module>.scad`.

## Add a board (at most 10 steps)
1. Pick an `<id>`: lower case, digits and `-`, the same text in every place below.
2. Copy `hardware/boards/yd-esp32-s3-n16r8/` to `hardware/boards/<id>/` and edit `board.md`. Every unknown value stays `TBD (<who decides>)`; never guess a pin, dimension or rating.
3. Choose TX, RX and DE GPIOs. Check them against the avoid list in the board page (strapping, USB, flash, PSRAM, UART0, on-board LED) and the module datasheet.
4. Write the firmware overlay `firmware/matter/boards/<id>/sdkconfig.board` following `firmware/matter/boards/README.md` (`TBD (023)`). That is a firmware-dev change; product-dev does not edit `firmware/`.
5. **The pin overlay is bus-touching: it needs a `firmware-reviewer` pass** before it is used on a live bus.
6. Add the pin table for the board to [wiring.md](../docs/hardware/wiring.md) and a WireViz harness (copy `wiring.yml`, edit the connector); re-render.
7. Add the board to the BOM ([BOM.md](../docs/hardware/BOM.md) section 5).
8. Add the board's rows to the [measurement worksheet](../docs/hardware/measurement-worksheet.md) and have the user fill them.
9. Add an enclosure params file (task 027) once the measurements exist.
10. Bench test with A / B disconnected, then the installer checks (task 022).

## Add an RS485 module
1. Copy `rs485/max3485.md` to `rs485/<module>.md` and fill the facts. Apply the buying criteria and arrival tests of [max3485](rs485/max3485.md) first.
2. No firmware change is needed for another module with the same logic wiring (RO direct, DE + /RE to RTS with 10 kΩ pull-down, VCC from 3V3). Anything else is bus-touching and goes to the architect and `firmware-reviewer`.
3. Add a second wiring YAML and a BOM table next to the existing ones.

## Rules for every page here
- Facts only from the wiki or the user's measurements; inferred items are marked *(inferred)*.
- Wherever flashing or installation is mentioned: never touch "+ A B -" or CP; A / B only with the node unpowered and mains off; flash only with A / B disconnected; BOOT only while the node runs; never mains inside the printed case.

## TBD list
- `firmware/matter/boards/README.md` and the overlay: TBD (023).
