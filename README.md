# Wired to Bluetooth Conversion

**Razer BlackWidow Tournament Edition Chroma · Raspberry Pi Pico 2 W · K4 Glow**

Keep the original switches, USB controller and RGB lighting. The Pico reads the wired keyboard over USB and sends keystrokes to a computer over Bluetooth Low Energy. A standalone Chrome dashboard edits key assignments and lighting profiles. The active profile stays on the Pico when you close Chrome.

This is an experimental DIY project for the **RZ03-0143**. The lighting driver checks for USB ID `1532:0209`. Earlier builds worked for typing on macOS. K4 Glow has passed simulated tests, and its lighting still needs verification on physical hardware.

## Start here

1. Download the repository ZIP from **Code → Download ZIP** and extract it. Keep the [firmware](K4-Glow-Pico2W.uf2) and [dashboard](K4-Glow.html) together.
2. With everything unplugged, verify the USB signals on your keyboard. Wire the Pico as shown below. Leave the original USB cable unplugged.
3. For initial testing, use the Pico's Micro-USB port as the only power source. Physically disconnect external 5 V supplies, including any battery boost converter, before connecting the Pico to a computer.
4. Hold **BOOTSEL** while plugging the Pico into your computer. Release it and copy `K4-Glow-Pico2W.uf2` to the **RP2350** drive.
5. Pair **BlackWidow K4** in Bluetooth settings. If prompted, type the pairing digits on the Razer number row and press Enter.
6. Open `K4-Glow.html` in desktop Chrome. Select **Find K4 BLE → BlackWidow K4 → Load from Pico**. Edit the profile and click **Save to Pico**. The USB button provides a fallback through the Pico's data cable.

See [setup and troubleshooting](START-HERE.txt) for more detail. To revert, flash the [previous K4 FX build](Rollback/K4-FX-Pico2W.uf2) and use its [matching dashboard](Rollback/K4-FX.html).

## Hardware

Use a Pico 2 W, two 27 Ω resistors, a USB data cable, insulated wire and a multimeter. Identify the keyboard's USB lines by continuity with power removed. Wire colors vary.

| Keyboard USB signal | Pico 2 W connection |
| --- | --- |
| D+ | GP0, physical pin 1, through one 27 Ω series resistor |
| D− | GP1, physical pin 2, through the other 27 Ω series resistor |
| Ground | GND, physical pin 3 |
| USB power | VBUS, physical pin 40, for a single USB-powered bench setup within the source's current budget |

The Pico's own Micro-USB connector handles programming and configuration. GP0 and GP1 form a separate USB host port for the keyboard. Never attach a second USB host to those keyboard data lines. Check the combined current draw before increasing RGB brightness.

For portable use, start with a regulated USB power bank. This project does not include a lithium charging or protection circuit. Battery percentage is not implemented.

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
