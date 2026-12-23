# Rainspire · 雨钟塔

[简体中文](README.md)　·　**English**　·　[日本語](README.ja.md)

**A 2.5D tower-climbing RPG for ESP-Mosaico** · 12 floors · 3 endings · English, Japanese and Simplified Chinese text · Japanese voices

[Download the firmware](https://github.com/FadingFarAway/rainspire-esp-mosaico/releases/latest) · [Install and update](#install-and-update) · [Build from source](#build-from-source)

> To Asumi, 7 South Lane.<br>
> The courier reads her own name on the envelope. Midnight is still a minute away, but the clock tower has already struck twelve.

<p>
  <img src="docs/en-title.png" alt="Asumi in front of the harbor clock tower" width="32%">
  <img src="docs/en-rain.png" alt="The first floor, with the clockmaker, a yellow key and rain spirits" width="32%">
  <img src="docs/en-clash.png" alt="Asumi striking a rain spirit" width="32%">
</p>

These frames come from the board edition’s 480 × 480 RGB565 framebuffer. The game draws each scene in real time, from the courier’s equipment to the light on the puddles and the hands of the clock.

## Choose a language in 1.1.9

Tap the [globe in the upper right](docs/language.png) on the title screen and select **English**, **日本語** or **简体中文**. With a controller, press Up from the first title option and confirm. During play, use **Menu → Language**. Changes take effect immediately and persist across restarts. Older saves open in Simplified Chinese. The voice track stays in Japanese.

A red exclamation mark flags enemies you cannot beat yet. Check your keys and crafting materials in the menu. In battle, watch Asumi lunge, take or block the counterattack, then leap into her finishing cut. HP bars move with each hit.

## Your first delivery

Choose **New Journey** to start. Talk to the clockmaker, then head left for the yellow key. Hot tea restores HP, whetstones raise attack, and brass buckles raise defense. If a fight costs more HP than you wanted to spend, you can undo the move.

- **Letters and choices** — Help the clockmaker and the ferryman as you cross the harbor, the furnace and the moon tower. Find the torn letters and repair the pocket watch to revisit earlier stops.
- **Crafting and equipment** — On the second floor, make your first piece of gear or save the materials for another recipe. Try on weapons, capes and accessories in the workshop. Tap Asumi to turn her around.
- **Weather and sound** — Wind and precipitation change in intensity. Watch lightning over the harbor, drifting embers in the furnace and snow squalls near the summit. The game plays all 46 synthesized Japanese voice lines, four music tracks and 13 sound effects offline.

## Controls

| Action | How to play |
| --- | --- |
| Move | Tap the ground beside Asumi or swipe up, down, left or right on the map. One swipe moves one tile, even if you hold your finger down or reverse direction. |
| Talk, pick up items, open doors or take stairs | Step toward the target. Tap to advance dialogue or use **Skip** at the top right to skip the scene. |
| Fight | Step toward an enemy to start a winnable fight automatically. If you cannot pierce its defense or would run out of HP, you stay on the map. The message shows how much attack or HP you need. You lose no HP. |
| Craft, read letters or undo | Tap the keys, the envelope or **Undo** on the bottom bar. You can undo up to 128 moves in the current session. |
| Menu | Tap **Menu** at the bottom right or press the AI button on the side of the main board. Adjust language, sound, battle speed, lighting and vibration here. |
| Two-button interaction module | Left goes back, right confirms. Use the touchscreen to move. |
| Joystick module | For calibration, rotate the stick around the rim and release it to center. Move with the stick. Press 1 or B to confirm, 2 to go back, 3 to undo and 4 for the menu. |
| Key matrix | The first three rows are **Undo / Up / Menu**, **Left / Confirm / Right** and **Back / Down / Confirm**. |

When several modules are connected, the joystick takes priority, followed by the key matrix and the two-button module. Touch controls also work without a recognized module. The matrix defaults to 4×4. A descriptor that explicitly identifies a 3×3 module selects the smaller layout.

<p>
  <img src="docs/en-snow.png" alt="Snow blowing across the entrance to the tower" width="32%">
  <img src="docs/en-warning.png" alt="A map warning that Asumi needs one more HP to win" width="32%">
  <img src="docs/en-menu.png" alt="Pause menu with separate lighting and vibration settings" width="32%">
</p>

Movement, pickups, locks, hits and combat warnings use different vibration lengths. Select **Vibration** to toggle vibration. For fewer flashes, set **Lighting** to **Soft**. The game saves progress to the board’s NVS at key events, on floor changes and when you open the menu. To exit, choose **Save & Return**, then **Device Menu**.

## Install and update

**Installation replaces the current main application.** Check the hardware and partition layout below. Back up your existing application if you want to restore it later. The release is a locally built, unsigned ESP-Iris update bundle for compatible devices that accept local updates.

| Item | Requirement |
| --- | --- |
| Main board | ESP-Mosaico with ESP32-S31, 16 MiB flash and 32 MiB PSRAM |
| Display and audio | CO5300 480 × 480 touchscreen and ES8311 audio codec |
| Firmware contract | `esp-mosaico/v2`, Recovery ABI 2, Vibe Mode ≥ 0.3.0 |
| Application partition | `main_app` starting at `0x210000` with size `0xDF0000` |
| Partition table SHA-256 | `8d28cdded305dd5f31c4a2aec315e4577e8e55f8ade887775d543306e6eb59a6` |

1. Download `rainspire.irisfw` and `rainspire.irisfw.sha256` from [Releases](https://github.com/FadingFarAway/rainspire-esp-mosaico/releases/latest). Run `shasum -a 256 -c rainspire.irisfw.sha256` in the download directory.
2. Connect the board with a USB data cable. Enter Vibe Mode for the first installation. Check the product and partition table. If your board has the older, smaller application partition, consult [the official recovery guide](https://github.com/esp-mosaico/esp-mosaico-utils/blob/main/mosaico-tools/docs/recovery.md) before proceeding. Stop if the layout differs.
3. Select the board and import the bundle using the [ESP-Iris update procedure in Mosaico Tools](https://github.com/esp-mosaico/esp-mosaico-utils/blob/main/mosaico-tools/docs/device-operations.md). With a single compatible board connected, you can run the following command in the configured official tools environment. Substitute the actual download path.

```sh
python mosaico.py iris system-update --bundle /path/to/rainspire.irisfw
```

Wait for the write, automatic restart and health check to finish. Never write the `.irisfw` bundle directly to raw flash. Rainspire keeps the ESP-Iris USB maintenance interface available during play, so the computer can request Vibe Mode for subsequent updates.

## Build from source

The tested macOS setup uses C++17, the ESP-IDF 6.2 preview toolchain and ESP32-S31 support. This repository includes the game source and packed resources. Prepare the SDK, toolchain and Espressif dependencies separately.

| Path under `RAIN_SDK` | Contents |
| --- | --- |
| `idf/`, `esp-tools/`, `env/`, `idfexport.sh` | ESP-IDF, tools, Python environment and environment setup script |
| `bsp/` | [esp-mosaico-bsp](https://github.com/esp-mosaico/esp-mosaico-bsp), tested at `22db95359342` |
| `vendor/` | [esp-mosaico-utils](https://github.com/esp-mosaico/esp-mosaico-utils), tested at `6dd969546739`, including ESP-Iris and mosaico-tools |
| `.venv/` | Python environment for the ESP-Iris tools and serial client |

```sh
export RAIN_SDK="$HOME/esp/mosaico"
./device/test.sh
./device/build.sh
python3 -B device/verify.py --assets assets/rain.bin
```

`device/components.lock` lists the cached dependency versions. The first build copies them from the local Espressif Component Manager cache. You can also set `RAIN_COMPONENTS` to a prepared dependency tree containing the matching `espressif__*` directories.

Tests check translations, format fields and font coverage, replay touch input and save recovery in all three languages, and run 24 battle scenarios. They also cover controller detection, RGB565 output, vibration and weather. The build produces `out/device/rainspire.irisfw` and `out/device/rainspire.bin`. Building and verifying work offline without connecting to the board.

### Update while Rainspire is running

After building locally, set the USB serial number of the target board and request installation.

```sh
export BOARD_SERIAL='REPLACE_WITH_BOARD_USB_SERIAL'
"$RAIN_SDK/.venv/bin/python" -B device/update.py --serial "$BOARD_SERIAL" --install
```

The script checks both USB endpoints, device identity, the running application and the partition layout. It asks Rainspire to enter maintenance mode, updates only `main_app`, then verifies the booted image and continuous frame output. Omit `--install` for a read-only check. By default, the script skips an identical image. Updating restarts the game, so save your progress first.

## Credits

Thanks to the ESP-Mosaico team for maintaining the board support package, ESP-Iris and development tools. Rainspire is an independent game with no official endorsement. The game uses glyphs from Noto Sans CJK SC and Noto Serif CJK SC. See the [font license](assets/FONT-LICENSE.txt).
