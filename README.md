# ESP32-H2 Matter heating relay

This PlatformIO project creates a Matter-over-Thread device with four
Matter On/Off endpoints. The endpoints can control four relay outputs and
are intended to be commissioned into Home Assistant.

## Features

- ESP32-H2 Matter-over-Thread.
- CHIPoBLE commissioning.
- Four Matter `OnOffPlugin` endpoints.
- Relay states restored from NVS after restart.
- Unique Matter discriminator and setup PIN generated once per board.
- Serial output with the manual pairing code and QR code URL.
- Matter commissioning status printed every 10 seconds.

## Hardware

The default relay pins are:

| Endpoint | GPIO |
| --- | --- |
| 1 | 4 |
| 2 | 5 |
| 3 | 6 |
| 4 | 7 |

Change `relayPins` in `src/main.cpp` if the relay board uses different
GPIOs.

The relay outputs are active-low by default:

```cpp
constexpr bool RELAY_ACTIVE_LOW = true;
```

Set it to `false` for relay modules that activate with GPIO HIGH.

Verify the relay board's voltage levels and whether optocouplers or
additional driver transistors are required. Do not connect mains voltage
directly to ESP32 GPIO pins.

## Prerequisites

- Windows, macOS, or Linux.
- PlatformIO Core or PlatformIO IDE.
- An ESP32-H2 board such as ESP32-H2-DevKitM-1.
- A USB data cable.
- A Home Assistant installation with:
  - the Matter integration,
  - a Matter Server,
  - and a Thread border router.
- A phone or other Matter commissioner for first-time setup.

To verify PlatformIO is available:

```powershell
pio --version
```

If `pio` is not on `PATH`, the examples below use:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" --version
```

Replace `$env:USERPROFILE\.platformio\penv\Scripts\pio.exe` with the
PlatformIO executable path on your system.

## Build

Build the firmware:

```powershell
pio run -e esp32-h2-devkitm-1
```

Or explicitly:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e esp32-h2-devkitm-1
```

The firmware is written to:

```text
.pio/build/esp32-h2-devkitm-1/firmware.bin
```

The project uses the Matter partition table from
`board_build.partitions = matter.csv`.

## Flash

Connect the ESP32-H2 by USB and put it in download mode if its board
does not enter that mode automatically. The PlatformIO upload command
uses the configured board and serial port:

```powershell
pio run -e esp32-h2-devkitm-1 -t upload
```

Or:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e esp32-h2-devkitm-1 -t upload
```

To build and upload in one command:

```powershell
pio run -e esp32-h2-devkitm-1 -t upload
```

If upload selects the wrong port, list available ports:

```powershell
pio device list
```

Then specify a port temporarily:

```powershell
pio run -e esp32-h2-devkitm-1 -t upload --upload-port COM5
```

Replace `COM5` with the board's actual serial port.

## Serial monitor

Open the serial monitor:

```powershell
pio device monitor -b 115200
```

Or specify a port:

```powershell
pio device monitor -b 115200 -p COM5
```

Exit the monitor with `Ctrl+C`.

## Erase and factory reset

Erasing the device removes the firmware, Matter fabric, Thread credentials,
relay state, and generated Matter discriminator/PIN.

### Erase flash only

PlatformIO:

```powershell
pio run -e esp32-h2-devkitm-1 -t erase
```

Or:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e esp32-h2-devkitm-1 -t erase
```

The erase command removes flash contents but does not rebuild or reinstall
the firmware. Upload the firmware again afterward:

```powershell
pio run -e esp32-h2-devkitm-1 -t upload
```

### Erase and upload

```powershell
pio run -e esp32-h2-devkitm-1 -t erase
pio run -e esp32-h2-devkitm-1 -t upload
```

After this procedure, the board generates new unique commissioning
credentials and waits for a new Matter commission.

If PlatformIO cannot select the board:

```powershell
pio run -e esp32-h2-devkitm-1 -t erase --upload-port COM5
pio run -e esp32-h2-devkitm-1 -t upload --upload-port COM5
```

## Unique Matter credentials

At the first boot after a flash erase, the firmware generates:

- a random 12-bit Matter discriminator,
- a random valid Matter setup PIN.

It stores both values in NVS under:

- `matterDisc`
- `matterPin`

The credentials remain unchanged across normal resets and firmware
uploads. They are regenerated only after the NVS/flash partition is
removed or the credentials are otherwise deleted.

The generated credentials are printed on serial after `Matter.begin()`:

```text
Matter discriminator: ...
Matter setup PIN: ...
Manual pairing code: ...
QR code URL: ...
```

The manual pairing code and QR code URL are two representations of the
same Matter commissioning payload. Scan the QR code or enter the manual
code and setup PIN, not both representations simultaneously.

## Commission into Home Assistant

1. Install and configure a Thread border router in Home Assistant.
2. Ensure the Matter integration and Matter Server are available.
3. Flash and boot the ESP32-H2.
4. Open the serial monitor and wait for:

   ```text
   Matter: commissioned=no, Thread=connected, online=no
   Manual pairing code: ...
   QR code URL: ...
   ```

5. In Home Assistant, open
   **Settings -> Devices & services -> Add integration -> Matter**.
6. Choose to add another Matter device.
7. Scan the QR code or enter the manual pairing code and setup PIN.
8. Select the existing Home Assistant Thread network when prompted.
9. Keep the ESP32-H2, phone, and Thread border router close during the
   first commissioning attempt.

After successful commissioning, the serial monitor should report:

```text
Matter: commissioned=yes, Thread=connected, online=yes
```

The Matter node should then expose four On/Off entities.

## Development workflow

Clean generated build state:

```powershell
pio run -e esp32-h2-devkitm-1 -t clean
```

Build and upload:

```powershell
pio run -e esp32-h2-devkitm-1 -t upload
```

Build and open the serial monitor:

```powershell
pio run -e esp32-h2-devkitm-1 -t upload
pio device monitor -b 115200
```

## Troubleshooting

### `Matter-over-Thread is not supported`

The selected board/build does not have Matter-over-Thread enabled. Confirm
the environment is `esp32-h2-devkitm-1` and that PlatformIO is using the
correct framework.

### `CHIPoBLE commissioning is disabled`

The Matter build does not include CHIPoBLE. This project requires
CHIPoBLE for the commissioning procedure described above.

### `Failsafe timer expired`

A commissioning attempt did not finish within Matter's failsafe period.
Try a single new attempt with:

- the board close to the Thread border router,
- the phone close to the board,
- no second Matter commissioning window open,
- and a fresh QR/manual code after erase or factory reset.

### `commissioned=yes, Thread=connected, online=no`

The device has a Matter fabric and Thread route, but it does not yet have
a usable controller session. Check:

- Thread border-router availability,
- Matter Server availability,
- and that the Matter Server did not reject or remove the node.

### `Thread=not connected`

Check the OpenThread border router and Thread network. If the board was
commissioned earlier, it may need a full erase and a new Matter
commissioning attempt.

### Device is missing from Home Assistant

Check the Matter Server logs for discovery or commissioning errors.
The serial log proving `commissioned=yes` and `online=yes` is not enough
by itself to prove Home Assistant has completed node registration.

## Safety

The ESP32-H2 and relay module must share a safe, isolated power design.
Do not connect mains voltage directly to the ESP32-H2 or its GPIO outputs.
Use an appropriately rated relay module and isolation for the controlled
load.
