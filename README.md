# esp32-bmc

A small add-on BMC (the remote-management chip on server boards) for any PC with a front-panel power header: power button, status screen and USB keyboard, from a web page. It is for boards with no remote management of their own: after a hard freeze, only the power button helps, and software on the frozen machine can't press it. It has no video and does not speak IPMI.

- **Power:** a short press or a 6 s force off, from a local web page. Both stay locked until you turn on an unlock switch, which lasts 30 s or one press.
- **Status:** an e-ink screen and an RGB LED show whether the server is on, alive and healthy, and whether the internet is up.
- **USB (optional):** the box is also a USB keyboard for the server, and the server sends it a heartbeat over the same cable.
- No cloud and no Home Assistant.

![Screens](docs/screens.png)

*Mock-ups of the screen with made-up values.*

**Status:** the button, the power sensing and the heartbeat work on a real server (Unraid). The boot stages, force off and BIOS typing are not tested on it yet. The box's own case is an unfinished draft: `case/console_case.scad`, for a 2.9" screen ([picture](docs/console-case-draft.png), [screen layout](docs/screens-2.9in.png)). It replaces the older `jetkvm_style_case.scad`.

## How it works

```
 web page ── Wi-Fi ── ESP32-S3 ── 3.5 mm TRS cable ── opto board (inside the server) ── front-panel header
                         └────── USB, optional: keyboard + heartbeat ──────── server
```

Two PC817 optocouplers sit between the ESP32 and the server. One presses the button, in parallel with the case button. The other reads the power LED, in series with the case LED.

| Button | Power sensing |
|---|---|
| ![](docs/circuit-button.png) | ![](docs/circuit-sense.png) |

| The opto board | Installed behind the motherboard tray |
|---|---|
| <img src="docs/photo-board.jpg" height="320"> | <img src="docs/photo-installed.jpg" height="320"> |

The board in the photos has an older label. The design is the same.

## Folders

| Folder | Contents |
|---|---|
| `firmware/` | ESPHome config, screen logic (`rig_status.h`) and the USB keyboard + serial component |
| `pcb/` | opto board v3: KiCad file, Gerbers, and the script that generates it |
| `case/` | OpenSCAD: board mount, PCI slot cover with the jack, and a draft of the box |
| `server/` | heartbeat and clean-stop scripts for the Unraid server |
| `docs/` | images, and the script that draws the screen mock-ups |

## Parts

- ESP32-S3 DevKitC-1 (N16R8, two USB-C ports)
- Waveshare 1.54" black/white e-ink panel (200×200, SSD1681) and an Adafruit eInk Breakout Friend
- 2× PC817C, 1× 330 Ω, 1× 10 kΩ, 2.54 mm pin headers
- 2× 3.5 mm TRS panel jacks and a TRS cable
- a USB supply that stays on when the server is off

## Wiring

**Box to opto board (wire both jacks the same way)**

| Jack | Signal | ESP32 | PCB label |
|---|---|---|---|
| Tip | press | GPIO13 | IO4 |
| Ring | sense | GPIO14 | IO5 |
| Sleeve | GND | GND | GND |

The PCB labels come from an older pin choice. The silkscreen also says `1k` for R1, but fit the 330 Ω there.

**Screen**

| Signal | SCK | MOSI | CS | DC | SRAM CS (held high) | RST | BUSY |
|---|---|---|---|---|---|---|---|
| GPIO | 4 | 6 | 7 | 15 | 16 | 17 | 18 |

**Opto board to the motherboard:** `MB +` / `MB −` of `PWR SW` and `PWR LED` go to the front-panel header, and the case plugs go on `CASE`. The `PWR SW MB −` pin must be on the header's ground pin. The wrong way round, presses do nothing.

**USB:** the ESP32's native port (often labelled `USB`) goes to the server. The other one (`COM`/`UART`) goes to the power supply. The USB cable ties the grounds together, so the optocouplers no longer isolate the two. If the box has its own supply, cut the 5 V wire in the cable to the server.

## Firmware

Made with ESPHome 2026.12.3.

```bash
cd firmware
cp secrets.yaml.example secrets.yaml     # then fill it in
uvx --from 'esphome==2026.12.3' esphome run rig-power-usb.yaml
```

- `rig-power-usb.yaml` is the full version. `rig-power.yaml` is the same without USB.
- **Name your rig** in a file of your own, `firmware/my-rig.yaml` (git ignores it), and run that one instead:

  ```yaml
  substitutions:
    rig: atlas            # on the screen and the web page
    name: atlas-power     # network name of the box
  packages:
    base: !include rig-power-usb.yaml
  ```
- After the first flash, the native USB port is the keyboard, so update over Wi-Fi: add `--device <box_ip>`.
- The web page also shows the live screen image (`/screen.bmp`, behind the same login). `components/screen_web/` serves it and `web_page.js` places it on the page.
- The internet check asks `www.cloudflare.com/cdn-cgi/trace` every 5 minutes, which also returns the public IP shown on the screen.
- Use it only on a trusted network or through a VPN. The web page has a login, but it is plain HTTP.

The screen logic runs on a PC too:

```bash
g++ -std=c++20 -Ifirmware firmware/test/rig_status_test.cpp -o /tmp/t && /tmp/t
```

**Screen states**

| State | Meaning |
|---|---|
| OFF | the power LED is off |
| ON | power is on, and no heartbeat has ever been set up |
| STARTING | power is on, nothing heard yet |
| BIOS | something set up the USB keyboard, but not the serial port |
| BOOTING | the USB serial port was set up too, so an operating system is running |
| ONLINE | a heartbeat in the last 5 minutes |
| SHUTTING DOWN, REBOOTING | the server announced a clean stop |
| NO RESPONSE | no heartbeat, or no boot progress, for 5 minutes (amber LED). It says where a boot got stuck |
| USB UNPLUGGED | the heartbeat stopped and the USB link is gone |

OFF also says whether a clean shutdown was announced. "USB events" on the web page lists what the box saw on the USB link, with times.

The box only reports. It never resets the server by itself.

## Server

`server/heartbeat.sh` runs once a minute and sends the array status and the hottest drive of each pool. The pool names (`mutt`, `cache`) come from the server it was made for, so change them in the script and in `rig_status.h`.

```bash
bash heartbeat.sh -n     # print the line without sending it
```

`server/stop.sh` announces a clean stop. Install it as `/boot/config/stop`, which Unraid runs at the start of every shutdown or reboot. If you already have that file, add to it instead.

Settings worth checking:

- **BIOS:** turn off "Wait For 'F1' If Error", or the server may stop at boot without a keyboard.
- **Unraid 7.4:** Settings → Power Options → Power Button. With `Ignore`, a stray short press does nothing while the server runs, and it still turns on a server that is off.

## License

MIT, see `LICENSE`. The font in `firmware/fonts/` is DejaVu Sans Bold, under its own free license (<https://dejavu-fonts.github.io/License.html>).
