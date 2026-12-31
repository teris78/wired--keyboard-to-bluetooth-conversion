<img width="4032" height="3024" alt="IMG_0717" src="https://github.com/user-attachments/assets/e948323a-d256-4bfa-8049-6b1d85c2c72e" />
<img width="4032" height="3024" alt="IMG_0716" src="https://github.com/user-attachments/assets/530efe20-2d0d-4485-8036-bd50b284ee72" />

# Wired to Bluetooth Conversion

**Razer BlackWidow Tournament Edition Chroma · Raspberry Pi Pico 2 W · K4 Glow**

Keep the original switches, USB controller and RGB lighting. The Pico reads the wired keyboard over USB and sends keystrokes to a computer over Bluetooth Low Energy. A standalone Chrome dashboard edits key assignments and lighting profiles. The active profile stays on the Pico when you close Chrome.

This is an experimental DIY project for the **RZ03-0143**. The lighting driver checks for USB ID `1532:0209`. Earlier builds worked for typing on macOS. K4 Glow has passed simulated tests, and its lighting still needs verification on physical hardware.

[Parts list](#parts-list) · [Wiring](#wiring) · [Controls](#controls)

## Start here

1. Download the repository ZIP from **Code → Download ZIP** and extract it. Keep the [firmware](K4-Glow-Pico2W.uf2) and [dashboard](K4-Glow.html) together.
2. With everything unplugged, verify the USB signals on your keyboard. Wire the Pico as shown below. Leave the original USB cable unplugged.
3. For initial testing, use the Pico's Micro-USB port as the only power source. Physically disconnect external 5 V supplies, including any battery boost converter, before connecting the Pico to a computer.
4. Hold **BOOTSEL** while plugging the Pico into your computer. Release it and copy `K4-Glow-Pico2W.uf2` to the **RP2350** drive.
5. Pair **BlackWidow K4** in Bluetooth settings. If prompted, type the pairing digits on the Razer number row and press Enter.
6. Open `K4-Glow.html` in desktop Chrome. Select **Find K4 BLE → BlackWidow K4 → Load from Pico**. Edit the profile and click **Save to Pico**. The USB button provides a fallback through the Pico's data cable.

See [setup and troubleshooting](START-HERE.txt) for more detail. To revert, flash the [previous K4 FX build](Rollback/K4-FX-Pico2W.uf2) and use its [matching dashboard](Rollback/K4-FX.html).

## Parts list

Start with USB power to test typing, pairing and lighting. For a portable build, choose **one** of the power options below.

### Required hardware

| Qty | Part | Purpose |
| ---: | --- | --- |
| 1 | Razer BlackWidow Tournament Edition Chroma, RZ03-0143 | Reuses the original switches, USB controller and RGB LEDs. K4 Glow targets USB ID `1532:0209`. |
| 1 | Raspberry Pi Pico **2 W** (RP2350) | Reads the keyboard over USB and sends keystrokes over Bluetooth LE. The supplied UF2 targets this board. |
| 2 | 27 Ω resistors, ⅛ W or ¼ W | Install one in series with D+ and one in series with D−. |
| 1 | Micro-USB **data** cable | Powers and programs the Pico. For a USB-C computer, use a USB-C to Micro-USB data cable or a suitable adapter. |
| 1 set | Four short insulated wires or the keyboard's existing USB harness | Carries D+, D−, 5 V and ground. Keep the data pair short and together. |
| 1 set | Heat-shrink tubing, insulating spacers and mounting tape | Covers solder joints and secures the Pico clear of the metal plate. |

**Tools** — Phillips screwdriver, soldering iron, solder, wire cutters, wire strippers and a multimeter for continuity and voltage checks.

### Portable power options

**Option A — External power bank.** Use one regulated 5 V USB power bank with the Pico’s Micro-USB cable. Check that the bank can supply the keyboard and Pico together and stays on when the LEDs dim. No internal battery hardware is needed.

**Option B — Internal rechargeable battery.** These parts are for an optional custom installation. Check the available space and the combined current draw with RGB enabled before selecting components.

| Qty | Part | Selection notes |
| ---: | --- | --- |
| 1 | Protected single-cell Li-ion or LiPo pack, 3.7 V nominal, 4.2 V full | A 5,000 mAh pack is an example if it fits without pressure. Choose a pack with documented overcharge, overdischarge, overcurrent and short-circuit protection. |
| 1 | USB-C single-cell charger with a regulated 5 V boost output | Match the charging current to the pack and the continuous 5 V output rating to the measured load. Verify adjustable output with a meter before connecting the electronics. |
| 1 | Three-pin SPDT slide switch | Switches the boosted 5 V output. Use the common terminal and one outer terminal. Choose a DC current rating above the measured peak load. |
| 1 set | Matching battery connector, insulated power leads and strain relief | Verify polarity and keep wires and the pack away from sharp edges, screws and moving parts. |

> [!WARNING]
> The firmware does not protect a lithium cell or measure battery percentage. Use a protected pack. A charger or boost converter alone does not establish that the cell is protected. Keep the keyboard off while charging unless the module explicitly supports simultaneous charging and use. Disconnect external 5 V from VBUS before connecting the Pico's Micro-USB port to a computer.

See the [Pico 2 W power documentation](https://datasheets.raspberrypi.com/picow/pico-2-w-datasheet.pdf) and [lithium battery protection guide](https://learn.adafruit.com/li-ion-and-lipoly-batteries/protection-circuitry).

## Wiring

Identify the keyboard's USB lines by continuity with power removed. Wire colors vary.

| Keyboard USB signal | Pico 2 W connection |
| --- | --- |
| D+ | GP0, physical pin 1, through one 27 Ω series resistor |
| D− | GP1, physical pin 2, through the other 27 Ω series resistor |
| Ground | GND, physical pin 3 |
| USB power | VBUS, physical pin 40, for a single USB-powered bench setup within the source's current budget |

The Pico's own Micro-USB connector handles programming and configuration. GP0 and GP1 form a separate USB host port for the keyboard. Never attach a second USB host to those keyboard data lines. Check the combined current draw before increasing RGB brightness.

## Controls

| Key | Default action |
| --- | --- |
| F1 / F2 / F3 | Mute / volume down / volume up |
| F5 / F6 / F7 | Previous / play or pause / next |
| F11 / F12 | Dim / brighten |
| Right Ctrl + a media or brightness key | Send the original function key |

The **Lighting** tab includes gradients, breathing, reactive lighting, waves, an idle timer and three indicators.

- **Caps Lock** follows the host LED report. The highlight pauses animations. Adjust the LED column if the wrong key lights up.
- **Startup** plays a selected effect for 1–8 seconds.
- **Bluetooth** briefly shows green when ready and blue when waiting. Both colors are editable.

## Development

[Build the firmware and run the tests](BUILD.md) · [Firmware source](Source/src) · [Download checksums](SHA256SUMS)

Hardware reports are welcome. Include the keyboard USB ID, operating system, firmware version and steps to reproduce. Omit pairing codes and personal data.

## Credits and licensing

Based on `pico_usb_ble_hid_bridge`, with [Pico-PIO-USB](https://github.com/sekigon-gonnoc/Pico-PIO-USB), TinyUSB, BlueKitchen BTstack and the Raspberry Pi Pico SDK. The lighting commands use the [OpenRazer driver](https://github.com/openrazer/openrazer/tree/master/driver) as a protocol reference.

See [LICENSE](LICENSE) for the inherited component notices and terms. No new blanket license is assigned. This independent project is unaffiliated with Razer.
