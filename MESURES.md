# Mesures

Chaque chiffre avec sa machine, sa méthode et sa date. Une mesure qui n'est pas ici n'existe pas.

## Le temps d'image (S1)

**Méthode.** Le programme chronomètre chaque tour de boucle complet, de l'attente de trame à la fin de trame (rendu des deux yeux compris). Il ignore les 120 premières trames (nuanceurs et caches froids), relève les 600 suivantes, et écrit la moyenne, le minimum, le maximum et le 95e centile dans `mesures/temps_image.txt`. Salle vide, simulateur NKXR, écart interpupillaire 63 mm, échelle de rendu 1.0, la tête immobile pendant la mesure.

| Membre | Machine (processeur, carte graphique) | API | Rendu par oeil | Moyenne | Images/s | 95e centile | Date |
|---|---|---|---|---|---|---|---|
| Fredy | [À REMPLIR] | [À REMPLIR] | [À REMPLIR] | [À REMPLIR] ms | [À REMPLIR] | [À REMPLIR] ms | [À REMPLIR] |
| Dinel | [À REMPLIR] | [À REMPLIR] | [À REMPLIR] | [À REMPLIR] ms | [À REMPLIR] | [À REMPLIR] ms | [À REMPLIR] |

Les valeurs se recopient depuis `mesures/temps_image.txt`, produit sur la machine de chaque membre.

## L'échelle (S1)

Le mètre virtuel posé au sol, à 30 cm du mur gauche, mesure 1,00 m en dix segments de 10 cm. Vérification : [À REMPLIR : comment on l'a comparé, et l'écart constaté].
