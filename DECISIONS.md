# Décisions

Une décision par semaine au moins : le problème, deux options, le choix, la raison.

## S1 : où vivent les cotes de la salle

**Problème.** La salle doit reproduire les cotes mesurées à 2 cm près, et une cote peut être corrigée après une nouvelle mesure.

**Option A.** Écrire les cotes comme constantes dans le code de la scène.
**Option B.** Les lire dans un fichier de données, `data/piece.txt`, une cote par ligne.

**Choix : B.** Corriger une mesure, c'est changer une ligne, sans recompiler ; le fichier se relit à côté du plan de `docs/PIECE.md`, cote par cote ; et le programme refuse de construire la salle tant qu'une cote manque, ce qui empêche de garder par erreur une valeur provisoire.

## S1 : comment rendre les deux yeux

**Problème.** Chaque oeil a sa pose et sa projection, et les deux images doivent être rendues à chaque trame.

**Option A.** Un seul renderer, dont on change la cible et la caméra entre l'oeil gauche et l'oeil droit.
**Option B.** Un renderer 3D par oeil, chacun avec sa cible hors écran, et un compositeur 2D qui pose les deux images côte à côte.

**Choix : B.** Changer la cible d'un renderer reconstruit son graphe de rendu : le faire deux fois par trame coûterait plus que le rendu lui-même. Avec un renderer par oeil, chaque oeil garde aussi ses propres tampons d'une trame à l'autre. Le prix est la mémoire d'un second renderer ; il sera mesuré au jalon 4, avec le coût de la stéréo.

## S1 : le repère de la salle

**Problème.** Les cotes se prennent depuis des coins, et la scène doit les retrouver sans ambiguïté.

**Option A.** Origine au centre de la salle.
**Option B.** Origine à un coin réel : le coin du mur gauche et du mur du fond, au sol, vu par quelqu'un qui entre.

**Choix : B.** Chaque cote mesurée depuis un coin s'écrit telle quelle dans la scène, sans soustraction ; et l'axe -z est le regard de quelqu'un qui entre, ce qui est aussi le regard par défaut de NKXR.
