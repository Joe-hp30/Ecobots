# EcoBots — Protection d'une réserve naturelle

Projet Informatique 1 — ING1 ECE Paris, semestre 1 2026-2027.

**Équipe :** Joe Humler-Payet, Alexandre Augiers de Crémiers, Ossoan Faret, Corentin Destres.

Simulation en C, en temps réel, de la surveillance d'une réserve naturelle : **2 drones** détectent les
déchets abandonnés, **2 robots collecteurs** les ramassent et les trient dans des centres (plastique,
verre, métal). Les quatre engins fonctionnent sur batterie ; en cas de panne, le **technicien** sort de
sa maison pour venir les chercher. Deux versions, avec le même moteur : **console** et **graphique (raylib)**.

## ⬇️ Télécharger le jeu (toujours la dernière version)

| Windows | macOS |
| --- | --- |
| **[EcoBots_Windows.zip](https://github.com/Joe-hp30/Ecobots/releases/latest/download/EcoBots_Windows.zip)** | **[EcoBots_macOS.zip](https://github.com/Joe-hp30/Ecobots/releases/latest/download/EcoBots_macOS.zip)** |
| Extraire, puis double-cliquer sur `ecobots_graphique.exe` | Extraire, puis clic droit → Ouvrir sur `ecobots_graphique` |

Ces liens ne changent jamais : à chaque modification envoyée sur `main`, GitHub recompile le jeu
tout seul (onglet **Actions**) et remplace les fichiers en quelques minutes.

![Mode graphique](docs/captures/mode_graphique.png)

## Compiler soi-même

**macOS / Linux**, dans le Terminal, depuis ce dossier :

```
make                  # version console
./ecobots

make graphique        # version graphique (raylib)
./ecobots_graphique

make tests            # tests automatiques du moteur
```

- Version console : agrandir la fenêtre du Terminal à au moins **125 colonnes × 29 lignes**.
  Quitter avec Échap (si le Terminal se comporte bizarrement après un plantage, taper `reset`).

### Version graphique sur Mac : installer raylib (une seule fois)

1. Installer Homebrew (le gestionnaire de paquets du Mac) ; il demande le mot de passe de session :
   ```
   /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
   ```
2. Sur un Mac Apple (M1, M2...), rendre la commande `brew` disponible :
   ```
   echo 'eval "$(/opt/homebrew/bin/brew shellenv)"' >> ~/.zprofile
   eval "$(/opt/homebrew/bin/brew shellenv)"
   ```
3. Installer raylib : `brew install raylib`

**Windows** :
- pour **jouer** tout de suite : le lien de téléchargement en haut de cette page ;
- pour **coder** : suivre le guide pas à pas [docs/INSTALLATION_WINDOWS.md](docs/INSTALLATION_WINDOWS.md)
  (Git, CLion ; raylib est téléchargé et compilé automatiquement par CMake).

## Règles

- Obstacles naturels infranchissables : forêts denses, falaises, plans d'eau.
- Des déchets de 3 types (plastique, verre, métal) apparaissent au hasard et restent invisibles
  tant que le drone ne les a pas détectés : il doit passer sur leur case ou sur une des 8 voisines.
  L'apparition s'équilibre toute seule : rapide quand il y a moins de 4 déchets au sol, de plus en plus
  rare ensuite, et plus aucune au-delà de 12. Un nouveau déchet apparaît de préférence loin des autres.
- **Pollution** : chaque déchet resté plus de 20 s au sol « vaut » 10 % de pollution. La jauge monte vers ce
  total (10 % en 30 s) et redescend dès qu'on ramasse (10 % en 20 s). Alertes à 50 % et 80 %.
  Dans la version graphique, la réserve se ternit, les arbres jaunissent, l'eau devient trouble, une tache
  de terre morte et de la fumée apparaissent autour des vieux déchets.
- **Mode automatique** (touche A, ou bouton « Mode auto » dans le panneau) : le drone part scanner les zones qu'il n'a pas vues depuis longtemps,
  le robot ramasse le déchet repéré le plus proche et va le trier ; tous deux rentrent se recharger à temps.
  On peut toujours cliquer pour donner un ordre.
- **Sons** (version graphique) : détection, ramassage, tri, recharge, panne, trajet refusé, alerte pollution.
  Ils sont fabriqués par le programme (aucun fichier audio). Touche M pour couper le son.
- Trajet au clic : l'engin prend le plus court chemin **sans passer** sur une station ni un centre de tri
  (sauf si c'est la destination). Le clic est refusé si la batterie ne suffit pas pour arriver.
- Le robot ramasse les déchets détectés en passant dessus (**3** au maximum, tous types confondus).
  Chaque centre de tri (`P`, `V`, `M`) n'accepte qu'un seul type : il faut trier.
- **Batteries** (en %) : le drone use 2 % par case ; le robot 1 % à vide, plus 1 % par déchet porté.
  En arrivant sur une station de recharge, l'engin s'immobilise jusqu'à remonter à 100 % : **5 secondes**
  si sa batterie est vide, moins s'il lui en reste (2,5 s à 50 %, 0,5 s à 90 %).
- **Panne** : à 0 %, l'engin s'arrête sur place. Le technicien (un seul) quitte sa maison, va le chercher
  à pied en contournant les obstacles, le porte jusqu'à la station la plus proche, puis rentre chez lui.
  S'il y a deux pannes, il les traite l'une après l'autre.

## Commandes

| Action | Console | Graphique |
| --- | --- | --- |
| Envoyer l'engin piloté sur une case (plus court chemin) | clic gauche | clic gauche |
| Avancer d'une case | flèches ou Z Q S D | flèches ou Z Q S D |
| Engin suivant (drone 1, robot 1, drone 2, robot 2) | Tab | Tab |
| Terminer et voir le bilan | Échap | Échap |
| Plein écran / fenêtre | — | F11 |
| Zoomer / dézoomer la carte | — | Molette |
| Déplacer la vue | — | Clic droit maintenu (ou clic sur la mini-carte) |
| Revenir sur l'engin piloté | — | Espace |
| Changer de vue (Factorio / carte entière) | — | V |
| Mode automatique (oui / non) | A | A |
| Couper / remettre le son | — | M |

Légende console : `D` drone · `R` robot · `@` technicien · `H` maison · `p` `v` `m` déchets ·
`P` `V` `M` centres de tri · `+` station · `#` forêt · `^` falaise · `~` eau · `x` destination.
Fond rouge = en panne, fond vert = en recharge.

Version graphique : vue « à la Factorio » par défaut — la caméra suit l'engin piloté, le terrain est
dessiné avec des formes naturelles (lacs, forêts, montagnes en relief) et une mini-carte montre toute la
réserve. La touche V revient à l'ancienne vue (carte entière, case par case). Le jeu démarre en plein écran (F11 pour passer en fenêtre redimensionnable),
la carte prend toute la place disponible. Anneau blanc = engin piloté, anneau vert = recharge en cours, anneau rouge = panne.

## Organisation du dépôt

```
Ecobots/
├── simulation.h/.c       moteur : données et règles (aucun affichage, aucune saisie)
├── main.c                version console : boucle temps réel saisie → moteur → affichage
├── affichage.h/.c        version console : affichage (codes couleur ANSI)
├── saisie.h/.c           version console : clavier et souris (Windows / macOS / Linux)
├── main_raylib.c         version graphique : fenêtre, boucle, clavier et souris (raylib)
├── affichage_raylib.h/.c version graphique : dessin de la réserve et du panneau (raylib)
├── polices.h             police Poppins intégrée au programme (fichier généré, licence dans docs/polices)
├── tests.c               tests automatiques du moteur
├── Makefile              compilation macOS / Linux
├── CMakeLists.txt        compilation Windows (CLion), télécharge raylib si besoin
└── docs/                 guide d'installation Windows, rendu de mi-parcours, captures
```

Les deux versions partagent **exactement le même moteur** `simulation.c` : seuls l'affichage et la saisie
changent, comme le demande le sujet (séparation moteur / IHM).

## Répartition

| Membre | Responsabilité |
| --- | --- |
| Joe Humler-Payet | Moteur : terrain, déplacements, détection |
| Alexandre Augiers de Crémiers | Moteur : déchets et tri |
| Ossoan Faret | IHM : version console et version graphique |
| Corentin Destres | Extensions, tests |

## Avancement

- [x] Jeu de base : affichage, pilotage du drone et du robot, détection sur 9 cases,
      apparition aléatoire, ramassage, dépôt, panneau d'infos, bilan
- [x] Obstacles naturels variés : forêts, falaises, plans d'eau
- [x] Temps réel et déplacement au clic (plus court chemin)
- [x] Extension E2 : types de déchets, centres de tri, statistiques par type
- [x] Extension E3 : batteries, recharge (5 s si vide, moins sinon), pannes et technicien
- [x] Mode graphique raylib
- [x] Tests automatiques du moteur (`make tests`)
- [ ] Extension E1 : génération aléatoire de la réserve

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
