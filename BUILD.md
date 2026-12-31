# Building K4 Glow

Use the Raspberry Pi Pico SDK 2.2.0 with its submodules, GNU Arm Embedded toolchain, CMake, Ninja and picotool 2.x. Set `PICO_SDK_PATH` to your SDK checkout. The required Pico-PIO-USB sources are included.

Run from the repository root.

```sh
cmake -S Source/src -B build -G Ninja -DPICO_BOARD=pico2_w -DPICO_NO_PICOTOOL=1 -DCMAKE_BUILD_TYPE=Release
cmake --build build
picotool uf2 convert build/pico_usb_ble_hid_bridge.elf build/K4-Glow-Pico2W.uf2 --family rp2350-arm-s --abs-block
picotool info -a build/K4-Glow-Pico2W.uf2
```

Check for target RP2350 and board pico2_w. The dashboard is a standalone HTML file and needs no build.

## Host tests

```sh
set -e
mkdir -p build
for name in test pair_test lighting_test
do
  cc -std=c11 -O2 -Wall "Source/$name.c" -o "build/$name"
  "./build/$name"
done
```

These cover key mapping, pairing input and simulated lighting transfers. Test pairing, typing, media keys, LED positions, sleep and reconnect on real hardware before relying on a new build.

To verify the distributed files on macOS, run `shasum -a 256 -c SHA256SUMS` from the repository root.
