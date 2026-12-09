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
#include <stdlib.h>
#include <string.h>
#include "simulation.h"

static const int DL[4] = {-1, 1, 0, 0};
static const int DC[4] = {0, 0, -1, 1};

#define DETOUR_MAX 2   /* cases de plus acceptées pour contourner une station ou un centre de tri */

/* ---------- Messages et événements ---------- */

/* Écrit un message pour l'IHM sans dépasser le tableau */
void ecrire_message(t_simulation *sim, const char *texte)
{
    strncpy(sim->message, texte, TAILLE_MESSAGE - 1);
    sim->message[TAILLE_MESSAGE - 1] = '\0';
}

/* Note un événement (bit) : l'IHM le lira avec lire_evenements() pour jouer un son */
void signaler(t_simulation *sim, t_evenement evt)
{
    sim->evenements = sim->evenements | (int) evt;
}

int lire_evenements(t_simulation *sim)
{
    int evts;

    if (sim == NULL) {
        return 0;
    }
    evts = sim->evenements;
    sim->evenements = 0;
    return evts;
}

int meme_position(t_position a, t_position b)
{
    return a.lig == b.lig && a.col == b.col;
}

/* ---------- Initialisation ---------- */

static void init_engin(t_engin *engin, t_position depart)
{
    memset(engin, 0, sizeof(*engin));
    engin->pos = depart;
    engin->batterie = BATTERIE_MAX;
    engin->etat = OPERATIONNEL;
    engin->en_service = 1;
}

/* Garage des renforts : la station la plus proche de la maison du technicien */
static t_position trouver_garage(const t_simulation *sim)
{
    int dist[NB_LIGNES][NB_COLONNES];
    int l, c, meilleure = -1;
    t_position garage = sim->drone.pos;

    calculer_distances(sim, sim->technicien.maison, 1, dist);
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (sim->grille[l][c] == STATION && dist[l][c] >= 0 && (meilleure < 0 || dist[l][c] < meilleure)) {
                meilleure = dist[l][c];
                garage.lig = l;
                garage.col = c;
            }
        }
    }
    return garage;
}

/* Une fois la grille remplie : engins sur le premier centre de tri trouvé, technicien chez lui,
 * premiers déchets (cachés), et compte à rebours avant le déchet suivant. */
static void demarrer_partie(t_simulation *sim)
{
    int l, c, depart_trouve = 0;
    t_position depart = {0, 0};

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
    init_engin(&sim->drone, depart);
    init_engin(&sim->robot, depart);
    sim->garage = trouver_garage(sim);
    init_engin(&sim->drone_renfort, sim->garage);   /* rangés au garage : pas sur la carte */
    init_engin(&sim->robot_renfort, sim->garage);
    sim->drone_renfort.en_service = 0;
    sim->robot_renfort.en_service = 0;
    sim->technicien.pos = sim->technicien.maison;
    sim->technicien.etat = A_LA_MAISON;
    sim->engin_actif = DRONE;
    sim->en_cours = 1;
    placer_dechets_depart(sim);
    sim->prochaine_apparition = delai_apparition(nb_dechets_au_sol(sim));
    ecrire_message(sim, "Cliquez sur une case pour y envoyer le drone (A : mode automatique).");
}

/* Réserve fixe : toujours la même (pratique pour les tests et la soutenance) */
void init_simulation(t_simulation *sim)
{
    if (sim == NULL) {
        return;
    }
    memset(sim, 0, sizeof(*sim));   /* aucune valeur au hasard en mémoire */
    charger_reserve_fixe(sim);
    demarrer_partie(sim);
}

/* Réserve générée au hasard, vérifiée par reserve_bien_proportionnee() (extension E1) */
void init_simulation_aleatoire(t_simulation *sim)
{
    if (sim == NULL) {
        return;
    }
    memset(sim, 0, sizeof(*sim));
    generer_reserve_aleatoire(sim);   /* garde la réserve fixe si aucune réserve tirée n'est correcte */
    demarrer_partie(sim);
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

/* Type de déchets accepté par un centre de tri (à n'appeler que sur un centre) */
t_type_dechet type_du_centre(t_case terrain)
{
    if (terrain == CENTRE_VERRE) {
        return VERRE;
    }
    if (terrain == CENTRE_METAL) {
        return METAL;
    }
    return PLASTIQUE;
}

/* Centre de tri qui accepte un type de déchets */
t_case centre_du_type(t_type_dechet type)
{
    if (type == VERRE) {
        return CENTRE_VERRE;
    }
    if (type == METAL) {
        return CENTRE_METAL;
    }
    return CENTRE_PLASTIQUE;
}

/* Un engin peut aller partout sauf sur les obstacles et dans la maison */
int case_franchissable(const t_simulation *sim, int lig, int col)
{
    if (sim == NULL || !est_dans_grille(lig, col)) {
        return 0;
    }
    return !est_obstacle(sim->grille[lig][col]) && sim->grille[lig][col] != MAISON;
}

/* Le technicien peut aller partout sauf sur les obstacles */
int case_praticable_a_pied(const t_simulation *sim, int lig, int col)
{
    if (sim == NULL || !est_dans_grille(lig, col)) {
        return 0;
    }
    return !est_obstacle(sim->grille[lig][col]);
}

/* ---------- Plus courts chemins ---------- */

static int praticable(const t_simulation *sim, int lig, int col, int a_pied)
{
    if (a_pied) {
        return case_praticable_a_pied(sim, lig, col);
    }
    return case_franchissable(sim, lig, col);
}

/* Stations et centres de tri : un engin en trajet automatique ne fait qu'y arriver, il ne passe
 * pas dessus en chemin (sinon il s'arrêterait pour se recharger ou viderait sa benne). */
static int case_etape_interdite(const t_simulation *sim, int lig, int col)
{
    return est_dans_grille(lig, col) && (sim->grille[lig][col] == STATION || est_centre(sim->grille[lig][col]));
}

/* Remplit dist[l][c] = nombre de pas pour aller de (l, c) jusqu'à "cible",
 * ou -1 si c'est impossible. Parcours en largeur avec une file.
 * Si "depart" n'est pas NULL, les stations et centres sont évités, sauf "cible" et "depart". */
static void calculer_distances_en_evitant(const t_simulation *sim, t_position cible, int a_pied,
                                          const t_position *depart, int dist[NB_LIGNES][NB_COLONNES])
{
    t_position file[NB_LIGNES * NB_COLONNES];
    int debut = 0, fin = 0;
    int l, c, k;

    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            dist[l][c] = -1;
        }
    }
    if (!praticable(sim, cible.lig, cible.col, a_pied)) {
        return;
    }

    dist[cible.lig][cible.col] = 0;
    file[fin++] = cible;
    while (debut < fin) {
        t_position p = file[debut++];
        for (k = 0; k < 4; k++) {
            int nl = p.lig + DL[k];
            int nc = p.col + DC[k];
            if (praticable(sim, nl, nc, a_pied) && dist[nl][nc] == -1
                && !(depart != NULL && case_etape_interdite(sim, nl, nc)
                     && !(nl == depart->lig && nc == depart->col))) {
                dist[nl][nc] = dist[p.lig][p.col] + 1;
                file[fin].lig = nl;
                file[fin].col = nc;
                fin++;
            }
        }
    }
}

void calculer_distances(const t_simulation *sim, t_position cible, int a_pied, int dist[NB_LIGNES][NB_COLONNES])
{
    calculer_distances_en_evitant(sim, cible, a_pied, NULL, dist);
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
    calculer_distances_en_evitant(sim, arrivee, a_pied, &depart, dist);
    if (dist[depart.lig][depart.col] < 0 || dist[depart.lig][depart.col] > direct + DETOUR_MAX) {
        calculer_distances(sim, arrivee, a_pied, dist);   /* détour trop long : chemin direct */
    }
}

int distance_trajet(const t_simulation *sim, t_position depart, t_position arrivee, int a_pied)
{
    int dist[NB_LIGNES][NB_COLONNES];

    if (sim == NULL || !est_dans_grille(depart.lig, depart.col) || !est_dans_grille(arrivee.lig, arrivee.col)) {
        return -1;
    }
    distances_trajet(sim, depart, arrivee, a_pied, dist);
    return dist[depart.lig][depart.col];
}

/* Case suivante sur le plus court chemin de "depart" vers "arrivee".
 * Renvoie "depart" si on est déjà arrivé ou si aucun chemin n'existe. */
t_position prochain_pas(const t_simulation *sim, t_position depart, t_position arrivee, int a_pied)
{
    int dist[NB_LIGNES][NB_COLONNES];
    int k;

    if (sim == NULL || !est_dans_grille(depart.lig, depart.col) || !est_dans_grille(arrivee.lig, arrivee.col)) {
        return depart;
    }
    distances_trajet(sim, depart, arrivee, a_pied, dist);
    if (dist[depart.lig][depart.col] <= 0) {
        return depart;
    }
    for (k = 0; k < 4; k++) {
        int nl = depart.lig + DL[k];
        int nc = depart.col + DC[k];
        if (est_dans_grille(nl, nc) && dist[nl][nc] == dist[depart.lig][depart.col] - 1) {
            t_position suivant;
            suivant.lig = nl;
            suivant.col = nc;
            return suivant;
        }
    }
    return depart;
}

/* Station la plus proche de "depart" (à pied). Renvoie 0 s'il n'y en a aucune d'accessible. */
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

/* ---------- Engins ---------- */

t_engin *engin_pilote(t_simulation *sim)
{
    if (sim->engin_actif == DRONE) {
        return &sim->drone;
    }
    return &sim->robot;
}

t_engin *engin_de_type(t_simulation *sim, t_type_engin type)
{
    switch (type) {
        case DRONE:         return &sim->drone;
        case DRONE_RENFORT: return &sim->drone_renfort;
        case ROBOT_RENFORT: return &sim->robot_renfort;
        default:            return &sim->robot;
    }
}

int est_un_drone(const t_simulation *sim, const t_engin *engin)
{
    return sim != NULL && (engin == &sim->drone || engin == &sim->drone_renfort);
}

const char *nom_engin(const t_simulation *sim, const t_engin *engin)
{
    if (sim != NULL && engin == &sim->drone_renfort) {
        return "drone de renfort";
    }
    if (sim != NULL && engin == &sim->robot_renfort) {
        return "robot de renfort";
    }
    if (est_un_drone(sim, engin)) {
        return "drone";
    }
    return "robot";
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
    int lig, col;

    if (sim == NULL || engin == NULL) {
        return 0;
    }

    lig = engin->pos.lig;
    col = engin->pos.col;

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
            snprintf(texte, sizeof(texte), "Le %s se recharge (encore %d s).", nom_engin(sim, engin),
                     (engin->temps_recharge + TICKS_PAR_SECONDE - 1) / TICKS_PAR_SECONDE);
            break;
        case EN_PANNE:
            snprintf(texte, sizeof(texte), "Le %s est en panne : le technicien arrive (Tab : autre engin).",
                     nom_engin(sim, engin));
            break;
        default:
            snprintf(texte, sizeof(texte), "Le %s est ramene a la station par le technicien.",
                     nom_engin(sim, engin));
            break;
    }
    ecrire_message(sim, texte);
    return 0;
}

/* Clic sur une case : l'engin piloté s'y rendra seul par le plus court chemin.
 * Renvoie 1 si le trajet est lancé. */
int definir_destination(t_simulation *sim, int lig, int col)
{
    t_engin *engin;
    t_position cible;
    char texte[TAILLE_MESSAGE];
    int distance, besoin;

    if (sim == NULL || !est_dans_grille(lig, col)) {
        return 0;
    }
    engin = engin_pilote(sim);
    if (!verifier_pilotable(sim, engin)) {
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
    besoin = distance * consommation_deplacement(sim, engin);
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
int consommation_deplacement(const t_simulation *sim, const t_engin *engin)
{
    if (sim == NULL || engin == NULL) {
        return 0;
    }
    if (est_un_drone(sim, engin)) {
        return CONSO_DRONE;
    }
    return CONSO_ROBOT_VIDE + CONSO_ROBOT_PAR_DECHET * charge_totale(engin);
}

/* Durée (en ticks) pour remonter de "batterie" à 100 % : proportionnelle à ce qui manque.
 * Batterie vide : DUREE_RECHARGE (5 s) ; à 50 % : 2,5 s ; à 90 % : 0,5 s. Au moins un tick. */
int duree_recharge(int batterie)
{
    int manque = BATTERIE_MAX - batterie;
    int duree;

    if (manque <= 0) {
        return 1;
    }
    duree = (DUREE_RECHARGE * manque + BATTERIE_MAX - 1) / BATTERIE_MAX;   /* arrondi au-dessus */
    if (duree < 1) {
        duree = 1;
    }
    return duree;
}

/* L'engin s'immobilise sur la station jusqu'à 100 % ; sa batterie remonte peu à peu. */
void demarrer_recharge(t_simulation *sim, t_engin *engin)
{
    char texte[TAILLE_MESSAGE];

    if (sim == NULL || engin == NULL) {
        return;
    }
    engin->etat = EN_RECHARGE;
    engin->a_destination = 0;
    engin->duree_recharge = duree_recharge(engin->batterie);
    engin->temps_recharge = engin->duree_recharge;
    engin->batterie_debut_recharge = engin->batterie;
    sim->stats.nb_recharges++;
    signaler(sim, EVT_RECHARGE);
    snprintf(texte, sizeof(texte), "Recharge du %s : %d,%d s.", nom_engin(sim, engin),
             engin->duree_recharge / TICKS_PAR_SECONDE, engin->duree_recharge % TICKS_PAR_SECONDE);
    ecrire_message(sim, texte);
}

/* Batterie vide : l'engin s'arrête sur place et attend le technicien. */
void declencher_panne(t_simulation *sim, t_engin *engin)
{
    char texte[TAILLE_MESSAGE];

    if (sim == NULL || engin == NULL) {
        return;
    }
    engin->batterie = 0;
    engin->etat = EN_PANNE;
    engin->a_destination = 0;
    sim->stats.nb_pannes++;
    signaler(sim, EVT_PANNE);
    snprintf(texte, sizeof(texte), "Panne de batterie du %s ! Le technicien quitte sa maison.",
             nom_engin(sim, engin));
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

    if (est_un_drone(sim, engin)) {
        detecter_dechets_engin(sim, engin);
    } else if (!deposer_dechets_engin(sim, engin)) {
        ramasser_dechet_engin(sim, engin);
    }

    if (sim->grille[engin->pos.lig][engin->pos.col] == STATION && engin->batterie < BATTERIE_MAX) {
        demarrer_recharge(sim, engin);
    } else if (engin->batterie == 0) {
        declencher_panne(sim, engin);
    } else if (engin->batterie <= SEUIL_BATTERIE_FAIBLE && engin->batterie + conso > SEUIL_BATTERIE_FAIBLE) {
        snprintf(texte, sizeof(texte), "Batterie faible du %s (%d %%) : allez sur une station (+).",
                 nom_engin(sim, engin), engin->batterie);
        ecrire_message(sim, texte);
        signaler(sim, EVT_BATTERIE_FAIBLE);
    }
}

/* ---------- Commandes de l'utilisateur ---------- */

void appliquer_commande(t_simulation *sim, t_commande cmd)
{
    t_engin *engin;
    int conso;

    if (sim == NULL || !sim->en_cours) {
        return;
    }

    switch (cmd) {
        case QUITTER:
            sim->en_cours = 0;
            break;

        case MODE_AUTO:
            basculer_mode_auto(sim);
            break;

        case CHANGER_ENGIN:
            if (sim->engin_actif == DRONE) {
                sim->engin_actif = ROBOT;
                ecrire_message(sim, "Vous pilotez le ROBOT.");
            } else {
                sim->engin_actif = DRONE;
                ecrire_message(sim, "Vous pilotez le DRONE.");
            }
            signaler(sim, EVT_CHANGER_ENGIN);
            break;

        case HAUT:
        case BAS:
        case GAUCHE:
        case DROITE:
            engin = engin_pilote(sim);
            if (!verifier_pilotable(sim, engin)) {
                break;
            }
            engin->a_destination = 0;   /* une touche annule le trajet automatique */
            engin->reprise_en_main = DUREE_REPRISE_EN_MAIN;   /* le joueur a la main, même en mode auto */
            conso = consommation_deplacement(sim, engin);   /* avant un éventuel ramassage */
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

/* Trajet automatique (clic) et recharge d'un engin, pendant un tick */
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
            snprintf(texte, sizeof(texte), "Le %s est recharge a 100 %%.", nom_engin(sim, engin));
            ecrire_message(sim, texte);
            signaler(sim, EVT_RECHARGE_FINIE);
        }
        return;
    }

    if (engin->etat != OPERATIONNEL || !engin->a_destination) {
        return;
    }
    if (engin->attente_pas > 0) {
        engin->attente_pas--;
        return;
    }
    engin->attente_pas = TICKS_PAR_CASE_ENGIN - 1;

    suivant = prochain_pas(sim, engin->pos, engin->destination, 0);
    if (meme_position(suivant, engin->pos)) {
        engin->a_destination = 0;   /* arrivé, ou plus de chemin */
        return;
    }
    conso = consommation_deplacement(sim, engin);
    engin->pos = suivant;
    arriver_sur_case(sim, engin, conso);
    if (meme_position(engin->pos, engin->destination)) {
        engin->a_destination = 0;
    }
}

/* Renvoie 1 et remplit "cible" si un engin (en service) attend le technicien */
static int engin_en_attente(t_simulation *sim, t_type_engin *cible)
{
    int t;

    for (t = 0; t < NB_ENGINS; t++) {
        t_engin *e = engin_de_type(sim, (t_type_engin) t);
        if (e->en_service && e->etat == EN_PANNE) {
            *cible = (t_type_engin) t;
            return 1;
        }
    }
    return 0;
}

/* Le technicien, pendant un tick : il part de sa maison, va chercher l'engin en panne,
 * le porte jusqu'à la station la plus proche, puis rentre chez lui. */
static void mettre_a_jour_technicien(t_simulation *sim)
{
    t_technicien *tech = &sim->technicien;
    t_engin *engin;
    char texte[TAILLE_MESSAGE];
    t_type_engin cible;

    /* Libre (chez lui ou sur le retour) : une panne le fait partir */
    if ((tech->etat == A_LA_MAISON || tech->etat == RENTRE) && engin_en_attente(sim, &cible)) {
        if (tech->etat == A_LA_MAISON) {
            signaler(sim, EVT_TECHNICIEN_PART);
        }
        tech->etat = VA_CHERCHER;
        tech->cible = cible;
        tech->attente_pas = 0;
    }
    if (tech->etat == A_LA_MAISON) {
        return;
    }

    if (tech->attente_pas > 0) {
        tech->attente_pas--;
        return;
    }
    tech->attente_pas = TICKS_PAR_CASE_PIETON - 1;
    engin = engin_de_type(sim, tech->cible);

    switch (tech->etat) {
        case VA_CHERCHER:
            tech->pos = prochain_pas(sim, tech->pos, engin->pos, 1);
            if (meme_position(tech->pos, engin->pos)) {
                if (!station_la_plus_proche(sim, engin->pos, &tech->station)) {
                    tech->station = engin->pos;   /* aucune station : on recharge sur place */
                }
                engin->etat = TRANSPORTE;
                tech->etat = RAMENE;
                snprintf(texte, sizeof(texte), "Le technicien a recupere le %s.", nom_engin(sim, engin));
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
                         nom_engin(sim, engin));
                ecrire_message(sim, texte);
            }
            break;

        case RENTRE:
            tech->pos = prochain_pas(sim, tech->pos, tech->maison, 1);
            if (meme_position(tech->pos, tech->maison)) {
                tech->etat = A_LA_MAISON;
            }
            break;

        default:
            break;
    }
}

/* Distance (en pas) de chaque case jusqu'à la station la plus proche, en volant ou en roulant */
void distances_aux_stations(const t_simulation *sim, int dist[NB_LIGNES][NB_COLONNES])
{
    t_position file[NB_LIGNES * NB_COLONNES];
    int debut = 0, fin = 0, l, c, k;

    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            dist[l][c] = -1;
            if (sim->grille[l][c] == STATION) {
                dist[l][c] = 0;
                file[fin].lig = l;
                file[fin].col = c;
                fin++;
            }
        }
    }
    while (debut < fin) {
        t_position p = file[debut++];
        for (k = 0; k < 4; k++) {
            int nl = p.lig + DL[k], nc = p.col + DC[k];
            if (praticable(sim, nl, nc, 0) && dist[nl][nc] == -1) {
                dist[nl][nc] = dist[p.lig][p.col] + 1;
                file[fin].lig = nl;
                file[fin].col = nc;
                fin++;
            }
        }
    }
}


void avancer_temps(t_simulation *sim)
{
    int t;

    if (sim == NULL || !sim->en_cours) {
        return;
    }
    if (sim->drone.reprise_en_main > 0) {
        sim->drone.reprise_en_main--;
    }
    if (sim->robot.reprise_en_main > 0) {
        sim->robot.reprise_en_main--;
    }
    piloter_automatiquement(sim);   /* mode auto, et renforts (qui se pilotent toujours seuls) */
    for (t = 0; t < NB_ENGINS; t++) {
        t_engin *e = engin_de_type(sim, (t_type_engin) t);
        if (e->en_service) {
            mettre_a_jour_engin(sim, e);
        }
    }
    mettre_a_jour_technicien(sim);
    faire_apparaitre_dechet(sim);
    mettre_a_jour_pollution(sim);
    sim->stats.nb_ticks++;
}
