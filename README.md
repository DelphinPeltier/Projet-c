# Moniteur de Ressources Système Linux (C / SDL2)

Projet scolaire (ESGI 2e année) de moniteur de ressources système sous Linux en C, avec interface graphique SDL2 et export/import de snapshots au format CSV.

## Fonctionnalités

- **Mode Live :** CPU (global, par cœur, fréquence), RAM, historique dynamique en courbe, disque, réseau et processus.
- **Mode Archive (CSV) :** sauvegarde de l'état système dans `snapshots/` et relecture depuis un fichier CSV.
- **Configuration :** lecture des paramètres depuis `etc/config.ini`.

## Prérequis

```bash
sudo apt update
sudo apt install -y build-essential libsdl2-dev libsdl2-ttf-dev fonts-dejavu-core zenity
```

## Compilation et utilisation

```bash
make clean
make
./bin/sysmonitor etc/config.ini
```

## Tests

```bash
make test
```

## Auteurs

- **Delphin (Étudiant 1) :** CPU, RAM, historique dynamique, configuration `.ini`, base GUI SDL2, export CSV.
- **Axel (Étudiant 2) :** Disque, réseau, processus, import/relecture CSV.

Plus de détails dans [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

## Licence

Licence MIT — voir [`LICENSE`](LICENSE).


## Programme stress machine 

```
python3 /tmp/stress.py`
```
