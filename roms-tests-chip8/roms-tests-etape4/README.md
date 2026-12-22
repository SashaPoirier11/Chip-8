# ROMs de test CHIP-8 — étape 4 (écran)

Ces ROMs n'utilisent pas FX29 : l'adresse du caractère 0 de la police
(0x050) est placée directement dans I avec ANNN. Lancer environ 30 cycles.

## 15-dessin-police.ch8
A050 610A 6205 D125 1208
I = 0x050, V1 = 10, V2 = 5, dessin du chiffre 0 en (10, 5), boucle.
Attendu : le 0 visible à partir de la colonne 10, ligne 5 ; VF = 0 ; PC = 0x208.

## 16-double-dessin.ch8
A050 610A 6205 D125 D125 120A
Le même sprite dessiné deux fois au même endroit.
Attendu : écran de nouveau vide (XOR), VF = 1 (collision), PC = 0x20A.

## 17-bords.ch8
A050 613C 621E D125 1208
Dessin du 0 en (60, 30) : le sprite dépasse à droite et en bas.
Attendu : seuls les pixels dans l'écran sont dessinés (rognage, pas
d'enroulement, pas d'écriture hors tableau), VF = 0, PC = 0x208.
Lancer sous sanitizers : aucune alerte.

## 18-effacer-apres-dessin.ch8
A050 610A 6205 D125 00E0 120A
Dessin du 0, puis 00E0.
Attendu : écran vide, VF = 0 (00E0 ne touche pas VF), PC = 0x20A.
