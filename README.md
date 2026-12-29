# Émulateur CHIP-8 en C

Un émulateur CHIP-8 écrit en C99, avec affichage, clavier et son via
SDL2. Il fait tourner les ROMs classiques (Pong, Tetris…) et passe les
ROMs de test de référence de la suite de Timendus.

Projet personnel réalisé en décembre 2026, dans la continuité d'un
compresseur Huffman en C.

## Compilation

Dépendances : un compilateur C, `make`, `pkg-config` et les fichiers de
développement SDL2. Sous Ubuntu / Debian :

```bash
sudo apt install build-essential pkg-config libsdl2-dev
make
```

Cible de débogage avec AddressSanitizer et UndefinedBehaviorSanitizer :

```bash
make debug
```

## Utilisation

```bash
./chip8 chemin/vers/une_rom.ch8
```

La ROM est un binaire brut chargé à l'adresse `0x200`, sans en-tête ;
la taille maximale acceptée est de 3 584 octets. Échap ou la croix de
la fenêtre quittent l'émulateur.

## Clavier

Le pavé hexadécimal d'origine

```
1 2 3 C
4 5 6 D
7 8 9 E
A 0 B F
```

est projeté sur les positions physiques du clavier :

```
1 2 3 4
Q W E R
A S D F
Z X C V
```

Le mapping utilise les scancodes SDL (positions physiques), donc il
reste correct sur un clavier AZERTY : ce sont les positions qui
comptent, pas les lettres imprimées. Par exemple, la touche CHIP-8 `A`
est la touche imprimée `W` sur AZERTY, et la touche `E` est la touche
imprimée `F`.

## Vitesse d'exécution et palette de couleurs

`F1` diminue le nombre d'instruction exécutées entre chaque image 
(1,2,5,10,20,30,60) par défaut on exécute 10 instructions par image.
`F3` augmente le nombre d'instruction exécutées entre chaque image.
`F2` met en pause l'exécution.
`F4` permet de changer la palette de couleurs utilisée pour faire le
rendu de l'écran.

## Sauvegarde et rembobinage

`F5` permet de créer fichier de sauvegarde de l'état de la machine dans 
./saves associé à la ROM chargée. `F6` permet de charger une sauvegarde 
lié à la ROM chargée si elle existe. `F7` permet en maintenant la touche
de rembobiner puis repartir en relachant.

## Architecture

Le cœur de l'émulateur est séparé de la plateforme :

- `chip8.h` / `chip8.c` : la machine virtuelle (mémoire de 4 096
  octets, registres `V0`–`VF`, `I`, `PC`, pile de 16 adresses, timers,
  framebuffer 64×32, état du clavier). Le cœur ne connaît pas SDL ; il
  expose son état et exécute une instruction à la fois.
- `platform.h` / `platform.c` : la plateforme SDL2 (fenêtre 640×320,
  rendu du framebuffer, clavier réel, horloge à 60 Hz pour les timers,
  bip quand le timer sonore est actif).
- `main.c` : le point d'entrée et la boucle principale.

Les timers sont décrémentés à 60 Hz par la plateforme, indépendamment
du nombre d'instructions exécutées par image.

## Choix de quirks

Les variantes historiques du CHIP-8 divergent sur quelques
instructions. Les choix retenus ici, comportement moderne par défaut :

- **Décalages** (`8XY6`, `8XYE`) : `VX` est décalé sur place, `VY` est
  ignoré.
- **Mémoire** (`FX55`, `FX65`) : `I` n'est pas modifié après
  l'opération.
- **Rognage** (`DXYN`) : les pixels qui dépassent les bords sont
  rognés, sans enroulement ; les coordonnées de départ sont prises
  modulo 64 et 32.
- **Attente d'affichage** : aucune ; `DXYN` ne se synchronise pas sur
  le retour de balayage. Certains jeux, comme Pong, peuvent donc
  présenter un léger clignotement des sprites redessinés en XOR.
- **Saut indexé** (`BNNN`) : l'adresse est `NNN + V0`.
- **Attente de touche** (`FX0A`) : attend l'appui puis le relâchement
  de la touche, comme sur la machine d'origine.
- **Opérations logiques** (`8XY1`, `8XY2`, `8XY3`) : `VF` est laissé
  inchangé.
- **Appel machine** (`0NNN`) : non implémenté ; l'émulateur s'arrête
  avec un message d'erreur, comme pour tout opcode inconnu.

## Tests

Validation réalisée avec la
[suite de tests de Timendus](https://github.com/Timendus/chip8-test-suite),
tests 1 à 7 : logo CHIP-8, logo IBM, test des opcodes (corax+), test
des drapeaux, test des quirks (lu en mode CHIP-8 comme profil de
comportement), test du clavier et test du bip. Le test 8 (scrolling)
relève du SUPER-CHIP, hors périmètre.

Presque toutes les ROMs du dossier `programs` du dépôt
[kripod/chip8-roms](https://github.com/kripod/chip8-roms) fonctionnent
également, ainsi que Pong.

## Limites connues

- Pas de SUPER-CHIP ni de XO-CHIP : résolution 64×32 uniquement, pas
  d'opcodes étendus (scrolling, sprites 16×16, police large…).
- Pas de sauvegarde d'état, pas de débogueur intégré, pas de sélecteur
  de ROM : un chemin en argument suffit.
