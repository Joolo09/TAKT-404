# TAKT-404

**Unofficial sampler firmware for the M-VAVE FM-1.** Browse WAV files on a USB drive, play 16 pads, write chords in Piano Roll and perform with 49 effects across a four-track sequencer.

[Download the interactive demo](https://github.com/Joolo09/TAKT-404/raw/refs/heads/main/TAKT-404-Demo.html) · [Firmware](TAKT-404-Alpha31.fwsc) · [USB installer kit](docs/TAKT-404-USB.zip) · [Alpha 31 release](https://github.com/Joolo09/TAKT-404/releases/tag/alpha-31)

![TAKT-404 menu, display settings, firmware details and live diagnostics](Settings.png)

## Try it without hardware

Download **TAKT-404-Demo.html** and open the saved file in a modern browser. Tap the pads or use the keyboard rows **1–4**, **Q–R**, **A–F** and **Z–V**. Play the POCKET-90 preview and explore five screens captured from the firmware simulator. The browser plays recorded audio and illustrates the controls. It does not emulate the DSP or flash your device.

## Install Alpha 31

**Experimental build FM-1_90100 for the M-VAVE FM-1 only.** Tested in the simulator. Installation on physical hardware is unverified. Back up your projects and the USB drive’s `/TAKT404/` folder. Have stock firmware and a recovery plan ready.

1. Download and extract the [USB kit](docs/TAKT-404-USB.zip). Verify the firmware against [SHA256SUMS](SHA256SUMS).
2. Disconnect the OTG drive, connect the FM-1 directly to your computer and close other MIDI applications.
3. With Python 3 installed, open a terminal in the extracted folder and run the commands below.
4. Confirm the detected model before proceeding. Stop if anything differs. Keep USB and power connected until the device restarts.

```sh
python3 -m pip install mido python-rtmidi
python3 installer/fm1_install.py TAKT-404-Alpha31.fwsc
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

The static download site lives in [docs](docs). Run `python3 build-demo.py` from the repository root to regenerate the standalone demo.

[Russian quick start](README-RU.txt) · [Russian manual](Guide-RU.html) · [Test report](AUDIT-RU.md)
