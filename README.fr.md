[English](README.md)

# Dub Siren

Sirène dub LV2 monophonique avec MIDI, balayage de hauteur et écho intégré.

![Dub Siren dans Carla](dub-siren_in_carla.png)

## Installation

Télécharger `dub-siren-lv2-linux-x86_64.tar.gz` depuis GitHub Releases, puis l’extraire :

```sh
mkdir -p ~/.lv2
tar -xzf dub-siren-lv2-linux-x86_64.tar.gz -C ~/.lv2
```

Ou compiler depuis les sources sous Debian/Ubuntu :

```sh
sudo apt install build-essential pkg-config lv2-dev
make install
```

Actualiser les plugins et charger Dub Siren sur une piste instrument.

## Utilisation

- **Siren On** fait sonner la sirène jusqu’à sa désactivation.
- **Siren Trigger** la fait sonner tant que la commande est active. L’associer à un bouton MIDI momentané qui envoie 1 à l’appui et 0 au relâchement. L’hôte peut l’afficher comme un interrupteur.
- **Siren Note** règle la note de base de ces deux commandes, de 0 à 127 (69 = La 440 Hz). Le balayage de hauteur s’ajoute à cette note.
- Les notes MIDI gardent leur propre hauteur et prennent la priorité tant qu’elles sont maintenues. Le relâchement et l’écho continuent après la désactivation.

### Presets

Sélectionner un preset dans l’hôte (par exemple Carla ou Ardour) : **Classic Dub**, **Deep Sweep**, **Space Laser**, **Police Wail** ou **Square Alarm**. Ils modifient le son et la note de base sans activer la sirène ; utiliser **Siren Trigger**, **Siren On** ou un clavier MIDI pour la jouer. La hauteur continue à balayer au-dessus de la note choisie.

La sortie peut aussi alimenter un envoi Dub Echo séparé.

Licence : GPL-3.0-only. Voir [LICENSE](LICENSE).
