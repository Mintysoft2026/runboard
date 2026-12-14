# Runboard

Firmware for the **Runboard**: an ESP32 that drives two 64×32 red/green HUB08 LED panels
as a clock, a Vestaboard-style message board (Local API on port 7000) and an animation player.

## Install

**First time (USB):** open the web installer at
**https://mintysoft2026.github.io/runboard/** in Chrome or Edge, plug in the ESP32 and click **Install**.
No Arduino software needed.

**Updates (Wi-Fi):** open `http://runboard.local`, sign in and press **Check for updates**.
Or download `runboard-vX.Y-update.bin` from the [latest release](https://github.com/Mintysoft2026/runboard/releases/latest)
and upload it at `http://runboard.local/update`.

## Which file is which

Each [release](https://github.com/Mintysoft2026/runboard/releases) has:

| File | Use it for |
|---|---|
| `runboard-vX.Y-full.bin` | First install over USB at address `0x0` (bootloader, partitions and app in one file). The web installer uses this. |
| `runboard-vX.Y-update.bin` | Wi-Fi update through `http://runboard.local/update` or **Check for updates**. |
| `SHA256SUMS.txt` | Checksums of both files. |

## For the maintainer: making a release

1. Change `FW_VERSION` in `firmware/Runboard/Runboard.ino` (for example `"1.3"`).
2. Add `release-notes/v1.3.md` with a short bullet list of what changed.
3. Push to `main`. GitHub Actions builds the firmware, creates release **v1.3** with both `.bin` files,
   and updates the installer page and `latest.json`. Every Runboard then sees the update.

The update file the Runboards read is https://mintysoft2026.github.io/runboard/latest.json:

```json
{ "version": "1.3", "date": "2026-12-20", "notes": "…",
  "bin": "https://mintysoft2026.github.io/runboard/firmware/runboard-ota.bin",
  "md5": "…", "release_url": "https://github.com/Mintysoft2026/runboard/releases/tag/v1.3" }
```

The build refuses to publish firmware with a real Wi-Fi password in it. Wi-Fi is set up on the device.

## Building it yourself

See [firmware/Runboard/README.md](firmware/Runboard/README.md) for wiring, libraries and Arduino IDE settings.
The animations come from your own Run-DMD SD card and are not included here.
