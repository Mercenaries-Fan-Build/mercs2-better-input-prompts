# Better Input Prompts

Button prompts in **Mercenaries 2: World in Flames** (PC) that show the key or button you actually have to press.

- Covers vehicle hijacks and prompts in text, such as entering a vehicle or using a door.
- Keyboard and mouse, PlayStation and Xbox icons.
- Follows your own key and button bindings.
- Switches when you change device.

![The same five hijack prompts with keyboard, PlayStation and Xbox icons](docs/hijack.jpg)

Hijack prompts: keyboard, PlayStation, Xbox.

![An Exit prompt showing Q, Y and triangle](docs/exit.jpg)

The same door prompt with Use rebound to Q, on an Xbox controller, and with PlayStation icons.

![A Drive Veloce prompt beside a car, showing the triangle button](docs/drive.jpg)

## Install

1. Download the zip from Releases and add it to the Modkit.
2. Install it together with m2-sdk 0.6.5 or later.

## Force one set of icons

1. Open `scripts/better_input_prompts.ini` in the game folder.
2. Set `icons` to `keyboard`, `playstation` or `xbox`. `auto` follows the device you used last.
3. Restart the game.

Use `playstation` if your PlayStation controller shows Xbox buttons. Steam Input and DS4Windows present it to the
game as an Xbox controller. Controllers the game does not recognise show Xbox buttons.

## Build

Needs 32-bit MinGW and [`qm`](https://github.com/Mercenaries-Fan-Build/mercs2-wad-simulator/releases).

```sh
make -C native verify test
qm lint .
qm build . --out build --corpus path/to/workshop_data/lua
```

The icons in `src/icons` are drawn by the program in `art/`. To redraw them:

```sh
cargo run --release --manifest-path art/Cargo.toml
```
