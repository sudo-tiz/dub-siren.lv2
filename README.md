# Dub Siren

A monophonic LV2 instrument for dub siren sounds. Play it from a MIDI keyboard or sequencer and shape the siren with a cyclic pitch sweep and built-in echo.

[Français](README.fr.md)

## Install

### From a release — recommended

Download `dub-siren-lv2-linux-x86_64.tar.gz` from the project's GitHub Releases page, then install the bundle:

```sh
mkdir -p ~/.lv2
tar -xzf dub-siren-lv2-linux-x86_64.tar.gz -C ~/.lv2
```

### Build from source

On Debian or Ubuntu, install the build dependencies and run:

```sh
sudo apt install build-essential pkg-config lv2-dev
make install
```

## Use

Rescan plugins in your DAW, load **Dub Siren** on an instrument track, and play MIDI notes. Adjust the sweep rate and range, waveform, attack/release, echo time, feedback, mix, and output level to shape the sound.

Licensed under GPL-3.0-only. See [LICENSE](LICENSE).
