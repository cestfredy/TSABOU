# La pièce : la salle informatique

## La salle et la personne servie

- **La salle :** [À REMPLIR : laquelle, où (bâtiment, étage), à quoi elle sert d'habitude].
- **La personne servie :** [À REMPLIR : qui, son rôle dans la maintenance de cette salle ; une personne réelle, hors de la classe, qui fera l'essai en fin de projet].
- **L'usage, en une phrase :** chaque matin, elle reçoit la liste des postes signalés en panne, les rejoint dans l'ordre de son choix et valide chacun en touchant son écran ; la salle virtuelle lui sert à [À REMPLIR : préparer sa tournée, apprendre la numérotation des postes, former un remplaçant...].

## Le relevé

- **Date du relevé :** [À REMPLIR]
- **Par :** [À REMPLIR]
- **Instrument :** mètre ruban de [À REMPLIR] m, lecture au centimètre.
- **Méthode :** chaque cote est prise deux fois ; si les deux lectures diffèrent de plus d'un centimètre, on la reprend une troisième fois. Les cotes de la salle sont intérieures, de mur à mur, au niveau du sol.

## Le plan coté

Vu de dessus. Repère : origine au coin du mur gauche et du mur du fond, au sol ; x vers le mur droit, z vers le mur d'entrée.

```
                 mur du fond (tableau)                 
   (0,0) +-----------[  tableau  ]------------------+  
         |                                          |  
         |                                          |  fenêtre 2
   mur   |                                          ||
 gauche  |                                          |  mur droit
         |                                          ||
         |                                          |  fenêtre 1
         | mètre virtuel                            |  
         |   ==                                     |  
         +-----[ porte ]----------------------------+  
                 mur d'entrée                          
```

Chaque cote porte le nom de sa ligne dans `data/piece.txt`. Une valeur changée ici se change aussi là.

| N° | Cote | Nom dans `data/piece.txt` | Valeur (m) |
|---|---|---|---|
| 1 | Longueur intérieure (mur d'entrée, de coin à coin) | `longueur` | [À REMPLIR] |
| 2 | Largeur intérieure (mur gauche, de coin à coin) | `largeur` | [À REMPLIR] |
| 3 | Hauteur sous plafond | `hauteur` | [À REMPLIR] |
| 4 | Largeur de la porte | `porte_largeur` | [À REMPLIR] |
| 5 | Hauteur de la porte | `porte_hauteur` | [À REMPLIR] |
| 6 | Du coin gauche au bord gauche de la porte | `porte_depuis_coin` | [À REMPLIR] |
| 7 | Largeur d'une fenêtre | `fenetre_largeur` | [À REMPLIR] |
| 8 | Hauteur d'une fenêtre | `fenetre_hauteur` | [À REMPLIR] |
| 9 | Allège (du sol au bas de la fenêtre) | `fenetre_allege` | [À REMPLIR] |
| 10 | Du mur d'entrée au bord de la 1re fenêtre | `fenetre1_depuis_coin` | [À REMPLIR] |
| 11 | Du mur d'entrée au bord de la 2e fenêtre | `fenetre2_depuis_coin` | [À REMPLIR] |
| 12 | Largeur du tableau | `tableau_largeur` | [À REMPLIR] |
| 13 | Hauteur du tableau | `tableau_hauteur` | [À REMPLIR] |
| 14 | Du sol au bas du tableau | `tableau_depuis_sol` | [À REMPLIR] |
| 15 | Du coin gauche au bord gauche du tableau | `tableau_depuis_coin` | [À REMPLIR] |

Si la salle diffère de ce modèle (une seule fenêtre, la porte sur un autre mur, des piliers), le dire ici : le code de `src/piece/` sera ajusté à la vraie salle, jamais l'inverse.

Pour les jalons suivants, il faudra aussi : les rangées de tables (nombre, longueur, profondeur, hauteur, allée entre deux rangées), les postes et leur numérotation, le passage des câbles au sol.

## Les photos

Prises par l'équipe le [À REMPLIR], réduites à moins de 500 Ko chacune (les originaux vont dans la release, pas dans l'historique).

| Photo | Ce qu'elle montre |
|---|---|
| `photos/01-entree.jpg` | [À REMPLIR] la salle vue depuis la porte |
| `photos/02-fond.jpg` | [À REMPLIR] le mur du fond et le tableau |
| `photos/03-fenetres.jpg` | [À REMPLIR] le mur des fenêtres |
| `photos/04-metre.jpg` | [À REMPLIR] le mètre ruban posé contre une cote |

## La vérification dans la scène

- Le mètre virtuel (1,00 m, dix segments de 10 cm) est posé au sol, à 30 cm du mur gauche, près de l'entrée.
- Capture des deux yeux à pose fixe : [À REMPLIR : lien vers la capture].
- Écart constaté entre la scène et les cotes : [À REMPLIR : cote vérifiée, valeur dans la scène, écart ; objectif 2 cm au plus].
