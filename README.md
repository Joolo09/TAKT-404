# TAKT-404

**Unofficial sampler firmware for the M-VAVE FM-1.** Browse WAV files on a USB drive, play 16 pads, write chords in Piano Roll and perform with 49 effects across a four-track sequencer.

[**Open the web installer · EN / RU**](https://joolo09.github.io/TAKT-404/) · [Download the interactive demo](https://github.com/Joolo09/TAKT-404/raw/refs/heads/main/TAKT-404-Demo.html) · [Firmware](TAKT-404-Alpha34.fwsc) · [USB installer kit](docs/TAKT-404-USB.zip) · [Alpha 34 notes](https://github.com/Joolo09/TAKT-404/blob/main/README.md#new-in-alpha-34)

![TAKT-404 menu, display settings, firmware details and live diagnostics](Settings.png)

## New in Alpha 34

Press **GLO** once for all settings. White 13 opens USB, 14 opens Panel and 15 opens Reset. **Full reset** clears the current session and disables Startup until you explicitly save to Internal again. USB files and calibration are preserved. Turn SELECT for **Settings only**. SAVE confirms and HOME cancels. [Reset guide (RU)](source/Takt31/RESET34-RU.md)

## New in Alpha 32

Capture two BUS 1 settings with **ARP → OCT− / OCT+** and blend them with **SELECT**. Toggle Auto Punch with **ARP → ENV**. In the MIDI menu, turn ALGO to enable CC or USB/TRS tempo follow. These performance settings are temporary. Free-running DJ loops now keep their position when you start a pattern.

[Control guide and CC map (RU)](source/Takt31/LIVE32-RU.md) · [Test report (RU)](audit/alpha32/REPORT-RU.md) · [FX measurements](audit/alpha32/FX32.md) · [Previous Alpha 31 firmware](TAKT-404-Alpha31.fwsc)

## Marching · Sampling and drums

[Watch in English](https://joolo09.github.io/TAKT-404/marching-en.mp4) · [Смотреть на русском](https://joolo09.github.io/TAKT-404/marching-ru.mp4) · [Loop WAV](docs/Marching.wav) · [Kit ZIP](docs/Marching-Kit.zip)

Slice the loop at 00:00. At 00:26, start with empty pads and import the four WAVs from the kit, including the prepared 96 BPM flip. Program the drums at 00:43 and hear the Alpha 31 simulator play the full beat at 01:07.

## Try it without hardware

Download **TAKT-404-Demo.html** and open the saved file in a modern browser. Tap the pads or use the keyboard rows **1–4**, **Q–R**, **A–F** and **Z–V**. Play the POCKET-90 preview and explore five screens captured from the firmware simulator. The browser plays recorded audio and illustrates the controls. It does not emulate the DSP or flash your device.

## Install Alpha 34

**Experimental build FM-1_90100 for the M-VAVE FM-1 only.** Tested in the simulator. Installation on physical hardware is unverified. Back up your projects and the USB drive’s `/TAKT404/` folder. Have stock firmware and a recovery plan ready.

### Web MIDI

1. Open the [HTTPS installer](https://joolo09.github.io/TAKT-404/#install) in Android Chrome with Web MIDI and SysEx, or desktop Chrome or Edge. Disconnect the OTG drive and all other MIDI devices, close other MIDI apps and connect one FM-1 over USB.
2. Select **Connect FM-1** and allow MIDI and SysEx. The installer checks the package hash, its product ID and the UFW checksums before detecting the device.
3. Check the detected model, confirm your backup and select **Install Alpha 34**. Keep the tab open and the cable connected through the restart. Success requires a matching firmware identity after reboot.
4. Only use **Resume** for an interrupted Alpha 34 installation with a compatible loader. The installer rejects incompatible M-VAVE loaders and M-VAVE Open firmware.

### Python fallback

1. Download and extract the [USB kit](docs/TAKT-404-USB.zip). Verify the firmware against [SHA256SUMS](SHA256SUMS).
2. Disconnect the OTG drive, connect the FM-1 directly to your computer and close other MIDI applications.
3. With Python 3 installed, open a terminal in the extracted folder and run the commands below.
4. Confirm the detected model before proceeding. Stop if anything differs. Keep USB and power connected until the device restarts.

```sh
python3 -m pip install mido python-rtmidi
python3 installer/fm1_install.py TAKT-404-Alpha34.fwsc
```

## Find your way around

Tap **GLO** on the home screen. Count the white keys from the left or turn **SELECT** and press **SEL**.

| Key | Mode | Key | Mode |
|---|---|---|---|
| 1 | Piano Roll | 7 | Sample RAM |
| 2 | FX Keys | 8 | MIDI |
| 3 | Steps | 9 | On-device guide |
| 4 | Parts | 10 | Controls |
| 5 | WAV browser | 11 | System |
| 6 | Sound | 12 | Firmware info and diagnostics |

- **Load a sound.** Connect a powered OTG adapter with a FAT32 drive. Open Samples, choose a WAV, pick a destination pad with a white key and press SEL.
- **Write a pattern.** Open Piano Roll, press REC and play a chord. Release the last key to advance. Press REC again to finish, then PLAY. ARP plus a white key jumps to a step.
- **Perform.** Open FX Keys. White keys 1–10 select effects, 11–15 select groups and 16 auditions your pad. ENV switches between Hold and Latch.
- **Keep your settings.** Stop playback and press SAVE in System or Controls. The two groups are stored separately from projects.

## Source and verification

The [application](source/Takt31), [platform](source/base), [installer](installer) and [test logs](audit) are included. Building from source requires a licensed copy of the original font. See [font notes](licenses/TYPEFACE-RU.txt), [licenses](licenses) and the [build guide in Russian](source/BUILD.md).

After setting up the dependencies and TAKT_FONT, run the host checks from the repository root.

```sh
cd source/Takt31
python3 ../base/tools/build.py . --host
python3 tests/system31.py
python3 tests/menu30.py
python3 tests/keys29.py
```

The site uses [Pixelify Sans](docs/Pixelify-OFL.txt). Run `node tests/web-install.mjs` with Node 24 for the simulated USB installation check. The static download site lives in [docs](docs). Run `python3 build-demo.py` from the repository root to regenerate the standalone demo.

[Russian quick start](README-RU.txt) · [Russian manual](Guide-RU.html) · [Test report](AUDIT-RU.md)
