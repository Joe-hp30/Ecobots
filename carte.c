/*
 * carte.c — La réserve : carte fixe, carte aléatoire (extension E1) et contrôle des proportions
 *
 * Une réserve aléatoire est fabriquée en trois temps :
 *   1. des "taches" d'obstacles (lacs, forêts, falaises) poussent à partir de cases tirées au hasard ;
 *   2. les bâtiments sont placés en les écartant le plus possible les uns des autres
 *      (maison du technicien vers le milieu, stations et centres de tri répartis partout) ;
 *   3. reserve_bien_proportionnee() vérifie le résultat ; s'il ne convient pas, on recommence.
 *
 * Une réserve est "bien proportionnée" si :
 *   - les obstacles couvrent entre 12 % et 26 % de la carte, chaque sorte (forêt, falaise, eau)
 *     entre 3 % et 12 %, et chaque quart de la carte entre 4 % et 40 % (pas tout d'un côté) ;
 *   - il y a 1 maison, NB_STATIONS stations et NB_CENTRES_PAR_TYPE centres de chaque type ;
 *   - deux bâtiments ne se touchent pas, deux centres du même type sont à 10 cases ou plus ;
 *   - toutes les cases libres et tous les bâtiments sont accessibles aux engins (pas de zone
 *     enfermée où un déchet serait impossible à ramasser), et la maison est accessible à pied ;
 *   - aucune case libre n'est à plus de DIST_MAX_STATION (20) pas d'une station : un engin peut
 *     toujours aller se recharger.
 */

#include <stdio.h>
#include <stdlib.h>
#include "simulation.h"

/* Seuils de reserve_bien_proportionnee() */
#define PART_OBSTACLES_MIN    12   /* % de la carte */
#define PART_OBSTACLES_MAX    26
#define PART_SORTE_MIN         3   /* % de la carte pour chaque sorte d'obstacle */
#define PART_SORTE_MAX        12
#define PART_QUART_MIN         4   /* % d'obstacles dans chaque quart de la carte */
#define PART_QUART_MAX        40
#define ECART_CENTRES_MEME_TYPE 10 /* cases (en ligne droite, |dl| + |dc|) */
#define DIST_MAX_STATION      20   /* pas jusqu'a la station la plus proche : 40 % de batterie pour le
                                      drone, 80 % pour un robot plein (4 % par case) */

/* Génération */
#define MAX_ESSAIS_RESERVE   300   /* réserves tirées avant d'abandonner (garder la réserve fixe) */
#define NB_CANDIDATS          60   /* cases tirées pour choisir l'emplacement d'un centre de tri */
#define NB_CANDIDATS_STATION 150   /* cases essayées pour chaque station */

/* Réserve fixe. Symboles :
 *   '.' libre   '+' station de recharge   'H' maison du technicien
 *   'P' 'V' 'M' centres de tri (plastique, verre, métal)
 *   '#' forêt dense   '^' falaise   '~' plan d'eau   (obstacles infranchissables) */
static const char *RESERVE_FIXE[NB_LIGNES] = {
    "........................................",
    ".P.....####..........^^^...........+....",
    "...+..#####.........^^^^^.......####....",
    "......####...........^^^........####....",
    "........................................",
    "...##..........~.........##.........^^..",
    "...##.........~~~........##.........^^..",
    "..............~~~~~...................V.",
    "...............~~~~.....................",
    ".......^^^..H......~~....#.....~~~......",
    "......^^^^^.........~~..###...~~~~~.....",
    ".......^^^...........~...#..M..~~~......",
    "....................................P...",
    "..##.....................^^.......##....",
    "..##.....................^^.......##....",
    "........+................+..............",
    "....###..........~~~..............^^^...",
    "...#####........~~~~~.............^^^.+.",
    "....###...........~~~........V..........",
    "..M.....................................",
    "......................~~~...............",
    "...^^^...##.........~~~~~.......##......",
    "..^^^^...###.........~~~.......####..+..",
    "...^^.....#.....+...............##......",
    "..........................^^^...........",
    "........................................"
};

static const int DL[4] = {-1, 1, 0, 0};
static const int DC[4] = {0, 0, -1, 1};

static int est_batiment(t_case terrain)
{
    return est_centre(terrain) || terrain == STATION || terrain == MAISON;
}

/* ---------- Réserve fixe ---------- */

void charger_reserve_fixe(t_simulation *sim)
{
    int l, c;

    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            switch (RESERVE_FIXE[l][c]) {
                case '#': sim->grille[l][c] = FORET; break;
                case '^': sim->grille[l][c] = FALAISE; break;
                case '~': sim->grille[l][c] = EAU; break;
                case 'P': sim->grille[l][c] = CENTRE_PLASTIQUE; break;
                case 'V': sim->grille[l][c] = CENTRE_VERRE; break;
                case 'M': sim->grille[l][c] = CENTRE_METAL; break;
                case '+': sim->grille[l][c] = STATION; break;
                case 'H': sim->grille[l][c] = MAISON; break;
                default:  sim->grille[l][c] = LIBRE; break;
            }
        }
    }
    sim->reserve_aleatoire = 0;
}

/* ---------- Contrôle des proportions ---------- */

/* Écrit la raison d'un refus (si on la demande) et renvoie 0 */
static int refuser(char *raison, int taille, const char *texte, int valeur)
{
    if (raison != NULL && taille > 0) {
        snprintf(raison, (size_t) taille, texte, valeur);
    }
    return 0;
}

/* Pourcentage d'obstacles dans le rectangle [l0, l1[ x [c0, c1[ */
static int part_obstacles(const t_simulation *sim, int l0, int l1, int c0, int c1)
{
    int l, c, n = 0;

    for (l = l0; l < l1; l++) {
        for (c = c0; c < c1; c++) {
            if (est_obstacle(sim->grille[l][c])) {
                n++;
            }
        }
    }
    return n * 100 / ((l1 - l0) * (c1 - c0));
}

/* 1 si un autre bâtiment touche la case (l, c), diagonales comprises */
static int batiment_voisin(const t_simulation *sim, int l, int c)
{
    int dl, dc;

    for (dl = -1; dl <= 1; dl++) {
        for (dc = -1; dc <= 1; dc++) {
            if ((dl != 0 || dc != 0) && est_dans_grille(l + dl, c + dc)
                && est_batiment(sim->grille[l + dl][c + dc])) {
                return 1;
            }
        }
    }
    return 0;
}

/* 1 si deux centres du même type sont à moins de ECART_CENTRES_MEME_TYPE cases */
static int centres_trop_proches(const t_simulation *sim)
{
    int l1, c1, l2, c2;

    for (l1 = 0; l1 < NB_LIGNES; l1++) {
        for (c1 = 0; c1 < NB_COLONNES; c1++) {
            if (!est_centre(sim->grille[l1][c1])) {
                continue;
            }
            for (l2 = 0; l2 < NB_LIGNES; l2++) {
                for (c2 = 0; c2 < NB_COLONNES; c2++) {
                    if ((l1 != l2 || c1 != c2) && sim->grille[l2][c2] == sim->grille[l1][c1]
                        && abs(l1 - l2) + abs(c1 - c2) < ECART_CENTRES_MEME_TYPE) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

/* Première case (lecture ligne par ligne) où un engin peut aller, ou {-1, -1} */
static t_position premiere_case_engin(const t_simulation *sim)
{
    t_position p = {-1, -1};
    int l, c;

    for (l = 0; l < NB_LIGNES && p.lig == -1; l++) {
        for (c = 0; c < NB_COLONNES && p.lig == -1; c++) {
            if (case_franchissable(sim, l, c)) {
                p.lig = l;
                p.col = c;
            }
        }
    }
    return p;
}

int reserve_bien_proportionnee(const t_simulation *sim, char *raison, int taille_raison)
{
    int nb[MAISON + 1] = {0};      /* nombre de cases de chaque sorte de terrain */
    int dist[NB_LIGNES][NB_COLONNES], dist_station[NB_LIGNES][NB_COLONNES];
    int l, c, t, total = NB_LIGNES * NB_COLONNES;
    int ml = NB_LIGNES / 2, mc = NB_COLONNES / 2;
    t_position depart, maison = {-1, -1};

    if (sim == NULL) {
        return refuser(raison, taille_raison, "pas de simulation", 0);
    }

    /* 1. Proportions des obstacles */
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            nb[sim->grille[l][c]]++;
            if (sim->grille[l][c] == MAISON) {
                maison.lig = l;
                maison.col = c;
            }
        }
    }
    t = (nb[FORET] + nb[FALAISE] + nb[EAU]) * 100 / total;
    if (t < PART_OBSTACLES_MIN || t > PART_OBSTACLES_MAX) {
        return refuser(raison, taille_raison, "obstacles : %d %% de la carte", t);
    }
    for (t = FORET; t <= EAU; t++) {
        if (nb[t] * 100 / total < PART_SORTE_MIN || nb[t] * 100 / total > PART_SORTE_MAX) {
            return refuser(raison, taille_raison, "une sorte d'obstacle couvre %d %% de la carte",
                           nb[t] * 100 / total);
        }
    }
    if (part_obstacles(sim, 0, ml, 0, mc) < PART_QUART_MIN || part_obstacles(sim, 0, ml, 0, mc) > PART_QUART_MAX
        || part_obstacles(sim, 0, ml, mc, NB_COLONNES) < PART_QUART_MIN
        || part_obstacles(sim, 0, ml, mc, NB_COLONNES) > PART_QUART_MAX
        || part_obstacles(sim, ml, NB_LIGNES, 0, mc) < PART_QUART_MIN
        || part_obstacles(sim, ml, NB_LIGNES, 0, mc) > PART_QUART_MAX
        || part_obstacles(sim, ml, NB_LIGNES, mc, NB_COLONNES) < PART_QUART_MIN
        || part_obstacles(sim, ml, NB_LIGNES, mc, NB_COLONNES) > PART_QUART_MAX) {
        return refuser(raison, taille_raison, "obstacles mal repartis entre les 4 quarts de la carte", 0);
    }

    /* 2. Bâtiments : nombre et écartement */
    if (nb[MAISON] != 1) {
        return refuser(raison, taille_raison, "%d maison(s) au lieu d'une", nb[MAISON]);
    }
    if (nb[STATION] != NB_STATIONS) {
        return refuser(raison, taille_raison, "%d station(s)", nb[STATION]);
    }
    if (nb[CENTRE_PLASTIQUE] != NB_CENTRES_PAR_TYPE || nb[CENTRE_VERRE] != NB_CENTRES_PAR_TYPE
        || nb[CENTRE_METAL] != NB_CENTRES_PAR_TYPE) {
        return refuser(raison, taille_raison, "il faut %d centres de chaque type", NB_CENTRES_PAR_TYPE);
    }
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (est_batiment(sim->grille[l][c]) && batiment_voisin(sim, l, c)) {
                return refuser(raison, taille_raison, "deux batiments se touchent (ligne %d)", l);
            }
        }
    }
    if (centres_trop_proches(sim)) {
        return refuser(raison, taille_raison, "deux centres du meme type a moins de %d cases",
                       ECART_CENTRES_MEME_TYPE);
    }

    /* 3. Accessibilité : un seul "morceau" de réserve pour les engins */
    depart = premiere_case_engin(sim);
    if (depart.lig == -1) {
        return refuser(raison, taille_raison, "aucune case accessible", 0);
    }
    calculer_distances(sim, depart, 0, dist);
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (case_franchissable(sim, l, c) && dist[l][c] < 0) {
                return refuser(raison, taille_raison, "zone enfermee par les obstacles (ligne %d)", l);
            }
        }
    }
    calculer_distances(sim, maison, 1, dist);
    if (dist[depart.lig][depart.col] < 0) {
        return refuser(raison, taille_raison, "la maison du technicien est enfermee", 0);
    }

    /* 4. Stations assez proches de partout */
    distances_aux_stations(sim, dist_station);
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (case_franchissable(sim, l, c) && dist_station[l][c] > DIST_MAX_STATION) {
                return refuser(raison, taille_raison, "une zone est a %d pas de la station la plus proche",
                               dist_station[l][c]);
            }
        }
    }
    return 1;
}

/* ---------- Génération aléatoire ---------- */

static int hasard_entre(int min, int max)
{
    return min + rand() % (max - min + 1);
}

/* Fait pousser une tache d'obstacle de "taille" cases dans un quart de la carte (0 à 3) : on part
 * d'une case libre tirée au hasard dans ce quart, puis on ajoute encore et encore une voisine libre
 * d'une case déjà dans la tache. Les cases de la tache sont gardées dans un tableau pour pouvoir
 * en tirer une au hasard. Changer de quart à chaque tache répartit les obstacles sur toute la carte. */
static void faire_pousser_tache(t_simulation *sim, t_case sorte, int taille, int quart)
{
    t_position tache[NB_LIGNES * NB_COLONNES];
    int n = 0, essais = 0, k;
    t_position p;

    do {
        p.lig = (quart / 2) * (NB_LIGNES / 2) + rand() % (NB_LIGNES / 2);
        p.col = (quart % 2) * (NB_COLONNES / 2) + rand() % (NB_COLONNES / 2);
        essais++;
    } while (sim->grille[p.lig][p.col] != LIBRE && essais < 50);
    if (sim->grille[p.lig][p.col] != LIBRE) {
        return;
    }
    sim->grille[p.lig][p.col] = sorte;
    tache[n++] = p;

    essais = 0;
    while (n < taille && essais < taille * 20) {
        essais++;
        p = tache[rand() % n];   /* une case de la tache... */
        k = rand() % 4;          /* ...et une de ses 4 voisines */
        p.lig += DL[k];
        p.col += DC[k];
        if (est_dans_grille(p.lig, p.col) && sim->grille[p.lig][p.col] == LIBRE) {
            sim->grille[p.lig][p.col] = sorte;
            tache[n++] = p;
        }
    }
}

/* Les obstacles peuvent enfermer quelques cases libres (un déchet y serait impossible à ramasser).
 * On garde la plus grande zone libre et on transforme les petites poches enfermées en forêt. */
static void boucher_poches(t_simulation *sim)
{
    int dist[NB_LIGNES][NB_COLONNES];
    int l, c, l2, c2, n, plus_grande = 0;
    t_position p, depart = {-1, -1};

    /* La plus grande zone : on mesure la zone de chaque case libre pas encore comptée */
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (sim->grille[l][c] != LIBRE) {
                continue;
            }
            p.lig = l;
            p.col = c;
            calculer_distances(sim, p, 0, dist);
            n = 0;
            for (l2 = 0; l2 < NB_LIGNES; l2++) {
                for (c2 = 0; c2 < NB_COLONNES; c2++) {
                    n += dist[l2][c2] >= 0;
                }
            }
            if (n > plus_grande) {
                plus_grande = n;
                depart = p;
            }
            if (plus_grande > NB_LIGNES * NB_COLONNES / 2) {
                l = NB_LIGNES;   /* plus de la moitié de la carte : c'est forcément la plus grande */
                break;
            }
        }
    }
    if (depart.lig == -1) {
        return;
    }
    calculer_distances(sim, depart, 0, dist);
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (sim->grille[l][c] == LIBRE && dist[l][c] < 0) {
                sim->grille[l][c] = FORET;
            }
        }
    }
}

/* Une case convient à un bâtiment si elle est libre, pas au bord de la carte, ne touche aucun autre
 * bâtiment et a au moins 3 voisines libres (pour qu'on puisse y arriver et en repartir). */
static int case_pour_batiment(const t_simulation *sim, int l, int c)
{
    int k, libres = 0;

    if (l == 0 || c == 0 || l == NB_LIGNES - 1 || c == NB_COLONNES - 1
        || sim->grille[l][c] != LIBRE || batiment_voisin(sim, l, c)) {
        return 0;
    }
    for (k = 0; k < 4; k++) {
        if (est_dans_grille(l + DL[k], c + DC[k]) && sim->grille[l + DL[k]][c + DC[k]] == LIBRE) {
            libres++;
        }
    }
    return libres >= 3;
}

/* Distance (|dl| + |dc|) entre (l, c) et le bâtiment "semblable" le plus proche
 * (une autre station pour une station, un autre centre pour un centre), ou 1000 s'il n'y en a pas. */
static int distance_au_semblable(const t_simulation *sim, int l, int c, t_case sorte)
{
    int l2, c2, d, meilleure = 1000;

    for (l2 = 0; l2 < NB_LIGNES; l2++) {
        for (c2 = 0; c2 < NB_COLONNES; c2++) {
            t_case t = sim->grille[l2][c2];
            if (t == sorte || (est_centre(sorte) && est_centre(t))) {
                d = abs(l - l2) + abs(c - c2);
                if (t == sorte && est_centre(sorte)) {
                    d = d / 2;   /* un centre du même type compte "deux fois plus près" : on les écarte plus */
                }
                if (d < meilleure) {
                    meilleure = d;
                }
            }
        }
    }
    return meilleure;
}

/* Place une station là où elle est le plus utile : parmi NB_CANDIDATS_STATION cases tirées au hasard,
 * celle qui rend la plus petite possible la plus grande distance entre une case libre et sa station
 * la plus proche (à égalité : la plus petite distance moyenne). Les stations couvrent ainsi toute
 * la réserve, sans trou. */
static int placer_station(t_simulation *sim)
{
    int dist_station[NB_LIGNES][NB_COLONNES], dist[NB_LIGNES][NB_COLONNES];
    int i, l, c, d, pire, somme, bl = -1, bc = -1;
    long score, meilleur = -1;
    t_position p;

    distances_aux_stations(sim, dist_station);   /* -1 partout s'il n'y a pas encore de station */
    for (i = 0; i < NB_CANDIDATS_STATION; i++) {
        p.lig = rand() % NB_LIGNES;
        p.col = rand() % NB_COLONNES;
        if (!case_pour_batiment(sim, p.lig, p.col)) {
            continue;
        }
        calculer_distances(sim, p, 0, dist);
        pire = 0;
        somme = 0;
        for (l = 0; l < NB_LIGNES; l++) {
            for (c = 0; c < NB_COLONNES; c++) {
                d = dist[l][c];
                if (dist_station[l][c] >= 0 && (d < 0 || dist_station[l][c] < d)) {
                    d = dist_station[l][c];   /* une station déjà placée est plus proche */
                }
                if (d > pire) {
                    pire = d;
                }
                if (d > 0) {
                    somme += d;
                }
            }
        }
        score = (long) pire * 100000 + somme;
        if (meilleur < 0 || score < meilleur) {
            meilleur = score;
            bl = p.lig;
            bc = p.col;
        }
    }
    if (bl == -1) {
        return 0;
    }
    sim->grille[bl][bc] = STATION;
    return 1;
}

/* Place un bâtiment sur une case qui convient :
 *   - la maison va vers le milieu de la carte ;
 *   - une station : voir placer_station() ;
 *   - un centre de tri : parmi NB_CANDIDATS cases tirées au hasard, celle qui est la plus loin
 *     des autres centres (et encore plus loin d'un centre du même type).
 * Renvoie 0 si aucune case ne convient. */
static int placer_batiment(t_simulation *sim, t_case sorte)
{
    int i, l, c, score, meilleur = -100000, bl = -1, bc = -1;

    if (sorte == STATION) {
        return placer_station(sim);
    } else {
        for (i = 0; i < NB_CANDIDATS; i++) {
            l = rand() % NB_LIGNES;
            c = rand() % NB_COLONNES;
            if (!case_pour_batiment(sim, l, c)) {
                continue;
            }
            if (sorte == MAISON) {
                score = -(abs(l - NB_LIGNES / 2) + abs(c - NB_COLONNES / 2));
            } else {
                score = distance_au_semblable(sim, l, c, sorte);
            }
            if (score > meilleur) {
                meilleur = score;
                bl = l;
                bc = c;
            }
        }
    }
    if (bl == -1) {
        return 0;
    }
    sim->grille[bl][bc] = sorte;
    return 1;
}

/* Tire une réserve au hasard (sans la vérifier) */
static void tirer_reserve(t_simulation *sim)
{
    int l, c, i, t, n, q;

    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            sim->grille[l][c] = LIBRE;
        }
    }
    /* Obstacles : quelques lacs, des forêts, des falaises, chaque tache dans le quart suivant */
    q = rand() % 4;
    n = hasard_entre(3, 4);
    for (i = 0; i < n; i++) {
        faire_pousser_tache(sim, EAU, hasard_entre(12, 22), q++ % 4);
    }
    n = hasard_entre(5, 7);
    for (i = 0; i < n; i++) {
        faire_pousser_tache(sim, FORET, hasard_entre(8, 15), q++ % 4);
    }
    n = hasard_entre(5, 7);
    for (i = 0; i < n; i++) {
        faire_pousser_tache(sim, FALAISE, hasard_entre(7, 12), q++ % 4);
    }
    boucher_poches(sim);

    /* Bâtiments */
    placer_batiment(sim, MAISON);
    for (i = 0; i < NB_STATIONS; i++) {
        placer_batiment(sim, STATION);
    }
    for (i = 0; i < NB_CENTRES_PAR_TYPE; i++) {
        for (t = 0; t < NB_TYPES_DECHETS; t++) {
            placer_batiment(sim, centre_du_type((t_type_dechet) t));
        }
    }
}

/* Tire des réserves jusqu'à en trouver une bien proportionnée.
 * Renvoie 1 si c'est réussi ; sinon on garde la réserve fixe et on renvoie 0. */
int generer_reserve_aleatoire(t_simulation *sim)
{
    int essai;

    if (sim == NULL) {
        return 0;
    }
    for (essai = 0; essai < MAX_ESSAIS_RESERVE; essai++) {
        tirer_reserve(sim);
        if (reserve_bien_proportionnee(sim, NULL, 0)) {
            sim->reserve_aleatoire = 1;
            return 1;
        }
    }
    charger_reserve_fixe(sim);
    return 0;
}
