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

- Version console : agrandir la fenêtre du Terminal à au moins **140 colonnes × 28 lignes**.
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
  tant qu'un drone ne les a pas détectés : il doit passer sur leur case ou sur une des 8 voisines.
  4 déchets cachés au départ, puis un nouveau toutes les 10 s environ, plus 1 s par déchet déjà au sol
  (au plus 10 au sol). Un nouveau déchet apparaît de préférence loin des autres.
- Les **robots** ramassent les déchets détectés en passant dessus (**3** au maximum, tous types confondus).
  Chaque centre de tri (`P`, `V`, `M`) n'accepte qu'un seul type : il faut trier.
- **Batteries** (en %) : un drone use 2 % par case ; un robot 1 % à vide, plus 1 % par déchet porté.
  Sur une station de recharge, l'engin s'immobilise jusqu'à 100 % : **5 secondes** si sa batterie est vide,
  moins s'il lui en reste (2,5 s à 50 %).
- **Panne** : à 0 %, l'engin s'arrête sur place. Le technicien (un seul) quitte sa maison, va le chercher
  à pied, le porte jusqu'à la station la plus proche, puis rentre chez lui.
- **Pollution** : un déchet resté plus de 30 s au sol « vaut » 10 % de pollution. La jauge monte vers ce
  total et redescend quand on ramasse. Alertes à 50 % et 80 %. Un déchet oublié **2 minutes** abîme la
  réserve pour de bon : +5 % de pollution qui ne redescendront jamais.
- **Mode manuel** : on pilote un engin à la fois (Tab pour passer au suivant). Version graphique : un clic
  sur une case y envoie l'engin par le plus court chemin (refusé si la batterie ne suffit pas).
- **Mode automatique** (touche A) : les 4 engins se pilotent seuls. Les drones scannent les zones qu'ils
  n'ont pas vues depuis longtemps, loin l'un de l'autre ; les robots ramassent les déchets repérés (jamais
  le même) et vont les trier ; tous rentrent se recharger à temps. Après une flèche ou un clic, le pilote
  automatique laisse cet engin au joueur pendant 5 s.
- **Réserve aléatoire** (extension E1) : chaque partie tire une nouvelle réserve, vérifiée (proportions
  d'obstacles, bâtiments écartés, tout accessible, une station toujours à moins de 20 cases).
  La réserve fixe reste disponible (touche F au menu graphique, choix 2 en console).

## Commandes

| Action | Console | Graphique |
| --- | --- | --- |
| Envoyer l'engin piloté sur une case (plus court chemin) | — | clic gauche |
| Avancer d'une case | flèches ou Z Q S D | flèches ou Z Q S D |
| Engin suivant (drone 1, robot 1, drone 2, robot 2) | Tab | Tab |
| Mode automatique (oui / non) | A | A, ou bouton du panneau |
| Terminer et voir le bilan | Échap | Échap |
| Changer de vue (Factorio / classique) | — | V |
| Couper / remettre le son | — | M, ou bouton du panneau |
| Plein écran / fenêtre | — | F11 |

Légende console : `D` `d` drones · `R` `r` robots · `@` technicien · `H` maison · `p` `v` `m` déchets ·
`P` `V` `M` centres de tri · `+` station · `#` forêt · `^` falaise · `~` eau · `x` destination.
Fond rouge = en panne, fond vert = en recharge.

Version graphique : vue « à la Factorio » par défaut (terrain aux formes naturelles, relief, ombres) ;
la touche V passe à la vue classique, case par case. Le jeu démarre en plein écran (F11 : fenêtre).
Dans la version graphique, la réserve se ternit avec la pollution (arbres jaunis, eau trouble, fumée
autour des vieux déchets), et des sons accompagnent les événements (fabriqués par le programme).

## Organisation du dépôt

```
Ecobots/
├── simulation.h          moteur : toutes les données (structures) et les prototypes
├── simulation.c          moteur : cases, plus courts chemins, engins, batteries, technicien, temps
├── dechets.c             moteur : déchets (apparition, détection, ramassage, tri) et pollution
├── pilote_auto.c         moteur : mode automatique des 4 engins
├── carte.c               moteur : réserve fixe et réserve aléatoire (extension E1)
├── main.c                version console : menu et boucle temps réel saisie → moteur → affichage
├── affichage.h/.c        version console : affichage de la réserve, du panneau et du bilan
├── saisie.h/.c           version console : clavier avec kbhit() et getch()
├── affichage_console.h/.c module du cours (gotoxy, text_color, kbhit, getch...) pour Windows et Mac
├── main_raylib.c         version graphique : fenêtre, boucle, clavier et souris (raylib)
├── affichage_raylib.h/.c version graphique : bandeau, panneau, menu et bilan
├── vue_monde.c           version graphique : vue « Factorio » de la réserve
├── vue_classique.c       version graphique : vue classique, case par case (touche V)
├── raylib_outils.h/.c    version graphique : couleurs, polices, petites fonctions de dessin
├── son.h/.c              version graphique : sons fabriqués par le programme
├── polices.h             police Poppins intégrée au programme (fichier généré, licence dans docs/polices)
├── tests.c               tests automatiques du moteur
├── Makefile              compilation macOS / Linux
├── CMakeLists.txt        compilation Windows (CLion), télécharge raylib si besoin
└── docs/                 guide d'installation Windows, rendu de mi-parcours, captures
```

Les deux versions partagent **exactement le même moteur** (`simulation.c`, `dechets.c`, `pilote_auto.c`,
`carte.c`) : seuls l'affichage et la saisie changent, comme le demande le sujet (séparation moteur / IHM).

## Répartition

| Membre | Responsabilité |
| --- | --- |
| Joe Humler-Payet | Moteur : terrain, déplacements, détection |
| Alexandre Augiers de Crémiers | Moteur : déchets et tri |
| Ossoan Faret | IHM : version console et version graphique |
| Corentin Destres | Extensions, tests |

## Avancement

- [x] Jeu de base : affichage, pilotage, détection sur 9 cases, apparition aléatoire, ramassage, tri, bilan
- [x] Obstacles naturels variés : forêts, falaises, plans d'eau
- [x] Mode manuel et mode automatique ; 2 drones et 2 robots qui coopèrent
- [x] Extension E1 : génération aléatoire de la réserve
- [x] Extension E2 : types de déchets, centres de tri, statistiques par type
- [x] Extension E3 : batteries, recharge, pannes et technicien
- [x] Extension E4 : optimisation des déplacements (plus courts chemins, mode automatique)
- [x] Mode graphique raylib
- [x] Tests automatiques du moteur (`make tests`)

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
