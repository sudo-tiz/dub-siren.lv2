[Français](README.fr.md)

# Dub Siren

Monophonic LV2 dub siren with MIDI, pitch sweep and built-in echo.

![Dub Siren in Carla](dub-siren_in_carla.png)

## Install

Extract `dub-siren-lv2-linux-x86_64.tar.gz` from the project's GitHub Releases page:

```sh
mkdir -p ~/.lv2
tar -xzf dub-siren-lv2-linux-x86_64.tar.gz -C ~/.lv2
```

Or build from source on Debian/Ubuntu:

```sh
sudo apt install build-essential pkg-config lv2-dev
make install
```

Rescan plugins and load Dub Siren on an instrument track.

## Use

- **Siren On** sounds continuously until switched off.
- **Siren Trigger** sounds while active. Map it to a momentary MIDI button sending 1 on press and 0 on release. The host may display it as a switch.
- **Siren Note** sets the base note for both controls, from 0 to 127 (69 = A 440 Hz). The pitch sweep is added above this note.
- MIDI notes use their own pitch and take priority while held. Release and echo continue after deactivation.

### Presets

Select **Classic Dub**, **Deep Sweep**, **Space Laser**, **Police Wail**, or **Square Alarm** in the host (such as Carla or Ardour). They change the sound and base note without activating the siren; play it with **Siren Trigger**, **Siren On**, or a MIDI keyboard. The pitch continues to sweep above the selected note.

The output can also feed a separate Dub Echo send.

License: GPL-3.0-only. See [LICENSE](LICENSE).
