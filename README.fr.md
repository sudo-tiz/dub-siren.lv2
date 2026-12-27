# Dub Siren

Instrument LV2 monophonique pour créer des sirènes dub. Joue-le au clavier MIDI ou depuis un séquenceur, puis façonne le son avec un balayage cyclique de hauteur et un écho intégré.

[English](README.md)

## Installation

### Depuis une release — recommandé

Télécharge `dub-siren-lv2-linux-x86_64.tar.gz` depuis la page GitHub Releases du projet, puis installe le bundle :

```sh
mkdir -p ~/.lv2
tar -xzf dub-siren-lv2-linux-x86_64.tar.gz -C ~/.lv2
```

### Depuis les sources

Sous Debian ou Ubuntu, installe les dépendances puis lance :

```sh
sudo apt install build-essential pkg-config lv2-dev
make install
```

## Utilisation

Rescanne les plugins dans ton DAW, charge **Dub Siren** sur une piste instrument et joue des notes MIDI. Ajuste la vitesse et la plage du balayage, la forme d’onde, l’attaque et le relâchement, le temps, le feedback et le mix de l’écho, ainsi que le niveau de sortie.

Sous licence GPL-3.0-only. Voir [LICENSE](LICENSE).
