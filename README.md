# EcoBots — Protection d'une réserve naturelle

Projet Informatique 1 — ING1, ECE Paris, semestre 1 2026-2027.
**Équipe :** Joe Humler-Payet, Alexandre Augiers de Crémiers, Ossoan Faret, Corentin Destres.

Simulation en C, en temps réel, de la surveillance d'une réserve naturelle : **2 drones** repèrent les
déchets abandonnés, **2 robots collecteurs** les ramassent et les trient dans des centres (plastique,
verre, métal). Les quatre engins roulent sur batterie ; en cas de panne, le **technicien** sort de sa
maison pour aller les chercher. On les pilote à la main ou on les laisse en **mode automatique**.

Deux versions, avec exactement le même moteur : **console** (module `affichage_console` du cours) et
**graphique** (raylib).

![Partie en cours, vue « Factorio »](docs/captures/jeu.png)

## Télécharger le jeu

| Windows | macOS |
| --- | --- |
| **[EcoBots_Windows.zip](https://github.com/Joe-hp30/Ecobots/releases/latest/download/EcoBots_Windows.zip)** | **[EcoBots_macOS.zip](https://github.com/Joe-hp30/Ecobots/releases/latest/download/EcoBots_macOS.zip)** |
| Extraire, puis double-cliquer sur `ecobots_graphique.exe` | Extraire, puis clic droit → Ouvrir sur `ecobots_graphique` |

Ces liens ne changent jamais : à chaque modification envoyée sur `main`, GitHub recompile le jeu
(onglet **Actions**) et remplace les fichiers en quelques minutes.

## Captures

| Menu | Vue classique (touche V) |
| --- | --- |
| ![Menu](docs/captures/menu.png) | ![Vue classique](docs/captures/vue_classique.png) |

| Version console | Bilan de fin de partie |
| --- | --- |
| ![Version console](docs/captures/console.png) | ![Bilan](docs/captures/bilan.png) |

| Alerte rouge (pollution à 100 %) |
| --- |
| ![Alerte rouge](docs/captures/alerte_rouge.png) |

## Règles

- La réserve est une grille de 26 × 40 cases. Obstacles infranchissables : forêts, falaises, plans d'eau.
- Des déchets de 3 types (plastique, verre, métal) apparaissent au hasard sur des cases libres, **cachés** :
  un drone les repère s'il passe sur leur case ou sur une des 8 voisines. 4 déchets au départ, puis un
  nouveau toutes les 10 s environ (plus 1 s par déchet déjà au sol, 10 au sol au maximum).
- Un **robot** ramasse les déchets repérés en passant dessus (**3** au maximum). Chaque centre de tri
  (`P`, `V`, `M`) n'accepte qu'un seul type de déchet : il faut trier.
- **Batteries** : un drone use 2 % par case ; un robot 1 % à vide, plus 1 % par déchet transporté.
  Sur une station de recharge, l'engin remonte à 100 % : 5 s si sa batterie est vide, moins sinon.
- **Panne** : à 0 %, l'engin s'arrête. Le technicien va le chercher à pied, le porte jusqu'à la station
  la plus proche, puis rentre chez lui.
- **Pollution** : un déchet resté plus de 30 s au sol « vaut » 10 % de pollution ; elle redescend quand on
  ramasse. Un déchet oublié **2 minutes** abîme la réserve pour de bon : +5 % qui ne redescendront jamais.
- **Alerte rouge** : à 100 % de pollution, la partie continue, mais la carte clignote en rouge, un bandeau
  s'affiche et une sirène sonne toutes les 5 s, jusqu'à ce que la pollution redescende. Le bilan indique
  combien de temps la réserve est restée à 100 %.
- **Mode manuel** : on pilote un engin à la fois, choisi avec les touches **1 à 4** (ou Tab pour passer au
  suivant). Dans la version graphique, un clic
  sur une case y envoie l'engin par le plus court chemin.
- **Mode automatique** (touche A) : les 4 engins se pilotent seuls. Les drones scannent les zones qu'ils
  n'ont pas vues depuis longtemps, loin l'un de l'autre ; les robots ne visent jamais le même déchet, et
  vont se recharger à temps (aucune panne). Après une flèche ou un clic, le joueur garde la main sur cet
  engin pendant 5 s.
- **Réserve aléatoire** : chaque partie tire une nouvelle réserve, vérifiée (proportions d'obstacles,
  bâtiments écartés, tout est accessible, une station toujours à moins de 20 cases). La réserve fixe
  reste disponible (touche F au menu graphique, choix 2 en console).

## Commandes

| Action | Console | Graphique |
| --- | --- | --- |
| Avancer d'une case | flèches ou Z Q S D | flèches ou Z Q S D |
| Envoyer l'engin sur une case (plus court chemin) | — | clic gauche |
| Piloter le drone 1 / drone 2 / robot 1 / robot 2 | 1 / 2 / 3 / 4 | 1 / 2 / 3 / 4 |
| Engin suivant (drone 1, robot 1, drone 2, robot 2) | Tab | Tab |
| Mode automatique (oui / non) | A | A, ou bouton du panneau |
| Terminer et voir le bilan | Échap | Échap |
| Changer de vue (Factorio / classique) | — | V |
| Couper / remettre le son | — | M, ou bouton du panneau |
| Plein écran / fenêtre | — | F11 |

Légende console : `D` `d` drones · `R` `r` robots · `@` technicien · `H` maison · `p` `v` `m` déchets ·
`P` `V` `M` centres de tri · `+` station · `#` forêt · `^` falaise · `~` eau · `x` destination.
Sur un clavier AZERTY, pas besoin de Maj : les touches `&` `é` `"` `'` marchent aussi pour 1 à 4.
Fond vert : en recharge ; fond rouge : en panne.

## Compiler

**macOS / Linux**, dans le Terminal, depuis ce dossier :

```
make                  # version console     ->  ./ecobots
make graphique        # version graphique   ->  ./ecobots_graphique
make tests            # tests automatiques du moteur (environ 1 minute)
```

Version console : agrandir le Terminal à au moins **140 colonnes × 28 lignes**. Si le Terminal se comporte
bizarrement après un plantage, taper `reset`.

Version graphique sur Mac : installer raylib une seule fois avec Homebrew.

```
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
echo 'eval "$(/opt/homebrew/bin/brew shellenv)"' >> ~/.zprofile
eval "$(/opt/homebrew/bin/brew shellenv)"
brew install raylib
```

**Windows** : suivre le guide pas à pas [docs/INSTALLATION_WINDOWS.md](docs/INSTALLATION_WINDOWS.md)
(Git, CLion ; raylib est téléchargé et compilé automatiquement par CMake).

## Organisation du code

Comme le demande le sujet, le **moteur** (données et règles) est séparé de l'**IHM** (affichage et saisie) :
les deux versions utilisent exactement les mêmes fichiers moteur, et le moteur ne fait jamais de `printf`
ni de lecture du clavier.

```
Moteur
├── simulation.h          toutes les structures, les constantes et les prototypes du moteur
├── simulation.c          cases, plus courts chemins, engins, batteries, technicien, temps qui passe
├── dechets.c             déchets (apparition, détection, ramassage, tri) et pollution
├── pilote_auto.c         mode automatique des 4 engins
└── carte.c               réserve fixe et réserve aléatoire

Version console
├── main.c                menu et boucle temps réel : saisie -> moteur -> affichage
├── affichage.h/.c        affichage de la réserve, du panneau et du bilan
├── saisie.h/.c           clavier avec kbhit() et getch()
└── affichage_console.h/.c module du cours (gotoxy, set_color, kbhit, getch...), Windows et macOS

Version graphique (raylib)
├── main_raylib.c         fenêtre, boucle, clavier et souris
├── affichage_raylib.h/.c bandeau, panneau d'infos, menu et bilan
├── vue_monde.c           vue « Factorio » de la réserve
├── vue_classique.c       vue classique, case par case (touche V)
├── raylib_outils.h/.c    couleurs, polices, petites fonctions de dessin, déplacements fluides
├── son.h/.c              sons fabriqués par le programme (aucun fichier audio)
└── polices.h             police Poppins intégrée (fichier généré ; licence dans docs/polices)

tests.c                   132 tests automatiques du moteur
Makefile, CMakeLists.txt  compilation macOS / Linux, et Windows (CLion)
docs/                     guide d'installation Windows, rendu de mi-parcours, captures
```

## Fonctionnalités

- [x] Jeu de base : affichage, pilotage, détection sur 9 cases, apparition aléatoire, ramassage, tri, bilan
- [x] Mode manuel et mode automatique ; 2 drones et 2 robots qui coopèrent
- [x] Pollution de la réserve, dégâts définitifs et alerte rouge à 100 %
- [x] Génération aléatoire de la réserve
- [x] Types de déchets, centres de tri et statistiques par type
- [x] Batteries, stations de recharge, pannes et technicien
- [x] Optimisation des déplacements (plus courts chemins, mode automatique)
- [x] Version graphique raylib, avec sons
- [x] Tests automatiques du moteur (`make tests`)

## Répartition

| Membre | Responsabilité |
| --- | --- |
| Joe Humler-Payet | Moteur : terrain, déplacements, détection |
| Alexandre Augiers de Crémiers | Moteur : déchets et tri |
| Ossoan Faret | IHM : version console et version graphique |
| Corentin Destres | Extensions, tests |

## Travailler avec Git

```
git pull                              # récupérer le travail des autres
git checkout -b nom-de-la-tache       # une branche par tâche
# ... coder, compiler sans avertissement, make tests ...
git add fichiers_modifies
git commit -m "Ce qui a changé"
git push -u origin nom-de-la-tache    # puis ouvrir une Pull Request sur GitHub
```

Règles : jamais de push direct sur `main` ; on ne fusionne que du code qui compile et passe les tests.
