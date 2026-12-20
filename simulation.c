/*
 * simulation.c — Moteur de la simulation EcoBots
 *
 * Cœur du moteur : initialisation, cases, plus courts chemins, engins, batteries, commandes,
 * technicien et avancer_temps(). Les déchets et la pollution sont dans dechets.c, le mode
 * automatique dans pilote_auto.c et la réserve dans carte.c.
 *
 * Aucune fonction de ce fichier n'affiche ou ne lit quoi que ce soit.
 * Les messages destinés à l'utilisateur sont écrits dans sim->message ;
 * c'est le module affichage qui décide comment les montrer. Les événements (pour les sons)
 * sont notés avec signaler().
 */

#include <stdio.h>
#include "simulation.h"

/* Les 4 voisines d'une case : en haut, en bas, à gauche, à droite */
static const int DL[4] = {-1, 1, 0, 0};
static const int DC[4] = {0, 0, -1, 1};

#define DETOUR_MAX 2   /* cases de plus acceptées pour contourner une station ou un centre de tri */

/* ---------- Messages et événements ---------- */

/* Écrit un message pour l'IHM sans dépasser le tableau */
void ecrire_message(t_simulation *sim, const char *texte)
{
    int i = 0;

    while (texte[i] != '\0' && i < TAILLE_MESSAGE - 1) {   /* copie caractère par caractère */
        sim->message[i] = texte[i];
        i++;
    }
    sim->message[i] = '\0';
}

/* Note un événement : l'IHM le verra dans sim->evenements (pour jouer un son) */
void signaler(t_simulation *sim, t_evenement evt)
{
    sim->evenements[evt] = 1;
}

void effacer_evenements(t_simulation *sim)
{
    int e;

    for (e = 0; e < NB_EVENEMENTS; e++) {
        sim->evenements[e] = 0;
    }
}

/* ---------- Tests sur les cases ---------- */

/* 1 si (lig, col) est dans la grille. À appeler AVANT tout accès à grille[lig][col]. */
int est_dans_grille(int lig, int col)
{
    return lig >= 0 && lig < NB_LIGNES && col >= 0 && col < NB_COLONNES;
}

/* 1 si le terrain est un obstacle naturel (forêt, falaise, plan d'eau) */
int est_obstacle(t_case terrain)
{
    return terrain == FORET || terrain == FALAISE || terrain == EAU;
}

int est_centre(t_case terrain)
{
    return terrain == CENTRE_PLASTIQUE || terrain == CENTRE_VERRE || terrain == CENTRE_METAL;
}

/* Type de déchets accepté par un centre de tri (à n'appeler que sur un centre).
 * Les centres sont rangés dans le même ordre que les types : CENTRE_PLASTIQUE, CENTRE_VERRE, CENTRE_METAL. */
t_type_dechet type_du_centre(t_case terrain)
{
    return (t_type_dechet) (terrain - CENTRE_PLASTIQUE);
}

/* Centre de tri qui accepte un type de déchets */
t_case centre_du_type(t_type_dechet type)
{
    return (t_case) (CENTRE_PLASTIQUE + type);
}

/* Un engin peut aller partout sauf sur les obstacles et dans la maison */
int case_franchissable(const t_simulation *sim, int lig, int col)
{
    return est_dans_grille(lig, col) && !est_obstacle(sim->grille[lig][col]) && sim->grille[lig][col] != MAISON;
}

/* Le technicien peut aller partout sauf sur les obstacles */
int case_praticable_a_pied(const t_simulation *sim, int lig, int col)
{
    return est_dans_grille(lig, col) && !est_obstacle(sim->grille[lig][col]);
}

int meme_position(t_position a, t_position b)
{
    return a.lig == b.lig && a.col == b.col;
}

/* ---------- Plus courts chemins (parcours en largeur) ---------- */

static int praticable(const t_simulation *sim, int lig, int col, int a_pied)
{
    if (a_pied) {
        return case_praticable_a_pied(sim, lig, col);
    }
    return case_franchissable(sim, lig, col);
}

/* Stations et centres de tri : un engin en trajet automatique ne fait qu'y arriver, il ne passe
 * pas dessus en chemin (sinon il s'arrêterait pour se recharger ou viderait sa benne). */
static int case_a_eviter(const t_simulation *sim, int lig, int col)
{
    return sim->grille[lig][col] == STATION || est_centre(sim->grille[lig][col]);
}

/* Parcours en largeur. Au départ, la file contient "fin" cases à distance 0 (et dist vaut -1 ailleurs).
 * On sort une case de la file, et chacune de ses voisines pas encore vue est à "distance + 1".
 * Si "depart" n'est pas NULL, on évite les stations et les centres de tri, sauf la case "depart". */
static void parcours_largeur(const t_simulation *sim, t_position file[], int fin, int a_pied,
                             const t_position *depart, int dist[NB_LIGNES][NB_COLONNES])
{
    int debut = 0, k;

    while (debut < fin) {
        t_position p = file[debut];
        debut++;
        for (k = 0; k < 4; k++) {
            t_position v;
            v.lig = p.lig + DL[k];
            v.col = p.col + DC[k];
            if (!praticable(sim, v.lig, v.col, a_pied) || dist[v.lig][v.col] != -1) {
                continue;   /* obstacle, bord, ou case déjà vue */
            }
            if (depart != NULL && case_a_eviter(sim, v.lig, v.col) && !meme_position(v, *depart)) {
                continue;
            }
            dist[v.lig][v.col] = dist[p.lig][p.col] + 1;
            file[fin] = v;
            fin++;
        }
    }
}

/* Met -1 (inconnu) dans tout le tableau */
static void vider_distances(int dist[NB_LIGNES][NB_COLONNES])
{
    int l, c;

    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            dist[l][c] = -1;
        }
    }
}

/* dist[l][c] = nombre de pas pour aller de (l, c) jusqu'à "cible", ou -1 si c'est impossible.
 * Si "depart" n'est pas NULL, les stations et centres sont évités (voir parcours_largeur). */
static void distances_en_evitant(const t_simulation *sim, t_position cible, int a_pied,
                                 const t_position *depart, int dist[NB_LIGNES][NB_COLONNES])
{
    t_position file[NB_LIGNES * NB_COLONNES];

    vider_distances(dist);
    if (!praticable(sim, cible.lig, cible.col, a_pied)) {
        return;
    }
    dist[cible.lig][cible.col] = 0;
    file[0] = cible;
    parcours_largeur(sim, file, 1, a_pied, depart, dist);
}

void calculer_distances(const t_simulation *sim, t_position cible, int a_pied, int dist[NB_LIGNES][NB_COLONNES])
{
    distances_en_evitant(sim, cible, a_pied, NULL, dist);
}

/* Même parcours, mais en partant de toutes les stations à la fois */
void distances_aux_stations(const t_simulation *sim, int dist[NB_LIGNES][NB_COLONNES])
{
    t_position file[NB_LIGNES * NB_COLONNES];
    int l, c, fin = 0;

    vider_distances(dist);
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (sim->grille[l][c] == STATION) {
                dist[l][c] = 0;
                file[fin].lig = l;
                file[fin].col = c;
                fin++;
            }
        }
    }
    parcours_largeur(sim, file, fin, 0, NULL, dist);
}

/* Distances pour un trajet : un engin contourne les stations et centres qui sont sur son chemin,
 * si le détour est petit (DETOUR_MAX cases au plus) ; sinon (ou à pied) on prend le plus court chemin
 * ordinaire, quitte à passer sur une station (l'engin s'y recharge) ou un centre. */
static void distances_trajet(const t_simulation *sim, t_position depart, t_position arrivee, int a_pied,
                             int dist[NB_LIGNES][NB_COLONNES])
{
    int direct;

    calculer_distances(sim, arrivee, a_pied, dist);
    if (a_pied || dist[depart.lig][depart.col] < 0) {
        return;
    }
    direct = dist[depart.lig][depart.col];
    distances_en_evitant(sim, arrivee, a_pied, &depart, dist);
    if (dist[depart.lig][depart.col] < 0 || dist[depart.lig][depart.col] > direct + DETOUR_MAX) {
        calculer_distances(sim, arrivee, a_pied, dist);   /* détour trop long : chemin direct */
    }
}

int distance_trajet(const t_simulation *sim, t_position depart, t_position arrivee, int a_pied)
{
    int dist[NB_LIGNES][NB_COLONNES];

    if (!est_dans_grille(depart.lig, depart.col) || !est_dans_grille(arrivee.lig, arrivee.col)) {
        return -1;
    }
    distances_trajet(sim, depart, arrivee, a_pied, dist);
    return dist[depart.lig][depart.col];
}

/* Case suivante sur le plus court chemin de "depart" vers "arrivee" : une voisine qui est
 * un pas plus près du but. Renvoie "depart" si on est déjà arrivé ou si aucun chemin n'existe. */
t_position prochain_pas(const t_simulation *sim, t_position depart, t_position arrivee, int a_pied)
{
    int dist[NB_LIGNES][NB_COLONNES];
    int k;

    if (!est_dans_grille(depart.lig, depart.col) || !est_dans_grille(arrivee.lig, arrivee.col)) {
        return depart;
    }
    distances_trajet(sim, depart, arrivee, a_pied, dist);
    if (dist[depart.lig][depart.col] <= 0) {
        return depart;
    }
    for (k = 0; k < 4; k++) {
        t_position v;
        v.lig = depart.lig + DL[k];
        v.col = depart.col + DC[k];
        if (est_dans_grille(v.lig, v.col) && dist[v.lig][v.col] == dist[depart.lig][depart.col] - 1) {
            return v;
        }
    }
    return depart;
}

/* Station la plus proche de "depart", à pied. Renvoie 0 s'il n'y en a aucune d'accessible. */
static int station_la_plus_proche(const t_simulation *sim, t_position depart, t_position *station)
{
    int dist[NB_LIGNES][NB_COLONNES];
    int l, c, meilleure = -1;

    calculer_distances(sim, depart, 1, dist);
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (sim->grille[l][c] == STATION && dist[l][c] >= 0
                && (meilleure == -1 || dist[l][c] < meilleure)) {
                meilleure = dist[l][c];
                station->lig = l;
                station->col = c;
            }
        }
    }
    return meilleure != -1;
}

/* ---------- Initialisation ---------- */

static void init_engin(t_engin *engin, t_type_engin type, t_position depart)
{
    t_engin vide = {0};   /* une structure dont tous les champs valent 0 */

    *engin = vide;        /* copie d'une structure avec = (chapitre 17) */
    engin->type = type;
    engin->pos = depart;
    engin->batterie = BATTERIE_MAX;
    engin->etat = OPERATIONNEL;
}

/* Une fois la grille remplie : drone 1 et robot 1 sur le premier centre de tri trouvé, drone 2 et
 * robot 2 sur la station la plus proche de la maison, technicien chez lui, premiers déchets (cachés). */
static void demarrer_partie(t_simulation *sim)
{
    int l, c, depart_trouve = 0;
    t_position depart = {0, 0}, depart2;

    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (sim->grille[l][c] == MAISON) {
                sim->technicien.maison.lig = l;
                sim->technicien.maison.col = c;
            }
            if (!depart_trouve && est_centre(sim->grille[l][c])) {
                depart.lig = l;
                depart.col = c;
                depart_trouve = 1;
            }
        }
    }
    init_engin(&sim->engins[DRONE], DRONE, depart);
    init_engin(&sim->engins[ROBOT], ROBOT, depart);
    if (!station_la_plus_proche(sim, sim->technicien.maison, &depart2)) {
        depart2 = depart;
    }
    init_engin(&sim->engins[DRONE_2], DRONE_2, depart2);
    init_engin(&sim->engins[ROBOT_2], ROBOT_2, depart2);
    sim->technicien.pos = sim->technicien.maison;
    sim->technicien.etat = A_LA_MAISON;
    sim->engin_actif = DRONE;
    sim->en_cours = 1;
    placer_dechets_depart(sim);
    sim->prochaine_apparition = delai_apparition(nb_dechets_au_sol(sim));
    ecrire_message(sim, "Pilotez le drone 1 (Tab : engin suivant) ou passez en mode automatique (A).");
}

/* Met tous les champs de la simulation à 0 : aucune valeur au hasard en mémoire */
static void vider_simulation(t_simulation *sim)
{
    t_simulation vide = {0};

    *sim = vide;
}

/* Réserve fixe : toujours la même (pratique pour les tests et la soutenance) */
void init_simulation(t_simulation *sim)
{
    vider_simulation(sim);
    charger_reserve_fixe(sim);
    demarrer_partie(sim);
}

/* Réserve générée au hasard, vérifiée par reserve_bien_proportionnee() (extension E1) */
void init_simulation_aleatoire(t_simulation *sim)
{
    vider_simulation(sim);
    generer_reserve_aleatoire(sim);   /* garde la réserve fixe si aucune réserve tirée n'est correcte */
    demarrer_partie(sim);
}

/* ---------- Engins ---------- */

t_engin *engin_pilote(t_simulation *sim)
{
    return &sim->engins[sim->engin_actif];
}

int est_un_drone(const t_engin *engin)
{
    return engin->type == DRONE || engin->type == DRONE_2;
}

const char *nom_engin(const t_engin *engin)
{
    static const char *NOMS[NB_ENGINS] = {"drone 1", "robot 1", "drone 2", "robot 2"};
    return NOMS[engin->type];
}

int charge_totale(const t_engin *engin)
{
    int t, total = 0;

    for (t = 0; t < NB_TYPES_DECHETS; t++) {
        total += engin->charge[t];
    }
    return total;
}

/* Déplacement d'une case dans une direction. Renvoie 1 si l'engin a bougé, 0 sinon. */
int deplacer_engin(t_simulation *sim, t_engin *engin, t_commande direction)
{
    int lig = engin->pos.lig, col = engin->pos.col;

    switch (direction) {
        case HAUT:   lig--; break;
        case BAS:    lig++; break;
        case GAUCHE: col--; break;
        case DROITE: col++; break;
        default:     return 0;   /* pas une direction : on ne bouge pas */
    }
    if (!case_franchissable(sim, lig, col)) {
        return 0;
    }
    engin->pos.lig = lig;
    engin->pos.col = col;
    return 1;
}

/* Explique pourquoi un engin ne peut pas être piloté. Renvoie 1 s'il est pilotable. */
static int verifier_pilotable(t_simulation *sim, t_engin *engin)
{
    char texte[TAILLE_MESSAGE];

    switch (engin->etat) {
        case OPERATIONNEL:
            return 1;
        case EN_RECHARGE:
            snprintf(texte, sizeof(texte), "Le %s se recharge (encore %d s).", nom_engin(engin),
                     (engin->temps_recharge + TICKS_PAR_SECONDE - 1) / TICKS_PAR_SECONDE);
            break;
        case EN_PANNE:
            snprintf(texte, sizeof(texte), "Le %s est en panne : le technicien arrive (Tab : autre engin).",
                     nom_engin(engin));
            break;
        default:
            snprintf(texte, sizeof(texte), "Le %s est ramene a la station par le technicien.", nom_engin(engin));
            break;
    }
    ecrire_message(sim, texte);
    return 0;
}

/* Clic sur une case : l'engin piloté s'y rendra seul par le plus court chemin.
 * Renvoie 1 si le trajet est lancé. */
int definir_destination(t_simulation *sim, int lig, int col)
{
    t_engin *engin = engin_pilote(sim);
    t_position cible;
    char texte[TAILLE_MESSAGE];
    int distance, besoin;

    if (!est_dans_grille(lig, col) || !verifier_pilotable(sim, engin)) {
        return 0;
    }
    cible.lig = lig;
    cible.col = col;
    distance = distance_trajet(sim, engin->pos, cible, 0);
    if (distance < 0) {
        ecrire_message(sim, "Destination inaccessible (obstacle ou maison).");
        signaler(sim, EVT_REFUS);
        return 0;
    }

    /* Assez de batterie pour arriver ? (arriver à 0 % n'est permis que sur une station) */
    besoin = distance * consommation_deplacement(engin);
    if (besoin > engin->batterie || (besoin == engin->batterie && besoin > 0 && sim->grille[lig][col] != STATION)) {
        snprintf(texte, sizeof(texte), "Batterie insuffisante : ce trajet use %d %%, il reste %d %%.",
                 besoin, engin->batterie);
        ecrire_message(sim, texte);
        signaler(sim, EVT_REFUS);
        return 0;
    }

    engin->destination = cible;
    engin->a_destination = !meme_position(engin->pos, cible);
    engin->attente_pas = 0;
    engin->reprise_en_main = DUREE_REPRISE_EN_MAIN;   /* en mode auto, le pilote respecte ce trajet */
    if (engin->a_destination) {
        ecrire_message(sim, "En route !");
        signaler(sim, EVT_EN_ROUTE);
    } else {
        ecrire_message(sim, "Deja sur place.");
    }
    return engin->a_destination;
}

/* ---------- Batteries, recharges et pannes ---------- */

/* % de batterie consommés par un pas : le drone vole et consomme plus ;
 * le robot consomme plus quand il est chargé. */
int consommation_deplacement(const t_engin *engin)
{
    if (est_un_drone(engin)) {
        return CONSO_DRONE;
    }
    return CONSO_ROBOT_VIDE + CONSO_ROBOT_PAR_DECHET * charge_totale(engin);
}

/* Durée (en ticks) pour remonter de "batterie" à 100 % : proportionnelle à ce qui manque.
 * Batterie vide : DUREE_RECHARGE (5 s) ; à 50 % : 2,5 s ; à 90 % : 0,5 s. Au moins un tick. */
int duree_recharge(int batterie)
{
    int manque = BATTERIE_MAX - batterie;
    int duree = (DUREE_RECHARGE * manque + BATTERIE_MAX - 1) / BATTERIE_MAX;   /* arrondi au-dessus */

    if (duree < 1) {
        duree = 1;
    }
    return duree;
}

/* L'engin s'immobilise sur la station jusqu'à 100 % ; sa batterie remonte peu à peu. */
void demarrer_recharge(t_simulation *sim, t_engin *engin)
{
    char texte[TAILLE_MESSAGE];

    engin->etat = EN_RECHARGE;
    engin->a_destination = 0;
    engin->duree_recharge = duree_recharge(engin->batterie);
    engin->temps_recharge = engin->duree_recharge;
    engin->batterie_debut_recharge = engin->batterie;
    sim->stats.nb_recharges++;
    signaler(sim, EVT_RECHARGE);
    snprintf(texte, sizeof(texte), "Recharge du %s : %d,%d s.", nom_engin(engin),
             engin->duree_recharge / TICKS_PAR_SECONDE, engin->duree_recharge % TICKS_PAR_SECONDE);
    ecrire_message(sim, texte);
}

/* Batterie vide : l'engin s'arrête sur place et attend le technicien. */
void declencher_panne(t_simulation *sim, t_engin *engin)
{
    char texte[TAILLE_MESSAGE];

    engin->batterie = 0;
    engin->etat = EN_PANNE;
    engin->a_destination = 0;
    sim->stats.nb_pannes++;
    signaler(sim, EVT_PANNE);
    snprintf(texte, sizeof(texte), "Panne de batterie du %s ! Le technicien quitte sa maison.", nom_engin(engin));
    ecrire_message(sim, texte);
}

/* Ce qui se passe quand un engin arrive sur une case (pas manuel ou trajet automatique) */
static void arriver_sur_case(t_simulation *sim, t_engin *engin, int conso)
{
    char texte[TAILLE_MESSAGE];

    engin->batterie -= conso;
    if (engin->batterie < 0) {
        engin->batterie = 0;
    }

    if (est_un_drone(engin)) {
        detecter_dechets(sim, engin);
    } else if (!deposer_dechets(sim, engin)) {
        ramasser_dechet(sim, engin);
    }

    if (sim->grille[engin->pos.lig][engin->pos.col] == STATION && engin->batterie < BATTERIE_MAX) {
        demarrer_recharge(sim, engin);
    } else if (engin->batterie == 0) {
        declencher_panne(sim, engin);
    } else if (engin->batterie <= SEUIL_BATTERIE_FAIBLE && engin->batterie + conso > SEUIL_BATTERIE_FAIBLE) {
        snprintf(texte, sizeof(texte), "Batterie faible du %s (%d %%) : allez sur une station (+).",
                 nom_engin(engin), engin->batterie);
        ecrire_message(sim, texte);
        signaler(sim, EVT_BATTERIE_FAIBLE);
    }
}

/* ---------- Commandes de l'utilisateur ---------- */

/* On passe aux commandes de l'engin "type" (touches 1 à 4, ou Tab) */
static void choisir_engin(t_simulation *sim, t_type_engin type)
{
    char texte[TAILLE_MESSAGE];

    sim->engin_actif = type;
    snprintf(texte, sizeof(texte), "Vous pilotez le %s.", nom_engin(&sim->engins[type]));
    ecrire_message(sim, texte);
    signaler(sim, EVT_CHANGER_ENGIN);
}

void appliquer_commande(t_simulation *sim, t_commande cmd)
{
    t_engin *engin = engin_pilote(sim);
    int conso;

    if (!sim->en_cours) {
        return;
    }
    switch (cmd) {
        case QUITTER:
            sim->en_cours = 0;
            break;

        case MODE_AUTO:
            basculer_mode_auto(sim);
            break;

        case CHANGER_ENGIN:   /* engin suivant : drone 1, robot 1, drone 2, robot 2, puis on recommence */
            if (sim->engin_actif == NB_ENGINS - 1) {
                choisir_engin(sim, DRONE);
            } else {
                choisir_engin(sim, (t_type_engin) (sim->engin_actif + 1));
            }
            break;

        case PILOTER_DRONE_1: choisir_engin(sim, DRONE);   break;
        case PILOTER_DRONE_2: choisir_engin(sim, DRONE_2); break;
        case PILOTER_ROBOT_1: choisir_engin(sim, ROBOT);   break;
        case PILOTER_ROBOT_2: choisir_engin(sim, ROBOT_2); break;

        case HAUT:
        case BAS:
        case GAUCHE:
        case DROITE:
            if (!verifier_pilotable(sim, engin)) {
                break;
            }
            engin->a_destination = 0;   /* une touche annule le trajet automatique */
            engin->reprise_en_main = DUREE_REPRISE_EN_MAIN;   /* le joueur a la main, même en mode auto */
            conso = consommation_deplacement(engin);   /* avant un éventuel ramassage */
            if (!deplacer_engin(sim, engin, cmd)) {
                ecrire_message(sim, "Deplacement impossible (obstacle, maison ou bord).");
                signaler(sim, EVT_REFUS);
                break;
            }
            sim->message[0] = '\0';
            arriver_sur_case(sim, engin, conso);
            break;

        default:
            break;   /* AUCUNE, CLIC (géré par definir_destination) : rien à faire ici */
    }
}

/* ---------- Le temps qui passe ---------- */

/* Recharge, ou un pas du trajet automatique (clic ou mode auto) d'un engin, pendant un tick */
static void mettre_a_jour_engin(t_simulation *sim, t_engin *engin)
{
    char texte[TAILLE_MESSAGE];
    t_position suivant;
    int conso;

    if (engin->etat == EN_RECHARGE) {
        engin->temps_recharge--;
        engin->batterie = engin->batterie_debut_recharge
                        + (BATTERIE_MAX - engin->batterie_debut_recharge)
                          * (engin->duree_recharge - engin->temps_recharge) / engin->duree_recharge;
        if (engin->temps_recharge <= 0) {
            engin->batterie = BATTERIE_MAX;
            engin->etat = OPERATIONNEL;
            snprintf(texte, sizeof(texte), "Le %s est recharge a 100 %%.", nom_engin(engin));
            ecrire_message(sim, texte);
            signaler(sim, EVT_RECHARGE_FINIE);
        }
        return;
    }

    if (engin->etat != OPERATIONNEL || !engin->a_destination) {
        return;
    }
    if (engin->attente_pas > 0) {   /* un pas tous les TICKS_PAR_CASE_ENGIN ticks */
        engin->attente_pas--;
        return;
    }
    engin->attente_pas = TICKS_PAR_CASE_ENGIN - 1;

    suivant = prochain_pas(sim, engin->pos, engin->destination, 0);
    if (meme_position(suivant, engin->pos)) {
        engin->a_destination = 0;   /* arrivé, ou plus de chemin */
        return;
    }
    conso = consommation_deplacement(engin);
    engin->pos = suivant;
    arriver_sur_case(sim, engin, conso);
    if (meme_position(engin->pos, engin->destination)) {
        engin->a_destination = 0;
    }
}

/* Le technicien, pendant un tick : il part de sa maison, va chercher l'engin en panne,
 * le porte jusqu'à la station la plus proche, puis rentre chez lui. */
static void mettre_a_jour_technicien(t_simulation *sim)
{
    t_technicien *tech = &sim->technicien;
    t_engin *engin;
    char texte[TAILLE_MESSAGE];
    int t;

    /* Libre (chez lui ou sur le retour) : un engin en panne le fait partir */
    for (t = 0; t < NB_ENGINS && (tech->etat == A_LA_MAISON || tech->etat == RENTRE); t++) {
        if (sim->engins[t].etat == EN_PANNE) {
            if (tech->etat == A_LA_MAISON) {
                signaler(sim, EVT_TECHNICIEN_PART);
            }
            tech->etat = VA_CHERCHER;
            tech->cible = (t_type_engin) t;
            tech->attente_pas = 0;
        }
    }
    if (tech->etat == A_LA_MAISON) {
        return;
    }
    if (tech->attente_pas > 0) {   /* un pas tous les TICKS_PAR_CASE_PIETON ticks */
        tech->attente_pas--;
        return;
    }
    tech->attente_pas = TICKS_PAR_CASE_PIETON - 1;
    engin = &sim->engins[tech->cible];

    switch (tech->etat) {
        case VA_CHERCHER:
            tech->pos = prochain_pas(sim, tech->pos, engin->pos, 1);
            if (meme_position(tech->pos, engin->pos)) {
                if (!station_la_plus_proche(sim, engin->pos, &tech->station)) {
                    tech->station = engin->pos;   /* aucune station : on recharge sur place */
                }
                engin->etat = TRANSPORTE;
                tech->etat = RAMENE;
                snprintf(texte, sizeof(texte), "Le technicien a recupere le %s.", nom_engin(engin));
                ecrire_message(sim, texte);
            }
            break;

        case RAMENE:
            tech->pos = prochain_pas(sim, tech->pos, tech->station, 1);
            engin->pos = tech->pos;   /* il porte l'engin */
            if (meme_position(tech->pos, tech->station)) {
                demarrer_recharge(sim, engin);
                signaler(sim, EVT_TECHNICIEN_DEPOSE);
                tech->etat = RENTRE;
                snprintf(texte, sizeof(texte), "Le %s est depose a la station ; le technicien rentre.",
                         nom_engin(engin));
                ecrire_message(sim, texte);
            }
            break;

        default:   /* RENTRE */
            tech->pos = prochain_pas(sim, tech->pos, tech->maison, 1);
            if (meme_position(tech->pos, tech->maison)) {
                tech->etat = A_LA_MAISON;
            }
            break;
    }
}

void avancer_temps(t_simulation *sim)
{
    int t;

    if (!sim->en_cours) {
        return;
    }
    for (t = 0; t < NB_ENGINS; t++) {
        if (sim->engins[t].reprise_en_main > 0) {
            sim->engins[t].reprise_en_main--;
        }
    }
    if (sim->mode_auto) {
        piloter_automatiquement(sim);
    }
    for (t = 0; t < NB_ENGINS; t++) {
        mettre_a_jour_engin(sim, &sim->engins[t]);
    }
    mettre_a_jour_technicien(sim);
    faire_apparaitre_dechet(sim);
    mettre_a_jour_pollution(sim);
    sim->stats.nb_ticks++;
}
