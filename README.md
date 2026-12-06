# TSABOU : la salle informatique et les postes en panne (VR-35)

La salle informatique rebâtie en réalité virtuelle, à l'échelle 1, aux cotes mesurées par l'équipe.
Elle sert à la personne chargée de la maintenance : chaque matin, elle reçoit la liste des postes en panne, les rejoint dans l'ordre de son choix et valide chacun en touchant son écran.
Projet ANI-IA-5089 (RIHEN Academy), décembre 2026, sur NKXR et le simulateur, sans casque.

## Construire

Il faut le moteur Nkentseu cloné avec ses sous-modules, et Jenga. Une fois, dans le dossier de Nkentseu :

```
jenga build --target NKRenderer --config Release
jenga build --target NKXR --config Release
```

Puis, à la racine de ce dépôt (si Nkentseu n'est pas dans `C:/tools/Nkentseu`, poser `NKENTSEU_ROOT`) :

```
jenga build --config Release
```

## Lancer

Toujours depuis la racine du dépôt (les données sont lues dans `data/`) :

```
.\Build\Bin\Release-Windows\SalleInfo\SalleInfo.exe
```

Souris : la tête. ZQSD ou WASD : marcher. Échap : quitter.

- `data/piece.txt` : les cotes de la salle, mesurées au mètre ruban (le plan est dans `docs/PIECE.md`).
- `data/reglages.txt` : l'écart interpupillaire, la hauteur des yeux, l'échelle de rendu, la durée de la mesure.
- Le temps d'image est mesuré au démarrage et écrit dans `mesures/temps_image.txt` (voir `MESURES.md`).
- Capture reproductible des deux yeux : `SALLE_POSE_FIXE=1`, `SALLE_CAPTURE=<trame>` (images dans `mesures/`).

## Versions

| Outil | Version |
|---|---|
| Nkentseu (NKXR, NKRenderer, NKRHI) | commit `a2d0e46` du 2 décembre 2026 |
| Jenga | 2.11.0 |

## Vidéo

Le lien sera ajouté avec la release v1.0.

## Documents

[EQUIPE.md](EQUIPE.md) · [DECISIONS.md](DECISIONS.md) · [MESURES.md](MESURES.md) · [CREDITS.md](CREDITS.md) · [docs/PIECE.md](docs/PIECE.md)
