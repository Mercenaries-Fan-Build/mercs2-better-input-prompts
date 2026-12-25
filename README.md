# Better Input Prompts

Button prompts in **Mercenaries 2: World in Flames** (PC) that show the key or button you actually have to press.

- Covers vehicle hijacks, the satellite targeting minigame, and prompts in text such as entering a vehicle or using a door.
- In menus such as the wardrobe, shows the keys the game's menus use: the arrows, Space and Escape.
- Keyboard and mouse, PlayStation and Xbox icons.
- Follows your own key and button bindings.
- Switches when you change device.

### Keyboard and mouse

![Keyboard and mouse icons in text prompts, a tank hijack and satellite targeting](docs/keyboard.jpg)

### PlayStation

![PlayStation icons in the same prompts](docs/playstation.jpg)

### Xbox

![Xbox icons in the same prompts](docs/xbox.jpg)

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

## Release

Run the **Release** workflow from the Actions tab with a version such as `0.1.0`, without a leading `v`. It sets that
version in `manifest.yaml` and the plugin, then publishes the Shipment zip and `better_input_prompts.asi`.
