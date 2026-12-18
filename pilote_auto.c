/*
 * pilote_auto.c — Mode automatique : les 2 drones et les 2 robots se pilotent seuls (partie du moteur)
 *
 * À chaque tick, pour chaque engin libre (opérationnel et sans trajet en cours), on choisit
 * une destination, puis le trajet se fait comme un trajet au clic (mettre_a_jour_engin).
 *
 *   Drone : il va scanner la zone qu'il n'a pas vue depuis le plus longtemps, sans aller trop loin :
 *           score = ancienneté moyenne de la zone - 2,5 s par case de trajet.
 *   Robot : il choisit entre ramasser un déchet repéré et vider sa benne dans un centre de tri :
 *           le plus proche gagne, mais un déchet ancien (qui pollue) passe devant, et plus la benne
 *           est pleine, plus il préfère aller la vider.
 *
 * Batterie : un trajet n'est lancé que si l'engin peut aller au but PUIS rejoindre une station.
 * Sinon il passe d'abord par une station, se recharge, et repart. Une vérification à chaque tick
 * le renvoie à la station s'il a dépensé plus que prévu : en mode auto, plus de panne.
 *
 * Deux équipes : les deux drones se répartissent la réserve (ils évitent de scanner près l'un de
 * l'autre) et les deux robots ne visent jamais le même déchet.
 *
 * Le joueur garde la main : après une flèche ou un clic, le pilote laisse cet engin tranquille
 * pendant DUREE_REPRISE_EN_MAIN (5 s). Aux flèches, on peut donc aller jusqu'à la panne.
 */

#include <stdlib.h>
#include "simulation.h"

#define MARGE_DRONE      4      /* % gardés en réserve sur chaque trajet du drone */
#define MARGE_ROBOT      8      /* plus pour le robot : s'il ramasse un déchet en chemin, il consomme plus */
#define AGE_MAX_ZONE  3000      /* ancienneté plafonnée à 5 min (au-delà, c'est "très vieux") */
#define RAYON_ZONE       2      /* zone de 5 x 5 cases autour de la cible du drone */
#define POIDS_DISTANCE  25      /* chaque case de trajet "coûte" 25 ticks (2,5 s) d'ancienneté */
#define POIDS_BENNE      5      /* chaque déchet dans la benne "rapproche" les centres de 5 cases */
#define URGENCE_MAX     30      /* un vieux déchet "rapproche" jusqu'à 30 cases */
#define ECART_DRONES    10      /* deux drones évitent de scanner à moins de 10 cases l'un de l'autre */

void basculer_mode_auto(t_simulation *sim)
{
    sim->mode_auto = !sim->mode_auto;
    if (sim->mode_auto) {
        ecrire_message(sim, "Mode automatique : le drone et le robot se debrouillent seuls.");
        signaler(sim, EVT_AUTO_OUI);
    } else {
        ecrire_message(sim, "Mode automatique coupe : vous reprenez les commandes.");
        signaler(sim, EVT_AUTO_NON);
    }
}

/* ---------- Batterie ---------- */

/* Consommation par case d'un robot qui transporte "charge" déchets */
static int conso_robot(int charge)
{
    return CONSO_ROBOT_VIDE + charge * CONSO_ROBOT_PAR_DECHET;
}

/* Consommation "prudente" : en chemin, le robot peut ramasser un déchet de plus (il ramasse tout
 * déchet repéré sur lequel il passe, même s'il en visait un autre). On prévoit donc ce cas. */
static int conso_robot_prudente(int charge)
{
    if (charge < CAPACITE_ROBOT) {
        return conso_robot(charge + 1);
    }
    return conso_robot(charge);
}

static int marge(const t_engin *engin)
{
    if (est_un_drone(engin)) {
        return MARGE_DRONE;
    }
    return MARGE_ROBOT;
}

static void partir_vers(t_engin *engin, t_position cible)
{
    engin->destination = cible;
    engin->a_destination = 1;
    engin->attente_pas = 0;
}

/* Envoie l'engin à la station la plus proche (en vrai trajet). Renvoie 1 si un trajet est lancé. */
static int aller_a_la_station(t_simulation *sim, t_engin *engin)
{
    int l, c, d, meilleure = -1;
    t_position p, st;

    if (sim->grille[engin->pos.lig][engin->pos.col] == STATION) {
        return 0;   /* déjà dessus */
    }
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (sim->grille[l][c] == STATION) {
                p.lig = l;
                p.col = c;
                d = distance_trajet(sim, engin->pos, p, 0);
                if (d > 0 && (meilleure < 0 || d < meilleure)) {
                    meilleure = d;
                    st = p;
                }
            }
        }
    }
    if (meilleure <= 0) {
        return 0;
    }
    partir_vers(engin, st);
    return 1;
}

/* Va vers "cible" si la batterie suffit pour y aller (conso_aller par case) puis rejoindre une station
 * (conso_apres par case). Sinon, passe d'abord par une station atteignable avec ce qui reste :
 *   - de préférence une station d'où la cible sera faisable une fois rechargé, avec le moins de détour ;
 *   - sinon (cible très loin), une station plus proche de la cible : on s'en rapproche de station en station.
 * d_engin = distances depuis l'engin. Renvoie 1 si un trajet est lancé. */
static int aller_ou_recharger(t_simulation *sim, t_engin *engin, t_position cible, int conso_aller, int conso_apres,
                              int d_engin[NB_LIGNES][NB_COLONNES], int dist_station[NB_LIGNES][NB_COLONNES])
{
    int d_cible[NB_LIGNES][NB_COLONNES];
    int aller, apres, l, c, detour, meilleur = -1;
    t_position st, choix;

    aller = distance_trajet(sim, engin->pos, cible, 0);
    if (aller <= 0 || dist_station[cible.lig][cible.col] < 0) {
        return 0;
    }
    apres = dist_station[cible.lig][cible.col] * conso_apres + marge(engin);   /* de la cible à une station */
    if (engin->batterie >= aller * conso_aller + apres) {
        partir_vers(engin, cible);
        return 1;
    }

    calculer_distances(sim, cible, 0, d_cible);
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (sim->grille[l][c] != STATION || d_engin[l][c] <= 0 || d_cible[l][c] < 0
                || d_engin[l][c] * conso_aller + marge(engin) > engin->batterie) {
                continue;   /* pas une station, ou trop loin pour la batterie qui reste */
            }
            st.lig = l;
            st.col = c;
            if (distance_trajet(sim, engin->pos, st, 0) * conso_aller + marge(engin) > engin->batterie) {
                continue;   /* le vrai trajet (qui contourne les autres bâtiments) est trop long */
            }
            if (d_cible[l][c] * conso_aller + apres <= BATTERIE_MAX) {
                detour = d_engin[l][c] + d_cible[l][c];             /* d'ici, la cible sera faisable */
            } else if (d_cible[l][c] < d_cible[engin->pos.lig][engin->pos.col]) {
                detour = 1000 + d_cible[l][c];                       /* étape qui rapproche de la cible */
            } else {
                continue;
            }
            if (meilleur < 0 || detour < meilleur) {
                meilleur = detour;
                choix = st;
            }
        }
    }
    if (meilleur < 0) {
        return 0;
    }
    partir_vers(engin, choix);
    return 1;
}

/* Consommation par case APRÈS l'arrivée au but (pour rejoindre ensuite une station) :
 * le robot vide une partie de sa benne sur un centre de tri, ou prend un déchet de plus ailleurs. */
static int conso_apres_arrivee(const t_simulation *sim, const t_engin *engin)
{
    int charge = charge_totale(engin);
    t_case but = sim->grille[engin->destination.lig][engin->destination.col];

    if (est_un_drone(engin)) {
        return CONSO_DRONE;
    }
    if (est_centre(but)) {
        return conso_robot(charge - engin->charge[type_du_centre(but)]);
    }
    if (charge < CAPACITE_ROBOT) {
        charge++;
    }
    return conso_robot(charge);
}

/* Sécurité, à chaque tick : si l'engin ne peut plus finir son trajet PUIS rejoindre une station
 * (par exemple parce que le robot a ramassé un déchet en chemin et consomme plus), il abandonne
 * et va tout de suite se recharger. */
static void verifier_batterie(t_simulation *sim, t_engin *engin, int dist_station[NB_LIGNES][NB_COLONNES])
{
    t_position but = engin->destination;
    int reste;

    if (engin->etat != OPERATIONNEL || !engin->a_destination || engin->reprise_en_main > 0) {
        return;   /* rien à vérifier, ou le joueur a la main : il a le droit d'aller jusqu'à la panne */
    }
    reste = distance_trajet(sim, engin->pos, but, 0);
    if (reste < 0) {
        return;
    }
    if (sim->grille[but.lig][but.col] == STATION) {
        /* Il va déjà se recharger. Mais s'il a ramassé un déchet en chemin, il consomme plus que prévu :
         * si la batterie ne suffit plus, on le détourne vers la station la plus proche. */
        if (engin->batterie < reste * consommation_deplacement(engin)) {
            aller_a_la_station(sim, engin);
        }
        return;
    }
    if (dist_station[but.lig][but.col] < 0) {
        return;
    }
    if (engin->batterie < reste * consommation_deplacement(engin)
                          + dist_station[but.lig][but.col] * conso_apres_arrivee(sim, engin)) {
        aller_a_la_station(sim, engin);
    }
}

/* ---------- Drone ---------- */

/* Ancienneté moyenne d'une zone 5 x 5 : temps (en ticks) depuis le dernier scan de ses cases, plafonné */
static int anciennete_zone(const t_simulation *sim, int lig, int col)
{
    int dl, dc, a, n = 0, somme = 0;

    for (dl = -RAYON_ZONE; dl <= RAYON_ZONE; dl++) {
        for (dc = -RAYON_ZONE; dc <= RAYON_ZONE; dc++) {
            if (case_franchissable(sim, lig + dl, col + dc)) {
                a = sim->stats.nb_ticks - sim->dernier_passage[lig + dl][col + dc];
                if (a > AGE_MAX_ZONE) {
                    a = AGE_MAX_ZONE;
                }
                somme += a;
                n++;
            }
        }
    }
    if (n == 0) {
        return 0;
    }
    return somme / n;
}

/* d : le drone à piloter ; autre : l'autre drone (pour ne pas scanner la même zone) */
static void piloter_drone(t_simulation *sim, t_engin *d, const t_engin *autre,
                          int dist_station[NB_LIGNES][NB_COLONNES])
{
    int d_engin[NB_LIGNES][NB_COLONNES];
    int l, c, score, meilleur = -1000000, ecart;
    t_position cible = d->pos, but_autre = d->pos;

    if (d->etat != OPERATIONNEL || d->a_destination || d->reprise_en_main > 0) {
        return;   /* occupé, ou le joueur vient de le piloter lui-même */
    }
    calculer_distances(sim, d->pos, 0, d_engin);   /* distance entre le drone et chaque case */
    if (autre != NULL) {
        but_autre = autre->pos;   /* là où est l'autre drone... */
        if (autre->a_destination) {
            but_autre = autre->destination;   /* ...ou là où il va */
        }
    }

    /* La zone la plus intéressante : la plus ancienne, moins 2,5 s par case de trajet */
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (d_engin[l][c] < 3 || sim->grille[l][c] == STATION || est_centre(sim->grille[l][c])
                || dist_station[l][c] < 0) {
                continue;
            }
            score = anciennete_zone(sim, l, c) - POIDS_DISTANCE * d_engin[l][c] + rand() % 20;
            if (autre != NULL) {   /* zone déjà prise par l'autre drone : beaucoup moins intéressante */
                ecart = abs(l - but_autre.lig) + abs(c - but_autre.col);
                if (ecart < ECART_DRONES) {
                    score -= (ECART_DRONES - ecart) * 300;
                }
            }
            if (score > meilleur) {
                meilleur = score;
                cible.lig = l;
                cible.col = c;
            }
        }
    }
    if (meilleur == -1000000 || !aller_ou_recharger(sim, d, cible, CONSO_DRONE, CONSO_DRONE, d_engin, dist_station)) {
        if (d->batterie < BATTERIE_MAX) {
            aller_a_la_station(sim, d);
        }
    }
}

/* ---------- Robot ---------- */

/* Un objectif possible pour un robot : un déchet à ramasser ou un centre de tri où vider sa benne */
typedef struct {
    t_position pos;
    int score;          /* plus il est petit, plus l'objectif est intéressant */
    int charge_apres;   /* déchets dans la benne une fois l'objectif atteint */
    int essaye;         /* 1 : déjà essayé (pas faisable avec la batterie) */
} t_objectif;

/* r : le robot à piloter ; autre : l'autre robot (pour ne pas viser le même déchet).
 * On fait la liste des objectifs, puis on essaie le meilleur ; s'il n'est pas faisable avec la
 * batterie, le suivant, etc. (recherche du minimum dans un tableau, répétée). */
static void piloter_robot(t_simulation *sim, t_engin *r, const t_engin *autre,
                          int dist_station[NB_LIGNES][NB_COLONNES])
{
    int d_engin[NB_LIGNES][NB_COLONNES];
    t_objectif obj[MAX_DECHETS + 3 * NB_CENTRES_PAR_TYPE + 10];
    int charge = charge_totale(r);
    int i, l, c, n = 0, age, prudent, meilleur;

    if (r->etat != OPERATIONNEL || r->a_destination || r->reprise_en_main > 0) {
        return;   /* occupé, ou le joueur vient de le piloter lui-même */
    }
    calculer_distances(sim, r->pos, 0, d_engin);

    /* Les déchets repérés (s'il reste de la place dans la benne) : le plus proche est le meilleur,
     * mais un vieux déchet "se rapproche" jusqu'à URGENCE_MAX cases, et une benne déjà chargée
     * les "éloigne" (le robot préfère alors aller la vider) */
    for (i = 0; i < sim->nb_dechets && charge < CAPACITE_ROBOT; i++) {
        t_position p = sim->dechets[i].pos;
        if (!sim->dechets[i].actif || !sim->dechets[i].detecte || d_engin[p.lig][p.col] <= 0) {
            continue;
        }
        if (autre->a_destination && meme_position(autre->destination, p)) {
            continue;   /* l'autre robot y va déjà */
        }
        age = sim->dechets[i].age;
        if (age > DELAI_POLLUTION_DEFINITIVE) {
            age = DELAI_POLLUTION_DEFINITIVE;
        }
        obj[n].pos = p;
        obj[n].score = d_engin[p.lig][p.col] - age * URGENCE_MAX / DELAI_POLLUTION_DEFINITIVE + POIDS_BENNE * charge;
        obj[n].charge_apres = charge + 1;
        obj[n].essaye = 0;
        n++;
    }
    /* Les centres de tri qui acceptent quelque chose de la benne : score = distance */
    for (l = 0; l < NB_LIGNES && charge > 0; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (est_centre(sim->grille[l][c]) && r->charge[type_du_centre(sim->grille[l][c])] > 0
                && d_engin[l][c] > 0) {
                obj[n].pos.lig = l;
                obj[n].pos.col = c;
                obj[n].score = d_engin[l][c];
                obj[n].charge_apres = charge - r->charge[type_du_centre(sim->grille[l][c])];
                obj[n].essaye = 0;
                n++;
            }
        }
    }

    /* D'abord en prévoyant prudemment un déchet de plus ramassé en chemin ; si rien n'est faisable,
     * avec la consommation exacte (la vérification de chaque tick le ramènera à une station s'il le faut) */
    for (prudent = 1; prudent >= 0; prudent--) {
        for (i = 0; i < n; i++) {
            obj[i].essaye = 0;
        }
        do {
            meilleur = -1;   /* le meilleur objectif pas encore essayé */
            for (i = 0; i < n; i++) {
                if (!obj[i].essaye && (meilleur == -1 || obj[i].score < obj[meilleur].score)) {
                    meilleur = i;
                }
            }
            if (meilleur != -1) {
                int conso_aller = conso_robot(charge), conso_apres = conso_robot(obj[meilleur].charge_apres);
                if (prudent) {
                    conso_aller = conso_robot_prudente(charge);
                    conso_apres = conso_robot_prudente(obj[meilleur].charge_apres);
                }
                if (aller_ou_recharger(sim, r, obj[meilleur].pos, conso_aller, conso_apres, d_engin, dist_station)) {
                    return;
                }
                obj[meilleur].essaye = 1;
            }
        } while (meilleur != -1);
    }
    if (r->batterie < BATTERIE_MAX) {
        aller_a_la_station(sim, r);   /* rien de faisable (ou rien à faire) : on se recharge pour être prêt */
    }
}

/* ---------- Les quatre engins ensemble ---------- */

/* À chaque tick, en mode auto. Chaque engin tient compte de son "coéquipier" :
 * les deux drones scannent loin l'un de l'autre, les deux robots ne visent jamais le même déchet. */
void piloter_automatiquement(t_simulation *sim)
{
    int dist_station[NB_LIGNES][NB_COLONNES];
    int i;
    t_engin *e = sim->engins;   /* e[DRONE], e[ROBOT], e[DRONE_2], e[ROBOT_2] */

    distances_aux_stations(sim, dist_station);
    for (i = 0; i < NB_ENGINS; i++) {
        verifier_batterie(sim, &e[i], dist_station);
    }
    piloter_drone(sim, &e[DRONE], &e[DRONE_2], dist_station);
    piloter_drone(sim, &e[DRONE_2], &e[DRONE], dist_station);
    piloter_robot(sim, &e[ROBOT], &e[ROBOT_2], dist_station);
    piloter_robot(sim, &e[ROBOT_2], &e[ROBOT], dist_station);
}
