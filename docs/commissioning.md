# Commissioning guide

Short path: [cookbook](cookbook.md)

**Audience:** whoever adds the node to a Matter controller.
**Status:** DRAFT. Label and code details wait for task 024. The list is at the end.
The node must already be flashed ([flashing](flashing.md)) and installed ([installer guide](installer-guide.md)).

## 1. Prerequisites

Check each before you start.

1. The Wi-Fi network has a **2.4 GHz** SSID. The node does not use 5 GHz.
2. The phone has **Bluetooth** and **Location** on, and the app has Nearby devices / Location permission.
3. The controller (hub or server) is on the **same LAN** as the node.
4. **IPv6** and **mDNS** work on the LAN.
5. **AP / client isolation** is off on the router.
6. Signal at the node is better than about -70 dBm *(external rule of thumb)*.

Source: wiki `concepts/dev-environment`, "SmartThings commissioning gotchas" *(external)* and "Router fix".

## 2. Setup code

1. Take the QR code or the 11-digit manual code from the **label** (sticker in the case, or the card).
2. Label layout: `TBD (024 label layout)`.
3. The BLE commissioning window is open for about 15 minutes after power-up *(external)*.
4. After a factory reset the window opens again (reset: [user guide](user-guide.md#4-factory-reset); safety rule applies).
5. With `fctry` the console does not print the setup codes. It prints `dmt-matter fabrics=<n> discriminator=<d>`; `<d>` must equal the label (`production/test-plans/p2-factory-data.md` T1.3). Before `fctry`, the console prints the codes while the node has no pairing (wiki `concepts/firmware-architecture` section 5).

## 3. SmartThings (the site controller)

1. Open the SmartThings app and add a device by scanning the QR code.
2. A "not certified" prompt is expected. Continue *(external)*.
3. Expected result: **one** device with modes Heat / Cool / Off and fan off / low / high / auto.
4. The fan "off" entry is refused by the node (see [user guide](user-guide.md#2-known-quirks)).
5. Rename the device in the app. The node reports no product, vendor or serial names.

Source: wiki `concepts/firmware-architecture` section 5, "SmartThings rendering" *(external)*; `tasks/024-factory-data-qr.md` F3.

## 4. Home Assistant

1. Home Assistant with `python-matter-server` is the reference controller (PR11).
2. Add the Matter device in Home Assistant and scan the QR code.
3. The entities appear: thermostat (room temperature, setpoint, mode) and fan.
4. Server setup facts are in wiki `concepts/dev-environment`, "Matter controllers". They are not repeated here.

## 5. Apple Home and Google Home

1. Behaviour with an uncertified device is uncertain *(external)*.
2. Google Home needs a developer-console project for uncertified devices *(external)*.
3. Not verified for this node: `TBD (user test)`.

## 6. More than one controller (multi-admin)

Possible *(external, unverified)*. Not tested for this node: `TBD (user test)`.

## 7. If commissioning fails

1. Go through section 1 again.
2. Check that the node is not already paired to another controller. If it is, a factory reset is needed: [user guide](user-guide.md#4-factory-reset). Disconnect A/B first.

## TBDs in this file
- Label layout: `TBD (024 label layout)`.
- Apple / Google / multi-admin results: `TBD (user test)`.
