# Échecs

Un jeu d'échecs en C++20 avec SFML 3 : à deux joueurs ou contre l'ordinateur,
en français, en anglais et en arabe.

![Partie en cours](docs/partie.jpg)

![Menu](docs/menu.jpg)

![Menu en arabe](docs/menu_arabe.jpg)

## Ce qu'il faut pour chaque système

| | macOS | Windows | Linux |
|---|---|---|---|
| Version | puce Apple ou Intel | Windows 10 ou 11, 64 bits | Ubuntu 24.04, Debian 13 ou plus récent |
| Compilateur C++20 | Xcode Command Line Tools | Visual Studio 2022 | GCC 11 ou plus récent |
| CMake 3.28 ou plus | Homebrew | inclus dans Visual Studio | paquet `cmake` |
| Git | inclus dans les outils Xcode | [git-scm.com](https://git-scm.com/downloads) | paquet `git` |
| SFML 3 | Homebrew | téléchargé automatiquement | téléchargé automatiquement |
| État | testé (puce Apple) | non testé | non testé |

Si SFML 3 n'est pas installé, CMake le télécharge et le compile tout seul. Il faut alors une connexion
Internet la première fois, et cette première compilation est plus longue.

Télécharger le projet, puis lancer toutes les commandes depuis son dossier :

```sh
git clone https://github.com/adr-zero1/roque-chess.git
cd roque-chess
```

### macOS

Installer les outils, avec [Homebrew](https://brew.sh) :

```sh
xcode-select --install
brew install cmake sfml
```

Compiler puis jouer :

```sh
cmake -S . -B build
cmake --build build -j4
./build/echecs
```

### Windows

1. Installer [Visual Studio 2022](https://visualstudio.microsoft.com/fr/downloads/) avec la charge de travail
   « Développement Desktop en C++ ».
2. Installer [Git](https://git-scm.com/downloads).
3. Ouvrir « Developer PowerShell for VS 2022 » et aller dans le dossier du projet.

Compiler puis jouer :

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\echecs.exe
```

### Linux (Ubuntu, Debian)

Installer les outils et les bibliothèques dont SFML a besoin :

```sh
sudo apt update
sudo apt install build-essential cmake git \
  libxrandr-dev libxcursor-dev libxi-dev libudev-dev libfreetype-dev \
  libflac-dev libvorbis-dev libgl1-mesa-dev libegl1-mesa-dev
```

Compiler puis jouer :

```sh
cmake -S . -B build
cmake --build build -j4
./build/echecs
```

### Bon à savoir

Le jeu lit ses images et ses sons dans le dossier `assets` du projet. Si vous déplacez le projet, supprimez
le dossier `build` et recompilez.

## Commandes

| Action | Souris | Clavier |
|---|---|---|
| Jouer un coup | glisser-déposer, ou clic sur la pièce puis sur la case | |
| Roquer | déplacer le roi de deux cases | |
| Annuler le dernier coup | bouton Annuler | `U` ou `Retour arrière` |
| Retourner le plateau | bouton Retourner | `F` |
| Nouvelle partie | bouton Nouvelle partie | `N` |
| Couper / activer le son | bouton Son | `M` |
| Changer de langue | boutons FR, EN, عربي du menu | `L`, même pendant une partie |
| Désélectionner, fermer une fenêtre, menu | | `Échap` |
| Parcourir l'historique | molette sur la liste | |

Contre l'ordinateur, « Annuler » reprend votre coup et sa réponse.

## Langues

Le jeu existe en français, en anglais et en arabe. En arabe, l'écran se lit de droite à gauche, mais le
plateau garde son sens normal. Le jeu retient la langue choisie pour la prochaine fois.

## Règles

Toutes les règles de déplacement, le roque, la prise en passant et la promotion au choix.

La partie est nulle en cas de pat, de triple répétition ou de matériel insuffisant.
**La règle des 50 coups est volontairement absente.** Au temps, la partie est nulle si
l'adversaire n'a plus que son roi.

La notation suit la langue : R, D, T, F, C en français ; K, Q, R, B, N en anglais et en arabe
(roi, dame, tour, fou, cavalier).

## Ordinateur

| Niveau | Recherche |
|---|---|
| Facile | 1 demi-coup, avec des erreurs volontaires |
| Moyen | 3 demi-coups, avec de légères variations |
| Difficile | aussi loin que possible en 2,5 s au maximum, moins si la pendule est courte |

L'ordinateur prend un temps de réflexion variable, d'environ 2 à 4 secondes sans limite de temps. Il joue
plus vite en bullet et en blitz, et accélère quand sa pendule baisse.

## Cadences

| Catégorie | Choix |
|---|---|
| Bullet | 1 min, 1 \| 1, 2 \| 1 |
| Blitz | 3 min, 3 \| 2, 5 min |
| Rapide | 10 min, 15 \| 10, 30 min |
| Sans limite | pas de pendule |

« 3 | 2 » signifie 3 minutes par joueur, plus 2 secondes ajoutées après chaque coup. La pendule démarre
quand chaque joueur a joué son premier coup.

## Organisation du code

- `src/moteur/` : règles du jeu, sans aucune dépendance
- `src/ia/` : minimax avec élagage alpha-bêta, et temps de réflexion
- `src/interface/` : menu, plateau, sons, fenêtre (SFML) ; textes traduits dans `Langue.cpp`
- `tests/` : tests du moteur, de l'IA, de l'interface et des langues
- `assets/` : pièces, bois, sons et polices (voir `assets/LICENCES.md`)
- `outils/` : scripts qui ont servi à fabriquer les images

## Tests

Sur macOS et Linux :

```sh
ctest --test-dir build -j4 --output-on-failure
```

Sur Windows :

```powershell
ctest --test-dir build -C Release -j4 --output-on-failure
```

Les tests d'interface et de langues enregistrent des captures dans `build/captures` et
`build/captures_langues`.

## Licence

Le code est sous licence [MIT](LICENSE). Les pièces, les sons et les polices ont leurs propres licences,
toutes libres : voir [assets/LICENCES.md](assets/LICENCES.md).
