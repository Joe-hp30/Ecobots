/*
 * pilote_auto.c — Mode automatique : le drone et le robot se pilotent seuls (partie du moteur)
 *
 * À chaque tick, pour chaque engin libre (opérationnel et sans trajet en cours), on choisit
 * une destination, puis le trajet se fait comme un trajet au clic (mettre_a_jour_engin).
 *
 *   Drone : il va scanner la zone qu'il n'a pas vue depuis le plus longtemps, sans aller trop loin :
 *           score = ancienneté moyenne de la zone - 2,5 s par case de trajet. (Réglé en simulant
 *           des centaines de parties : c'est ce qui repère les déchets le plus vite.)
 *   Robot : il choisit entre ramasser un déchet repéré et vider sa benne dans un centre de tri :
 *           le plus proche gagne, mais un déchet ancien (qui pollue, ou va bientôt polluer pour de bon)
 *           passe devant, et plus la benne est pleine, plus il préfère aller la vider.
 *
 * Batterie : un trajet n'est lancé que si l'engin peut aller au but PUIS rejoindre une station.
 * Sinon il passe d'abord par la station qui fait faire le moins de détour, se recharge, et repart.
 * Une vérification à chaque tick le renvoie à la station s'il a dépensé plus que prévu
 * (le robot consomme plus quand il ramasse un déchet en chemin) : en mode auto, plus de panne.
 *
 * Renforts : en mode auto, quand la pollution dépasse 50 %, un 2e drone et un 2e robot sortent du
 * garage (la station la plus proche de la maison du technicien) ; les deux drones se répartissent
 * la réserve et les deux robots ne visent jamais le même déchet. Sous 50 %, ou si on coupe le
 * mode auto, les renforts vident leur benne, rentrent au garage et y sont rangés.
 *
 * Le joueur garde la main : après une flèche ou un clic, le pilote laisse cet engin tranquille
 * pendant DUREE_REPRISE_EN_MAIN (5 s). Aux flèches, on peut donc aller jusqu'à la panne ;
 * le technicien viendra le chercher.
 */

#include <stdlib.h>
#include <string.h>
#include "simulation.h"

#define MARGE_DRONE      4      /* % gardés en réserve sur chaque trajet du drone */
#define MARGE_ROBOT      8      /* plus pour le robot : s'il ramasse un déchet en chemin, il consomme plus */
#define AGE_MAX_ZONE  3000      /* ancienneté plafonnée à 5 min (au-delà, c'est "très vieux") */
#define RAYON_ZONE       2      /* zone de 5 x 5 cases autour de la cible du drone */
#define POIDS_DISTANCE  25      /* chaque case de trajet "coûte" 25 ticks (2,5 s) d'ancienneté */
#define POIDS_BENNE      5      /* chaque déchet dans la benne "rapproche" les centres de 5 cases */
#define URGENCE_MAX     30      /* un vieux déchet "rapproche" jusqu'à 30 cases */
#define ECART_DRONES    10      /* deux drones évitent de scanner à moins de 10 cases l'un de l'autre */

/* ---------- Activer / couper ---------- */

void basculer_mode_auto(t_simulation *sim)
{
    if (sim == NULL) {
        return;
    }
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

static int conso_robot(int charge)
{
    return CONSO_ROBOT_VIDE + charge * CONSO_ROBOT_PAR_DECHET;
}

static int marge(const t_simulation *sim, const t_engin *engin)
{
    if (est_un_drone(sim, engin)) {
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

/* Station la plus proche de l'engin, en vrai trajet. Renvoie 0 s'il n'y en a pas. */
static int station_proche(const t_simulation *sim, const t_engin *engin, t_position *st)
{
    int l, c, d, meilleure = -1;
    t_position p;

    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (sim->grille[l][c] == STATION) {
                p.lig = l;
                p.col = c;
                d = distance_trajet(sim, engin->pos, p, 0);
                if (d > 0 && (meilleure < 0 || d < meilleure)) {
                    meilleure = d;
                    *st = p;
                }
            }
        }
    }
    return meilleure > 0;
}

/* Va vers "cible" si la batterie suffit pour y aller (conso_aller par case) puis rejoindre une station
 * (conso_apres par case). Sinon, passe d'abord par la station d'où la cible devient faisable avec une
 * batterie pleine, en faisant le moins de détour possible. Renvoie 1 si un trajet est lancé. */
static int aller_ou_recharger(t_simulation *sim, t_engin *engin, t_position cible, int conso_aller, int conso_apres,
                              int d_engin[NB_LIGNES][NB_COLONNES], int dist_station[NB_LIGNES][NB_COLONNES])
{
    int d_cible[NB_LIGNES][NB_COLONNES];
    int aller, besoin, l, c, detour, meilleur = -1;
    t_position st, choix;

    aller = distance_trajet(sim, engin->pos, cible, 0);
    if (aller <= 0 || dist_station[cible.lig][cible.col] < 0) {
        return 0;
    }
    besoin = aller * conso_aller + dist_station[cible.lig][cible.col] * conso_apres + marge(sim, engin);
    if (engin->batterie >= besoin) {
        partir_vers(engin, cible);
        return 1;
    }

    /* Pas assez de batterie : on passe d'abord par une station (atteignable avec ce qui reste).
     * De préférence une station d'où le but est faisable une fois rechargé, avec le moins de détour ;
     * sinon (but très loin), la station la plus proche du but : on s'en rapproche de station en station. */
    calculer_distances(sim, cible, 0, d_cible);
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (sim->grille[l][c] != STATION || d_engin[l][c] <= 0 || d_cible[l][c] < 0
                || d_engin[l][c] * conso_aller + marge(sim, engin) > engin->batterie) {
                continue;   /* pas une station, ou trop loin pour la batterie qui reste */
            }
            st.lig = l;
            st.col = c;
            if (distance_trajet(sim, engin->pos, st, 0) * conso_aller + marge(sim, engin) > engin->batterie) {
                continue;   /* le vrai trajet (qui contourne les autres bâtiments) est trop long */
            }
            if (d_cible[l][c] * conso_aller + dist_station[cible.lig][cible.col] * conso_apres + marge(sim, engin)
                <= BATTERIE_MAX) {
                detour = d_engin[l][c] + d_cible[l][c];             /* d'ici, le but sera faisable */
            } else if (d_cible[l][c] < d_cible[engin->pos.lig][engin->pos.col]) {
                detour = 1000 + d_cible[l][c];                       /* étape qui rapproche du but */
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

static int aller_a_la_station(t_simulation *sim, t_engin *engin)
{
    t_position st;

    if (sim->grille[engin->pos.lig][engin->pos.col] == STATION || !station_proche(sim, engin, &st)) {
        return 0;
    }
    partir_vers(engin, st);
    return 1;
}

/* Consommation par case APRÈS l'arrivée au but (pour rejoindre ensuite une station) :
 * le robot vide une partie de sa benne sur un centre de tri, ou prend un déchet de plus ailleurs. */
static int conso_apres_arrivee(const t_simulation *sim, const t_engin *engin)
{
    int charge;
    t_case but = sim->grille[engin->destination.lig][engin->destination.col];

    if (est_un_drone(sim, engin)) {
        return CONSO_DRONE;
    }
    charge = charge_totale(engin);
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
    int reste, besoin;

    if (engin->etat != OPERATIONNEL || !engin->a_destination || engin->reprise_en_main > 0
        || sim->grille[engin->destination.lig][engin->destination.col] == STATION) {
        return;   /* le joueur a la main : il a le droit d'aller jusqu'à la panne */
    }
    reste = distance_trajet(sim, engin->pos, engin->destination, 0);
    if (reste < 0 || dist_station[engin->destination.lig][engin->destination.col] < 0) {
        return;
    }
    besoin = reste * consommation_deplacement(sim, engin)
           + dist_station[engin->destination.lig][engin->destination.col] * conso_apres_arrivee(sim, engin);
    if (engin->batterie < besoin) {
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
            if (est_dans_grille(lig + dl, col + dc) && case_franchissable(sim, lig + dl, col + dc)) {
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

/* Là où va l'autre drone (ou là où il est) : pour que les deux drones ne scannent pas la même zone */
static t_position but_de(const t_engin *e)
{
    if (e->a_destination) {
        return e->destination;
    }
    return e->pos;
}

/* d : le drone à piloter ; autre : l'autre drone (NULL s'il n'est pas sur la carte) */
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
        but_autre = but_de(autre);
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

/* Plus un déchet est vieux, plus il presse : jusqu'à URGENCE_MAX cases d'avance quand il va
 * causer une pollution définitive. */
static int urgence(const t_dechet *dechet)
{
    int age = dechet->age;

    if (age > DELAI_POLLUTION_DEFINITIVE) {
        age = DELAI_POLLUTION_DEFINITIVE;
    }
    return age * URGENCE_MAX / DELAI_POLLUTION_DEFINITIVE;
}

/* r : le robot à piloter ; autre : l'autre robot (NULL s'il n'est pas sur la carte).
 * vider_seulement = 1 : le robot rentre au garage, il ne fait plus que vider sa benne. */
static void piloter_robot(t_simulation *sim, t_engin *r, const t_engin *autre, int vider_seulement,
                          int dist_station[NB_LIGNES][NB_COLONNES])
{
    int d_engin[NB_LIGNES][NB_COLONNES];
    int charge = charge_totale(r), conso = conso_robot(charge);
    int i, l, c, score;
    int meilleur_dechet = -1, score_dechet = 0, meilleur_centre = -1, score_centre = 0;
    t_position dechet = r->pos, centre = r->pos;

    if (r->etat != OPERATIONNEL || r->a_destination || r->reprise_en_main > 0) {
        return;   /* occupé, ou le joueur vient de le piloter lui-même */
    }
    calculer_distances(sim, r->pos, 0, d_engin);

    /* Le déchet repéré le plus intéressant (s'il reste de la place dans la benne) */
    if (charge < CAPACITE_ROBOT && !vider_seulement) {
        for (i = 0; i < sim->nb_dechets; i++) {
            t_position p = sim->dechets[i].pos;
            if (!sim->dechets[i].actif || !sim->dechets[i].detecte || d_engin[p.lig][p.col] <= 0) {
                continue;
            }
            if (autre != NULL && autre->a_destination && meme_position(autre->destination, p)) {
                continue;   /* l'autre robot y va déjà */
            }
            score = d_engin[p.lig][p.col] - urgence(&sim->dechets[i]) + POIDS_BENNE * charge;
            if (meilleur_dechet < 0 || score < score_dechet) {
                meilleur_dechet = i;
                score_dechet = score;
                dechet = p;
            }
        }
    }
    /* Le centre de tri le plus proche qui accepte quelque chose de la benne */
    if (charge > 0) {
        for (l = 0; l < NB_LIGNES; l++) {
            for (c = 0; c < NB_COLONNES; c++) {
                if (est_centre(sim->grille[l][c]) && r->charge[type_du_centre(sim->grille[l][c])] > 0
                    && d_engin[l][c] > 0 && (meilleur_centre < 0 || d_engin[l][c] < score_centre)) {
                    meilleur_centre = 1;
                    score_centre = d_engin[l][c];
                    centre.lig = l;
                    centre.col = c;
                }
            }
        }
    }

    /* On essaie d'abord le meilleur des deux, puis l'autre */
    if (meilleur_dechet >= 0 && (meilleur_centre < 0 || score_dechet <= score_centre)) {
        if (aller_ou_recharger(sim, r, dechet, conso, conso + CONSO_ROBOT_PAR_DECHET, d_engin, dist_station)) {
            return;
        }
    }
    if (meilleur_centre >= 0) {
        int reste = charge - r->charge[type_du_centre(sim->grille[centre.lig][centre.col])];
        if (aller_ou_recharger(sim, r, centre, conso, conso_robot(reste), d_engin, dist_station)) {
            return;
        }
    }
    if (meilleur_dechet >= 0
        && aller_ou_recharger(sim, r, dechet, conso, conso + CONSO_ROBOT_PAR_DECHET, d_engin, dist_station)) {
        return;
    }
    if (r->batterie < BATTERIE_MAX) {
        aller_a_la_station(sim, r);   /* rien de faisable (ou rien à faire) : on se recharge pour être prêt */
    }
}

/* ---------- Renforts ---------- */

int nb_renforts_en_service(const t_simulation *sim)
{
    if (sim == NULL) {
        return 0;
    }
    return sim->drone_renfort.en_service + sim->robot_renfort.en_service;
}

/* Un renfort sort du garage, batterie pleine (ou fait demi-tour s'il était en train de rentrer) */
static void sortir_du_garage(t_simulation *sim, t_engin *e)
{
    if (!e->en_service) {
        memset(e, 0, sizeof(*e));
        e->pos = sim->garage;
        e->batterie = BATTERIE_MAX;
        e->etat = OPERATIONNEL;
        e->en_service = 1;
    }
    e->rentre = 0;
}

/* Mode auto : au-dessus de SEUIL_RENFORTS (50 %) de pollution, un 2e drone et un 2e robot sortent ;
 * en dessous (ou si on coupe le mode auto), ils rentrent au garage. */
static void gerer_renforts(t_simulation *sim)
{
    int p = pollution_pourcent(sim);

    if (sim->mode_auto && p > SEUIL_RENFORTS && !sim->renforts_appeles) {
        sim->renforts_appeles = 1;
        sim->stats.nb_appels_renforts++;
        sortir_du_garage(sim, &sim->drone_renfort);
        sortir_du_garage(sim, &sim->robot_renfort);
        ecrire_message(sim, "Pollution au-dessus de 50 % : un 2e drone et un 2e robot viennent aider !");
        signaler(sim, EVT_RENFORTS_ARRIVENT);
    } else if (sim->renforts_appeles && (!sim->mode_auto || p < SEUIL_RENFORTS)) {
        sim->renforts_appeles = 0;
        sim->drone_renfort.rentre = sim->drone_renfort.en_service;
        sim->robot_renfort.rentre = sim->robot_renfort.en_service;
        ecrire_message(sim, "La reserve va mieux : les renforts rentrent au garage.");
        signaler(sim, EVT_RENFORTS_RENTRENT);
    }
}

/* Un renfort qui rentre : le robot vide d'abord sa benne, puis chacun rejoint le garage,
 * où il est rangé (il disparaît de la carte). */
static void rentrer_au_garage(t_simulation *sim, t_engin *e, int dist_station[NB_LIGNES][NB_COLONNES])
{
    int d_engin[NB_LIGNES][NB_COLONNES];

    if (e->etat == EN_PANNE || e->etat == TRANSPORTE) {
        return;   /* le technicien s'en occupe d'abord */
    }
    if (meme_position(e->pos, sim->garage) && charge_totale(e) == 0) {
        e->en_service = 0;   /* rangé */
        e->rentre = 0;
        e->a_destination = 0;
        return;
    }
    if (e->etat != OPERATIONNEL || e->a_destination) {
        return;
    }
    if (!est_un_drone(sim, e) && charge_totale(e) > 0) {
        piloter_robot(sim, e, NULL, 1, dist_station);   /* vider la benne d'abord */
        return;
    }
    calculer_distances(sim, e->pos, 0, d_engin);
    if (!aller_ou_recharger(sim, e, sim->garage, consommation_deplacement(sim, e), CONSO_DRONE, d_engin,
                            dist_station)) {
        aller_a_la_station(sim, e);
    }
}

/* ---------- À chaque tick ---------- */

/* L'autre engin du même genre, s'il est sur la carte (pour se répartir le travail) */
static const t_engin *autre_si_en_service(const t_engin *e)
{
    if (e->en_service && !e->rentre) {
        return e;
    }
    return NULL;
}

void piloter_automatiquement(t_simulation *sim)
{
    int dist_station[NB_LIGNES][NB_COLONNES];
    t_engin *drone2 = &sim->drone_renfort, *robot2 = &sim->robot_renfort;

    if (sim == NULL || !sim->en_cours) {
        return;
    }
    gerer_renforts(sim);
    if (!sim->mode_auto && !drone2->en_service && !robot2->en_service) {
        return;   /* ni mode auto, ni renforts sur la carte : rien à piloter */
    }
    distances_aux_stations(sim, dist_station);

    /* Le drone et le robot du joueur, en mode auto seulement */
    if (sim->mode_auto) {
        verifier_batterie(sim, &sim->drone, dist_station);
        verifier_batterie(sim, &sim->robot, dist_station);
        piloter_drone(sim, &sim->drone, autre_si_en_service(drone2), dist_station);
        piloter_robot(sim, &sim->robot, autre_si_en_service(robot2), 0, dist_station);
    }

    /* Les renforts se pilotent toujours seuls */
    if (drone2->en_service) {
        verifier_batterie(sim, drone2, dist_station);
        if (drone2->rentre) {
            rentrer_au_garage(sim, drone2, dist_station);
        } else {
            piloter_drone(sim, drone2, &sim->drone, dist_station);
        }
    }
    if (robot2->en_service) {
        verifier_batterie(sim, robot2, dist_station);
        if (robot2->rentre) {
            rentrer_au_garage(sim, robot2, dist_station);
        } else {
            piloter_robot(sim, robot2, &sim->robot, 0, dist_station);
        }
    }
}
