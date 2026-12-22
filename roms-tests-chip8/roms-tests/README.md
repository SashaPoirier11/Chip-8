# ROMs de test CHIP-8 maison

Ces petites ROMs servent à valider les premières étapes avant les ROMs de référence de Timendus.

## 01-boucle.ch8 — 2 octets
Contenu : `12 00`
Instruction : sauter à l'adresse 0x200. Une fois le cycle fetch/decode et l'opcode 1NNN implémentés, PC reste à 0x200 indéfiniment.

## 02-effacer-ecran.ch8 — 4 octets
Contenu : `00 E0 12 02`
Instructions : effacer l'écran, puis boucler à l'adresse 0x202.

## 03-registres.ch8 — 10 octets
Contenu : `60 0A 61 05 80 14 70 05 12 08`
Instructions : V0 = 10, V1 = 5, V0 = V0 + V1, V0 = V0 + 5, puis boucle.
État attendu après les quatre premières instructions : V0 = 20, V1 = 5, VF = 0, PC = 0x208.

## 04-police-0.ch8 — 12 octets
Contenu : `60 00 F0 29 61 0A 62 05 D1 25 12 0A`
Instructions : V0 = 0, I = adresse du caractère 0 dans la police, V1 = 10, V2 = 5, dessiner 5 lignes à (10, 5), puis boucle.
État attendu après le dessin : I = 0x050 si la police commence à 0x050, VF = 0 sur un écran initialement vide, et le chiffre 0 visible à partir de x=10, y=5.

## 05-vide.ch8 — 0 octet
Cas limite de chargement. Le comportement exact dépend du choix retenu : rejet propre recommandé, car il n'y a aucune instruction à exécuter.

## 06-trop-grande.ch8 — 3 585 octets
Cas limite de chargement : un octet de plus que les 3 584 octets disponibles entre 0x200 et 0xFFF. Le chargeur doit la refuser proprement, sans écrire hors de la mémoire et sans la tronquer silencieusement.

## ROMs de référence
Pour les étapes suivantes, utiliser aussi la suite de Timendus :
https://github.com/Timendus/chip8-test-suite
Ordre conseillé : 1-chip8-logo, 2-ibm-logo, 3-corax+, 4-flags, 5-quirks, 6-keypad, 7-beep, 8-scrolling.
