# ROMs de test CHIP-8 — étape 3

Ces ROMs complètent `01-boucle.ch8` et `03-registres.ch8` de l'archive
précédente. Sauf mention contraire, lance 30 cycles : chaque programme
termine sur une boucle sur lui-même, donc l'état final est stable.

## Déjà dans l'archive précédente

- `01-boucle.ch8` : `1NNN`, `PC` reste à `0x200`.
- `03-registres.ch8` : `6XNN`, `8XY4` sans retenue, `7XNN`, puis boucle.
  État attendu : `V0 = 20`, `V1 = 5`, `VF = 0`, `PC = 0x208`.

## 07-appel-retour.ch8

Contenu : `2208 6101 1204 0000 6202 00EE`

Teste `2NNN` et `00EE`. Le sous-programme met `V2 = 2`, le retour reprend
à `0x202`, qui met `V1 = 1`, puis boucle à `0x204`.

État attendu : `V1 = 1`, `V2 = 2`, `SP = 0`, `PC = 0x204`.

## 08-conditions.ch8

Contenu : `600A 610B 300B 6201 400A 6302 5010 6403 9010 64FF 300A 65FF
400C 65EE 610A 5010 65DD 9010 6505 1226`

Teste `3XNN`, `4XNN`, `5XY0` et `9XY0`, chacun dans le cas vrai et dans le
cas faux. Les valeurs `FF`, `EE` et `DD` ne doivent jamais apparaître.

État attendu : `V0 = 10`, `V1 = 10`, `V2 = 1`, `V3 = 2`, `V4 = 3`,
`V5 = 5`, `PC = 0x226`.

## 09-arithmetique-drapeaux.ch8

Contenu : `60C8 6164 8014 82F0 600A 6114 8015 83F0 600A 6114 8017 84F0
600B 8006 85F0 60C1 800E 86F0 1224`

Teste la retenue de `8XY4` (200 + 100), l'emprunt de `8XY5` (10 - 20),
la soustraction inverse `8XY7` (20 - 10), le décalage à droite `8XY6`
(11 >> 1) et le décalage à gauche `8XYE` (0xC1 << 1). Après chaque
opération, `VF` est copié dans un registre par `8XY0` pour garder la trace.

État attendu : `V0 = 130`, `V1 = 20`, `V2 = 1` (retenue),
`V3 = 0` (emprunt), `V4 = 1` (pas d'emprunt), `V5 = 1` (bit sorti à
droite), `V6 = 1` (bit sorti à gauche), `VF = 1`, `PC = 0x224`.

## 10-logique.ch8

Contenu : `603C 610F 8011 8200 603C 8012 8300 603C 8013 8400 6F01 60FF
7001 121A`

Teste `8XY1` (OU), `8XY2` (ET), `8XY3` (XOR) et `8XY0` (copie), avec
`V0 = 0x3C` et `V1 = 0x0F`. À la fin, `VF` est mis à 1 puis `7XNN` fait
passer `V0` de 255 à 0 : `VF` doit rester à 1, car `7XNN` ne touche pas
au drapeau.

État attendu : `V0 = 0`, `V1 = 15`, `V2 = 0x3F`, `V3 = 0x0C`,
`V4 = 0x33`, `VF = 1`, `PC = 0x21A`.

## 11-saut-indexe.ch8

Contenu : `6004 B206 61FF 61EE 61DD 6101 120C`

Teste `BNNN` : `V0 = 4`, donc le saut va à `0x206 + 4 = 0x20A`. Les trois
valeurs `FF`, `EE`, `DD` ne doivent jamais apparaître dans `V1`.

État attendu : `V0 = 4`, `V1 = 1`, `PC = 0x20C`.

## 12-I-aleatoire.ch8

Contenu : `A345 C20F C300 1206`

Teste `ANNN` et `CXNN`. La valeur exacte de `V2` dépend du tirage, mais
elle doit être entre 0 et 15 à cause du masque `0x0F`. `V3` doit valoir
exactement 0 à cause du masque `0x00`.

État attendu : `I = 0x345`, `0 <= V2 <= 15`, `V3 = 0`, `PC = 0x206`.

## 13-retour-sans-appel.ch8

Contenu : `00EE`

Cas d'erreur : retour de sous-programme alors que la pile est vide.
Ton émulateur doit signaler l'erreur et s'arrêter proprement, sans lire
une adresse quelconque dans la pile.

## 14-pile-pleine.ch8

Contenu : `2200`

Cas d'erreur : le programme s'appelle lui-même en boucle. Les 16 premiers
appels remplissent la pile, le 17e doit signaler une erreur de pile pleine
et s'arrêter proprement, sans écrire hors du tableau.
