# User guide

Short path: [cookbook](cookbook.md)

**Audience:** the person who uses the thermostat day to day.
**Status:** DRAFT. Values marked `TBD (<source>)` wait for later tasks. The list is at the end.
Wiring and installation are in the [installer guide](installer-guide.md). Adding the node to an app is in [commissioning](commissioning.md).

## 1. What it does

The node adds your fancoil panel to a Matter app. It shows one thermostat and one fan.

1. **Thermostat modes:** Heat, Cool, Off. There is no Auto.
2. **Setpoint:** in 0.5 degC steps.
3. **Limits:** they come from the panel (today 16-28 degC). A value outside the limits is refused.
4. **Fan:** Low, High, Auto.
5. **Fan Off is refused.** To switch the unit off, set the thermostat mode to Off.
6. **The panel always wins.** If you change something on the panel while an app change is still pending, the app change is cancelled.
7. **Room temperature** shows "unknown" when the node cannot reach the panel (bus offline).

Source: wiki `concepts/firmware-architecture` section 5 (EP1 / EP2, PR2-PR5, PR7 / PR8).

## 2. Known quirks

1. The temperature slider in the app may span 5-40 degC. Only the panel limits are accepted. *(external: depends on the app; wiki "SmartThings rendering")*
2. The app may offer fan "off". The node refuses it. *(external: depends on the app)*
3. Some apps keep the last room temperature on screen instead of "unknown". *(external)*

## 3. Warning: BOOT button

1. Press BOOT only while the node is running.
2. Never hold BOOT while powering up or resetting the node.
3. Reason: BOOT held at power-up or reset means download mode. The RS485 transmitter may then stay enabled on a wired bus *(inferred)*.

Same text as rule 4 of the [installer guide](installer-guide.md#1-hard-rules-read-first).

## 4. Factory reset

1. **Do it only with the A/B bus wires disconnected.** This holds until the bench test 024 T1.5 gives its result: `TBD (024 T1.5)`. Ask the installer to disconnect them (mains off, node unpowered).
2. While the node is running, hold BOOT for the time given in `TBD (024 T1.5)`. Today's code: 5 s (wiki `concepts/firmware-architecture` section 5, "Commissioning").
3. A reset removes all controller pairings.
4. It keeps the setup code (`fctry`; `TBD (024)`).
5. After a reset, add the node to your app again: [commissioning](commissioning.md).

The factory reset has not been run on a device yet (wiki `concepts/productization`, "Risks / open items").

## 5. Setup code

1. Keep the card with the setup code.
2. A sticker with the same code sits in the case recess (`TBD (024 label layout, task 027 recess)`).
3. If you lose both, the node must be re-provisioned with `--first` by the maintainer (`TBD (024)`). That erases all pairings.

## 6. If something is wrong

1. Unplug the node. The panel keeps working on its own.
2. Reconnecting or disconnecting the A/B wires is the installer's job, with the node unpowered and mains off.

## TBDs in this file
- Factory reset hold time and the A/B rule after the test: `TBD (024 T1.5)`.
- What `fctry` keeps and the `--first` re-provisioning: `TBD (024)`.
- Label layout and recess: `TBD (024 label layout, task 027 recess)`.
