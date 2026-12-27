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
- MIDI notes play independently of these controls. Release and echo continue after deactivation.

The output can also feed a separate Dub Echo send.

License: GPL-3.0-only. See [LICENSE](LICENSE).
