/*
 * tests.c — Tests automatiques du moteur
 *
 * Le moteur ne dépend pas de l'IHM : on peut le tester sans clavier ni écran,
 * en faisant avancer le temps tick par tick.
 * Compilation et lancement : make tests
 */

#include <stdio.h>
#include <stdlib.h>
#include "simulation.h"

static int nb_reussis = 0;
static int nb_echecs = 0;

/* Affiche OK ou ECHEC pour une condition, avec le nom du test, et compte les résultats */
static void verifier(int condition, const char *nom)
{
    if (condition) {
        nb_reussis++;
        printf("  OK     %s\n", nom);
    } else {
        nb_echecs++;
        printf("  ECHEC  %s\n", nom);
    }
}

static void placer(t_engin *engin, int lig, int col)
{
    engin->pos.lig = lig;
    engin->pos.col = col;
}

/* 1 si la position p est la case (lig, col) */
static int position_vaut(t_position p, int lig, int col)
{
    return p.lig == lig && p.col == col;
}

/* 1 s'il y a en (lig, col) un déchet au sol ET détecté (donc visible à l'écran) */
static int dechet_visible_en(const t_simulation *sim, int lig, int col)
{
    int i = indice_dechet_en(sim, lig, col);
    return i != -1 && sim->dechets[i].detecte;
}

/* Réserve fixe SANS les déchets de départ (tirés au hasard) : les tests posent eux-mêmes leurs déchets */
static void init_test(t_simulation *sim)
{
    init_simulation(sim);
    sim->nb_dechets = 0;
    sim->stats.nb_apparus = 0;
    effacer_evenements(sim);
}

/* Fait avancer le temps de n ticks */
static void attendre_ticks(t_simulation *sim, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        avancer_temps(sim);
    }
}

static void test_carte(void)
{
    t_simulation sim;
    t_engin *drone = &sim.engins[DRONE];

    printf("Carte\n");
    init_test(&sim);
    verifier(sim.grille[1][7] == FORET && sim.grille[1][21] == FALAISE && sim.grille[7][15] == EAU,
             "T1  les trois obstacles naturels sont charges");
    verifier(sim.grille[1][1] == CENTRE_PLASTIQUE && sim.grille[7][38] == CENTRE_VERRE
             && sim.grille[11][28] == CENTRE_METAL, "T1b les centres de tri des 3 types sont charges");
    verifier(sim.grille[9][12] == MAISON && position_vaut(sim.technicien.pos, 9, 12)
             && sim.technicien.etat == A_LA_MAISON, "T1c le technicien demarre dans sa maison");
    verifier(position_vaut(drone->pos, 1, 1) && drone->batterie == BATTERIE_MAX,
             "T1d les engins demarrent sur un centre, batterie pleine");
}

static void test_reserve_aleatoire(void)
{
    t_simulation sim, autre;
    int graine, toutes_bonnes = 1, toutes_aleatoires = 1, l, c, differentes = 0;

    printf("Reserve aleatoire (E1) et proportions\n");
    init_simulation(&sim);
    verifier(reserve_bien_proportionnee(&sim), "G1  la reserve fixe est bien proportionnee");

    for (graine = 1; graine <= 50; graine++) {
        srand((unsigned int) graine);
        init_simulation_aleatoire(&sim);
        toutes_aleatoires = toutes_aleatoires && sim.reserve_aleatoire;
        toutes_bonnes = toutes_bonnes && reserve_bien_proportionnee(&sim);
    }
    verifier(toutes_aleatoires && toutes_bonnes, "G2  50 reserves tirees au hasard : toutes bien proportionnees");

    srand(1);
    init_simulation_aleatoire(&sim);
    srand(2);
    init_simulation_aleatoire(&autre);
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            differentes += sim.grille[l][c] != autre.grille[l][c];
        }
    }
    verifier(differentes > 100, "G3  deux reserves aleatoires sont differentes");

    /* Le controle refuse les mauvaises reserves */
    init_simulation(&sim);
    for (l = 0; l < NB_LIGNES; l++) {
        sim.grille[l][20] = FALAISE;   /* une falaise coupe la reserve en deux */
    }
    verifier(!reserve_bien_proportionnee(&sim), "G4  refusee : reserve coupee en deux");
    init_simulation(&sim);
    for (l = 0; l < NB_LIGNES / 2; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (sim.grille[l][c] == LIBRE) {
                sim.grille[l][c] = EAU;
            }
        }
    }
    verifier(!reserve_bien_proportionnee(&sim), "G5  refusee : beaucoup trop d'eau");
    init_simulation(&sim);
    sim.grille[2][3] = LIBRE;   /* une station en moins */
    verifier(!reserve_bien_proportionnee(&sim), "G6  refusee : il manque une station");
    init_simulation(&sim);
    sim.grille[1][2] = CENTRE_VERRE;   /* collé au centre plastique */
    verifier(!reserve_bien_proportionnee(&sim), "G7  refusee : deux batiments se touchent");
}

static void test_fleches_batterie_faible(void)
{
    t_simulation sim;
    t_engin *drone = &sim.engins[DRONE], *robot = &sim.engins[ROBOT];
    int k;

    printf("Fleches avec une batterie presque vide (le technicien s'en occupe)\n");
    init_test(&sim);
    appliquer_commande(&sim, CHANGER_ENGIN);
    placer(robot, 4, 4);
    robot->batterie = 2;
    robot->charge[VERRE] = 2;   /* 3 % par case : plus que ce qui reste */
    appliquer_commande(&sim, DROITE);
    verifier(position_vaut(robot->pos, 4, 5) && robot->etat == EN_PANNE,
             "F1  a 2 %, la fleche fait quand meme avancer : panne, le technicien part");
    attendre_ticks(&sim, 1);
    verifier(sim.technicien.etat == VA_CHERCHER, "F1b le technicien est en route");

    init_test(&sim);
    placer(drone, 4, 4);
    drone->batterie = 10;
    verifier(definir_destination(&sim, 4, 30) == 0, "F2  au clic, un trajet trop long reste refuse");

    /* En mode auto, le pilote ne reprend pas l'engin que le joueur dirige aux fleches */
    init_test(&sim);
    sim.prochaine_apparition = 100000;
    appliquer_commande(&sim, MODE_AUTO);
    placer(drone, 4, 4);
    drone->batterie = 8;
    for (k = 0; k < 4; k++) {
        appliquer_commande(&sim, DROITE);
        attendre_ticks(&sim, 2);
    }
    verifier(position_vaut(drone->pos, 4, 8) && drone->etat == EN_PANNE,
             "F3  mode auto : le drone suit les fleches jusqu'a la panne");

    init_test(&sim);
    sim.prochaine_apparition = 100000;
    appliquer_commande(&sim, MODE_AUTO);
    placer(drone, 4, 4);
    appliquer_commande(&sim, DROITE);
    attendre_ticks(&sim, DUREE_REPRISE_EN_MAIN - 2);
    verifier(!drone->a_destination, "F4  juste apres une fleche, le pilote auto laisse l'engin");
    attendre_ticks(&sim, 3);
    verifier(drone->a_destination, "F5  5 s plus tard, le pilote auto reprend l'engin");
}

static void test_deux_equipes(void)
{
    t_simulation sim;
    t_engin *d2 = &sim.engins[DRONE_2], *r2 = &sim.engins[ROBOT_2];
    t_position avant;
    int t, i, graine, pannes = 0, meme_dechet = 0, robot2_a_charge = 0, detecte, ramasse;

    printf("Deux drones et deux robots (cahier des charges)\n");
    init_test(&sim);
    verifier(NB_ENGINS == 4 && est_un_drone(&sim.engins[DRONE]) && est_un_drone(d2)
             && !est_un_drone(&sim.engins[ROBOT]) && !est_un_drone(r2), "E1  2 drones et 2 robots");
    for (i = 0; i < NB_ENGINS; i++) {
        verifier(sim.engins[i].etat == OPERATIONNEL && sim.engins[i].batterie == BATTERIE_MAX
                 && case_franchissable(&sim, sim.engins[i].pos.lig, sim.engins[i].pos.col),
                 "E2  au depart, les 4 engins sont sur la carte, batterie pleine");
    }
    verifier(sim.grille[d2->pos.lig][d2->pos.col] == STATION && meme_position(d2->pos, r2->pos),
             "E3  le drone 2 et le robot 2 partent d'une station");

    /* Tab : drone 1, robot 1, drone 2, robot 2, puis on recommence */
    verifier(sim.engin_actif == DRONE, "E4  au depart, on pilote le drone 1");
    appliquer_commande(&sim, CHANGER_ENGIN);
    verifier(sim.engin_actif == ROBOT, "E5  Tab : robot 1");
    appliquer_commande(&sim, CHANGER_ENGIN);
    verifier(sim.engin_actif == DRONE_2, "E6  Tab : drone 2");
    appliquer_commande(&sim, CHANGER_ENGIN);
    verifier(sim.engin_actif == ROBOT_2, "E7  Tab : robot 2");
    appliquer_commande(&sim, CHANGER_ENGIN);
    verifier(sim.engin_actif == DRONE, "E8  Tab : retour au drone 1");

    /* touches 1 à 4 : on choisit directement l'engin */
    appliquer_commande(&sim, PILOTER_ROBOT_2);
    verifier(sim.engin_actif == ROBOT_2, "E8b touche 4 : robot 2");
    appliquer_commande(&sim, PILOTER_ROBOT_1);
    verifier(sim.engin_actif == ROBOT, "E8c touche 3 : robot 1");
    appliquer_commande(&sim, PILOTER_DRONE_2);
    verifier(sim.engin_actif == DRONE_2, "E8d touche 2 : drone 2");
    appliquer_commande(&sim, PILOTER_DRONE_1);
    verifier(sim.engin_actif == DRONE, "E8e touche 1 : drone 1");

    /* on pilote le drone 2 : seul lui bouge */
    sim.engin_actif = DRONE_2;
    placer(d2, 4, 9);
    avant = sim.engins[DRONE].pos;
    appliquer_commande(&sim, DROITE);
    verifier(d2->pos.lig == 4 && d2->pos.col == 10 && meme_position(sim.engins[DRONE].pos, avant),
             "E9  une fleche deplace seulement l'engin pilote");

    /* le drone 2 detecte, le robot 2 ramasse */
    init_test(&sim);
    ajouter_dechet(&sim, 5, 10, PLASTIQUE);
    placer(d2, 4, 9);
    detecte = detecter_dechets(&sim, d2);
    placer(r2, 5, 10);
    ramasse = ramasser_dechet(&sim, r2);
    verifier(detecte == 1 && ramasse == 1 && r2->charge[PLASTIQUE] == 1,
             "E10 le drone 2 detecte, le robot 2 ramasse");

    /* mode auto : 10 parties de 10 minutes */
    for (graine = 1; graine <= 10; graine++) {
        srand((unsigned int) graine);
        init_simulation_aleatoire(&sim);
        appliquer_commande(&sim, MODE_AUTO);
        for (t = 0; t < 6000; t++) {
            avancer_temps(&sim);
            if (sim.engins[ROBOT].a_destination && sim.engins[ROBOT_2].a_destination
                && meme_position(sim.engins[ROBOT].destination, sim.engins[ROBOT_2].destination)
                && indice_dechet_en(&sim, sim.engins[ROBOT].destination.lig, sim.engins[ROBOT].destination.col) != -1) {
                meme_dechet++;
            }
            if (charge_totale(&sim.engins[ROBOT_2]) > 0) {
                robot2_a_charge = 1;
            }
        }
        pannes += sim.stats.nb_pannes;
    }
    verifier(meme_dechet == 0, "E11 mode auto : les deux robots ne visent jamais le meme dechet");
    verifier(robot2_a_charge, "E12 mode auto : le robot 2 ramasse aussi des dechets");
    verifier(pannes == 0, "E13 mode auto, 10 parties avec les 4 engins : aucune panne");
}

static void test_evenements(void)
{
    t_simulation sim;
    t_engin *drone = &sim.engins[DRONE];

    printf("Evenements pour les sons\n");
    init_test(&sim);
    ajouter_dechet(&sim, 5, 10, PLASTIQUE);
    placer(drone, 4, 9);
    detecter_dechets(&sim, drone);
    appliquer_commande(&sim, CHANGER_ENGIN);
    verifier(sim.evenements[EVT_DETECTION] && sim.evenements[EVT_CHANGER_ENGIN],
             "E1  le moteur note ce qui vient de se passer");
    effacer_evenements(&sim);
    verifier(!sim.evenements[EVT_DETECTION] && !sim.evenements[EVT_CHANGER_ENGIN],
             "E2  une fois lus par l'IHM, les evenements sont effaces");
    definir_destination(&sim, 1, 7);   /* foret */
    verifier(sim.evenements[EVT_REFUS], "E3  trajet refuse : evenement REFUS");
}

static void test_deplacements(void)
{
    t_simulation sim;
    t_engin *drone = &sim.engins[DRONE], *robot = &sim.engins[ROBOT];
    int i;

    printf("Deplacements manuels\n");
    init_test(&sim);

    placer(drone, 0, 5);
    for (i = 0; i < 5; i++) {
        deplacer_engin(&sim, drone, HAUT);
    }
    verifier(position_vaut(drone->pos, 0, 5), "T2  le drone ne sort pas par le bord haut");

    placer(drone, 0, 7);   /* (1, 7) : foret */
    verifier(deplacer_engin(&sim, drone, BAS) == 0 && drone->pos.lig == 0, "T3  pas de traversee de foret");
    placer(drone, 0, 21);  /* (1, 21) : falaise */
    verifier(deplacer_engin(&sim, drone, BAS) == 0, "T3b pas de traversee de falaise");
    placer(drone, 8, 14);  /* (8, 15) : eau */
    verifier(deplacer_engin(&sim, drone, DROITE) == 0, "T3c pas de traversee de plan d'eau");
    placer(drone, 9, 11);  /* (9, 12) : maison */
    verifier(deplacer_engin(&sim, drone, DROITE) == 0, "T3d un engin n'entre pas dans la maison");
    placer(robot, 4, 0);
    verifier(deplacer_engin(&sim, robot, DROITE) == 1 && robot->pos.col == 1, "T3e deplacement valide");

    init_test(&sim);
    placer(drone, 4, 4);
    appliquer_commande(&sim, DROITE);
    verifier(position_vaut(drone->pos, 4, 5) && drone->batterie == BATTERIE_MAX - CONSO_DRONE,
             "T4  fleche : une case, le drone use 2 %");
}

static void test_clic(void)
{
    t_simulation sim;
    t_engin *drone = &sim.engins[DRONE], *robot = &sim.engins[ROBOT];

    printf("Deplacement au clic\n");
    init_test(&sim);
    verifier(definir_destination(&sim, 1, 7) == 0, "C1  clic sur une foret : refuse");
    verifier(definir_destination(&sim, 9, 12) == 0, "C1b clic sur la maison : refuse");
    verifier(definir_destination(&sim, 0, 10) == 1 && drone->a_destination, "C2  clic valide : trajet lance");

    attendre_ticks(&sim, 1);
    verifier(!position_vaut(drone->pos, 1, 1), "C3  l'engin avance tout seul");
    attendre_ticks(&sim, 60);
    verifier(position_vaut(drone->pos, 0, 10) && !drone->a_destination, "C4  l'engin arrive a destination");
    verifier(drone->batterie == BATTERIE_MAX - 10 * CONSO_DRONE, "C4b plus court chemin : 10 cases, 20 %");

    init_test(&sim);
    placer(drone, 0, 5);
    definir_destination(&sim, 4, 8);   /* il faut contourner la foret */
    attendre_ticks(&sim, 100);
    verifier(position_vaut(drone->pos, 4, 8), "C5  le trajet contourne les obstacles");

    init_test(&sim);
    definir_destination(&sim, 0, 30);
    attendre_ticks(&sim, 4);
    appliquer_commande(&sim, BAS);
    verifier(!drone->a_destination, "C6  une fleche annule le trajet automatique");

    init_test(&sim);
    ajouter_dechet(&sim, 0, 6, VERRE);
    sim.dechets[0].detecte = 1;
    appliquer_commande(&sim, CHANGER_ENGIN);
    definir_destination(&sim, 0, 9);
    attendre_ticks(&sim, 60);
    verifier(robot->charge[VERRE] == 1, "C7  le robot ramasse un dechet sur son trajet");
}

static void test_detection(void)
{
    t_simulation sim;
    t_engin *drone = &sim.engins[DRONE];

    printf("Detection (F6)\n");

    init_test(&sim);
    ajouter_dechet(&sim, 5, 10, PLASTIQUE);
    placer(drone, 4, 9);
    verifier(detecter_dechets(&sim, drone) == 1 && dechet_visible_en(&sim, 5, 10), "D1  dechet detecte en diagonale");

    init_test(&sim);
    ajouter_dechet(&sim, 5, 10, PLASTIQUE);
    placer(drone, 3, 10);
    verifier(detecter_dechets(&sim, drone) == 0 && !dechet_visible_en(&sim, 5, 10), "D2  dechet a 2 cases : pas detecte");

    init_test(&sim);
    ajouter_dechet(&sim, 0, 0, METAL);
    placer(drone, 0, 1);
    verifier(detecter_dechets(&sim, drone) == 1 && sim.stats.nb_detectes[METAL] == 1,
             "D3  dechet dans un coin detecte et compte dans son type");
    verifier(detecter_dechets(&sim, drone) == 0, "D3b un dechet n'est compte qu'une fois");
}

static void test_tri(void)
{
    t_simulation sim;
    t_engin *robot = &sim.engins[ROBOT];

    printf("Ramassage et tri (E2)\n");

    init_test(&sim);
    ajouter_dechet(&sim, 4, 10, VERRE);
    sim.dechets[0].detecte = 1;
    placer(robot, 4, 10);
    verifier(ramasser_dechet(&sim, robot) == 1 && robot->charge[VERRE] == 1, "R1  le robot ramasse un dechet detecte");

    init_test(&sim);
    ajouter_dechet(&sim, 4, 10, VERRE);
    placer(robot, 4, 10);
    verifier(ramasser_dechet(&sim, robot) == 0, "R2  dechet non detecte : rien ne se passe");

    init_test(&sim);
    ajouter_dechet(&sim, 4, 10, METAL);
    sim.dechets[0].detecte = 1;
    robot->charge[PLASTIQUE] = 2;
    robot->charge[VERRE] = 1;
    placer(robot, 4, 10);
    verifier(ramasser_dechet(&sim, robot) == 0 && indice_dechet_en(&sim, 4, 10) != -1,
             "R3  robot plein (3 dechets, tous types) : il ne prend plus rien");

    init_test(&sim);
    robot->charge[PLASTIQUE] = 1;
    robot->charge[VERRE] = 2;
    placer(robot, 1, 1);   /* centre plastique */
    verifier(deposer_dechets(&sim, robot) == 1 && robot->charge[PLASTIQUE] == 0 && robot->charge[VERRE] == 2,
             "R4  un centre plastique ne prend que le plastique");
    placer(robot, 7, 38);  /* centre verre */
    verifier(deposer_dechets(&sim, robot) == 2 && charge_totale(robot) == 0 && sim.stats.nb_collectes[VERRE] == 2,
             "R4b le verre est trie au centre verre");
    robot->charge[PLASTIQUE] = 1;
    placer(robot, 11, 28); /* centre metal */
    verifier(deposer_dechets(&sim, robot) == 0 && robot->charge[PLASTIQUE] == 1,
             "R4c rien a deposer dans un centre d'un autre type");
}

static void test_apparition(void)
{
    t_simulation sim;
    int lig, col, ajoutes = 0;

    printf("Apparition des dechets (F5)\n");
    init_test(&sim);

    verifier(ajouter_dechet(&sim, 1, 7, PLASTIQUE) == 0, "A1  pas de dechet dans une foret");
    verifier(ajouter_dechet(&sim, 2, 3, PLASTIQUE) == 0 && ajouter_dechet(&sim, 9, 12, PLASTIQUE) == 0
             && ajouter_dechet(&sim, 7, 38, VERRE) == 0, "A1b ni sur une station, ni sur la maison, ni sur un centre");
    verifier(ajouter_dechet(&sim, -1, 3, METAL) == 0 && ajouter_dechet(&sim, 3, NB_COLONNES, METAL) == 0,
             "A1c pas de dechet hors grille");

    for (lig = 0; lig < NB_LIGNES; lig++) {
        for (col = 0; col < NB_COLONNES; col++) {
            ajoutes += ajouter_dechet(&sim, lig, col, PLASTIQUE);
        }
    }
    verifier(ajoutes == MAX_DECHETS, "A2  jamais plus de MAX_DECHETS dechets");
    sim.dechets[0].actif = 0;
    verifier(ajouter_dechet(&sim, 14, 29, VERRE) == 1 && sim.nb_dechets == MAX_DECHETS,
             "A3  la place d'un dechet ramasse est reutilisee");

    init_test(&sim);
    attendre_ticks(&sim, 3000);   /* 5 minutes */
    verifier(sim.stats.nb_apparus >= 5, "A4  des dechets apparaissent avec le temps");
}

static void test_equilibre_dechets(void)
{
    t_simulation sim;
    int t, au_sol, maxi = 0, apres_une_minute = 0, k, debut = 0, fin = 0, graine;

    printf("Apparition reguliere des dechets\n");
    init_simulation(&sim);
    verifier(nb_dechets_au_sol(&sim) == NB_DECHETS_DEPART, "Q1  au depart, quelques dechets sont deja caches");
    verifier(delai_apparition(0) == DELAI_APPARITION && delai_apparition(5) > delai_apparition(0),
             "Q2  plus il y a de dechets au sol, plus le suivant se fait attendre");

    for (t = 0; t < 10 * 60 * TICKS_PAR_SECONDE; t++) {   /* 10 minutes sans rien ramasser */
        avancer_temps(&sim);
        au_sol = nb_dechets_au_sol(&sim);
        if (au_sol > maxi) {
            maxi = au_sol;
        }
        if (t == 60 * TICKS_PAR_SECONDE) {
            apres_une_minute = au_sol;
        }
    }
    verifier(apres_une_minute > NB_DECHETS_DEPART, "Q3  au bout d'une minute, de nouveaux dechets sont apparus");
    verifier(maxi <= MAX_DECHETS_AU_SOL, "Q4  jamais plus de MAX_DECHETS_AU_SOL dechets au sol");

    /* En mode auto (on ramasse), le rythme est le meme au debut et a la fin de la partie */
    for (graine = 1; graine <= 10; graine++) {
        srand((unsigned int) graine);
        init_simulation(&sim);
        appliquer_commande(&sim, MODE_AUTO);
        for (t = 0; t < 10 * 60 * TICKS_PAR_SECONDE; t++) {
            k = sim.stats.nb_apparus;
            avancer_temps(&sim);
            if (sim.stats.nb_apparus > k && t < 3 * 60 * TICKS_PAR_SECONDE) {
                debut++;   /* apparus pendant les 3 premieres minutes */
            }
            if (sim.stats.nb_apparus > k && t >= 7 * 60 * TICKS_PAR_SECONDE) {
                fin++;     /* apparus pendant les 3 dernieres minutes */
            }
        }
    }
    verifier(debut * 10 >= fin * 7 && fin * 10 >= debut * 7,
             "Q5  meme rythme d'apparition au debut et a la fin (a 30 % pres)");
}

static void test_trajets(void)
{
    t_simulation sim;
    t_engin *drone = &sim.engins[DRONE], *robot = &sim.engins[ROBOT];
    int t, passe_station = 0;

    printf("Trajets automatiques\n");
    init_test(&sim);
    placer(drone, 2, 2);
    verifier(definir_destination(&sim, 2, 4) == 1, "C1  trajet de part et d'autre d'une station");
    for (t = 0; t < 100 && drone->a_destination; t++) {
        avancer_temps(&sim);
        if (position_vaut(drone->pos, 2, 3)) {
            passe_station = 1;
        }
    }
    verifier(!passe_station && position_vaut(drone->pos, 2, 4) && drone->etat == OPERATIONNEL,
             "C2  le trajet contourne la station (pas de recharge en chemin)");

    init_test(&sim);
    placer(drone, 2, 2);
    verifier(definir_destination(&sim, 2, 3) == 1, "C3  on peut toujours aller SUR une station");

    init_test(&sim);
    sim.engin_actif = ROBOT;
    placer(robot, 1, 0);
    robot->charge[PLASTIQUE] = 1;   /* il le viderait s'il passait sur le centre plastique (1, 1) */
    verifier(definir_destination(&sim, 1, 2) == 1, "C4  trajet de part et d'autre d'un centre de tri");
    for (t = 0; t < 100 && robot->a_destination; t++) {
        avancer_temps(&sim);
    }
    verifier(robot->charge[PLASTIQUE] == 1 && position_vaut(robot->pos, 1, 2),
             "C5  le trajet contourne le centre de tri");

    init_test(&sim);
    placer(drone, 4, 4);
    drone->batterie = 10;   /* 5 cases de vol */
    verifier(definir_destination(&sim, 4, 30) == 0 && !drone->a_destination,
             "C6  batterie insuffisante : le clic ne lance pas le trajet");
    verifier(definir_destination(&sim, 4, 8) == 1, "C7  trajet court possible avec la meme batterie");
    drone->a_destination = 0;
    verifier(definir_destination(&sim, 4, 9) == 0, "C8  arriver a 0 % hors station est refuse");
}

static void test_pollution(void)
{
    t_simulation sim;
    int t, i, maxi = 0;

    printf("Pollution de la reserve\n");
    init_test(&sim);
    verifier(sim.pollution == 0 && pollution_pourcent(&sim) == 0, "N1  au debut, la reserve n'est pas polluee");
    ajouter_dechet(&sim, 4, 10, PLASTIQUE);
    attendre_ticks(&sim, DELAI_POLLUTION - 1);
    verifier(nb_dechets_qui_polluent(&sim) == 0, "N2  un dechet recent ne pollue pas encore");
    for (t = 0; t < 2 * DELAI_POLLUTION; t++) {
        avancer_temps(&sim);
        if (sim.pollution > maxi) maxi = sim.pollution;
    }
    verifier(nb_dechets_qui_polluent(&sim) >= 1 && sim.pollution > 0,
             "N3  un dechet laisse longtemps au sol fait monter la pollution");
    verifier(sim.pollution_max == maxi, "N4  la pollution la plus haute est retenue pour le bilan");

    sim.pollution = 500;
    for (i = 0; i < sim.nb_dechets; i++) {
        sim.dechets[i].actif = 0;   /* tout est ramasse */
    }
    attendre_ticks(&sim, 10 * TICKS_DESCENTE);
    verifier(sim.pollution < 500, "N5  quand on ramasse, la pollution redescend");

    sim.pollution = POLLUTION_MAX - 1;
    for (i = 0; i < 8; i++) {
        ajouter_dechet(&sim, 20 + i % 3, 5 + i * 3, VERRE);
    }
    for (i = 0; i < sim.nb_dechets; i++) {
        sim.dechets[i].age = DELAI_POLLUTION;
    }
    attendre_ticks(&sim, 100);
    verifier(sim.pollution <= POLLUTION_MAX && pollution_pourcent(&sim) <= 100, "N6  jamais plus de 100 %");

    /* alerte rouge : à 100 %, la partie continue, la sirène sonne et le bilan compte le temps */
    for (i = 0; i < 6; i++) {   /* assez de déchets qui polluent pour viser 100 % */
        ajouter_dechet(&sim, 24, 5 + i * 3, METAL);
    }
    for (i = 0; i < sim.nb_dechets; i++) {
        sim.dechets[i].age = DELAI_POLLUTION;
    }
    sim.pollution = POLLUTION_MAX - 1;
    attendre_ticks(&sim, TICKS_MONTEE + 1);
    verifier(pollution_pourcent(&sim) == 100 && sim.en_cours, "N7  a 100 %, la partie continue");
    verifier(sim.evenements[EVT_ALERTE_ROUGE] && sim.stats.nb_ticks_alerte_rouge > 0,
             "N8  a 100 %, l'alerte rouge sonne et son temps est compte");
    effacer_evenements(&sim);
    attendre_ticks(&sim, 5 * TICKS_PAR_SECONDE);
    verifier(sim.evenements[EVT_ALERTE_ROUGE], "N9  la sirene sonne de nouveau 5 s plus tard");
}

static void test_pollution_definitive(void)
{
    t_simulation sim;
    int t, mini;

    printf("Pollution definitive (dechet oublie trop longtemps)\n");
    init_test(&sim);
    ajouter_dechet(&sim, 4, 10, PLASTIQUE);
    sim.prochaine_apparition = 100000;   /* pas d'autre dechet pendant ce test */
    attendre_ticks(&sim, DELAI_POLLUTION_DEFINITIVE - 1);
    verifier(sim.pollution_definitive == 0, "W1  avant 2 minutes, aucun degat definitif");
    attendre_ticks(&sim, 2);
    verifier(sim.pollution_definitive == POLLUTION_DEFINITIVE_PAR_DECHET && sim.stats.nb_pollutions_definitives == 1
             && sim.evenements[EVT_POLLUTION_DEFINITIVE], "W2  au bout de 2 minutes : +5 % definitifs, et l'IHM est prevenue");
    attendre_ticks(&sim, 600);
    verifier(sim.pollution_definitive == POLLUTION_DEFINITIVE_PAR_DECHET,
             "W3  un meme dechet ne compte qu'une fois");

    sim.dechets[0].actif = 0;   /* on ramasse enfin le dechet */
    mini = sim.pollution;
    for (t = 0; t < 5 * 60 * TICKS_PAR_SECONDE; t++) {
        avancer_temps(&sim);
        if (sim.pollution < mini) {
            mini = sim.pollution;
        }
    }
    verifier(mini >= POLLUTION_DEFINITIVE_PAR_DECHET && sim.pollution == POLLUTION_DEFINITIVE_PAR_DECHET,
             "W4  apres le ramassage, la pollution redescend mais jamais sous la part definitive");
    verifier(pollution_definitive_pourcent(&sim) == 5, "W5  part definitive : 5 %");
}

/* Régression : un robot ne reste pas bloqué si son déchet préféré est trop loin pour sa batterie.
 * Réserve fixe : le robot est sur la station (2, 3). Un vieux déchet en (2, 18) a le meilleur score,
 * mais il est à 19 cases de toute station : pas faisable en étant prudent. Un déchet récent en (4, 5)
 * est faisable : le robot doit y aller, au lieu de rester sur place. */
static void test_robot_objectif_faisable(void)
{
    t_simulation sim;
    t_engin *robot = &sim.engins[ROBOT];

    printf("\nMode auto : objectif faisable\n");
    init_test(&sim);
    sim.prochaine_apparition = 100000;
    placer(robot, 2, 3);
    ajouter_dechet(&sim, 2, 18, PLASTIQUE);
    ajouter_dechet(&sim, 4, 5, VERRE);
    sim.dechets[0].detecte = 1;
    sim.dechets[0].age = DELAI_POLLUTION_DEFINITIVE;   /* vieux : il passe devant l'autre */
    sim.dechets[1].detecte = 1;
    sim.mode_auto = 1;
    avancer_temps(&sim);
    verifier(robot->a_destination && position_vaut(robot->destination, 4, 5),
             "M9  dechet prefere trop loin : le robot part vers un autre dechet faisable");
}

static void test_mode_auto(void)
{
    t_simulation sim;
    t_engin *robot = &sim.engins[ROBOT];
    int t, tries = 0, k, graine, pannes = 0, pannes_aleatoires = 0, depose = 0;

    printf("Mode automatique\n");
    init_simulation(&sim);
    appliquer_commande(&sim, MODE_AUTO);
    verifier(sim.mode_auto == 1 && sim.evenements[EVT_AUTO_OUI],
             "U1  la commande MODE_AUTO active le pilote automatique");
    for (t = 0; t < 5 * 60 * TICKS_PAR_SECONDE; t++) {   /* 5 minutes sans toucher a rien */
        avancer_temps(&sim);
    }
    for (k = 0; k < NB_TYPES_DECHETS; k++) {
        tries += sim.stats.nb_collectes[k];
    }
    verifier(tries > 0, "U2  en 5 minutes, des dechets sont detectes puis tries tout seuls");
    appliquer_commande(&sim, MODE_AUTO);
    verifier(sim.mode_auto == 0, "U3  la meme commande rend la main au joueur");

    /* Le bug d'avant : robot avec 2 verres loin des centres verre -> il partait et tombait en panne */
    init_test(&sim);
    sim.prochaine_apparition = 100000;
    placer(robot, 3, 3);
    robot->charge[VERRE] = 2;
    appliquer_commande(&sim, MODE_AUTO);
    for (t = 0; t < 3 * 60 * TICKS_PAR_SECONDE && !depose; t++) {
        avancer_temps(&sim);
        depose = sim.stats.nb_collectes[VERRE] == 2;
    }
    verifier(depose && sim.stats.nb_pannes == 0,
             "U4  centre trop loin pour la batterie : le robot passe par une station, sans panne");

    for (graine = 1; graine <= 20; graine++) {   /* 20 parties de 10 minutes */
        srand((unsigned int) graine);
        init_simulation(&sim);
        appliquer_commande(&sim, MODE_AUTO);
        attendre_ticks(&sim, 10 * 60 * TICKS_PAR_SECONDE);
        pannes += sim.stats.nb_pannes;

        init_simulation_aleatoire(&sim);
        appliquer_commande(&sim, MODE_AUTO);
        attendre_ticks(&sim, 10 * 60 * TICKS_PAR_SECONDE);
        pannes_aleatoires += sim.stats.nb_pannes;
    }
    verifier(pannes == 0, "U5  20 parties de 10 min en mode auto : aucune panne");
    verifier(pannes_aleatoires == 0, "U6  idem sur 20 reserves aleatoires");
}

static void test_recharge(void)
{
    t_simulation sim;
    t_engin *drone = &sim.engins[DRONE], *robot = &sim.engins[ROBOT];

    printf("Batteries et recharge (E3) : 5 s si vide, moins si la batterie est plus haute\n");
    init_test(&sim);
    sim.engin_actif = ROBOT;
    placer(robot, 4, 4);
    robot->charge[METAL] = 3;
    appliquer_commande(&sim, DROITE);
    verifier(robot->batterie == BATTERIE_MAX - 4, "B1  le robot plein use 4 % par case");

    init_test(&sim);
    placer(drone, 2, 4);
    drone->batterie = 10;
    appliquer_commande(&sim, GAUCHE);   /* arrive sur la station (2, 3) */
    verifier(drone->etat == EN_RECHARGE && drone->batterie == 8, "B2  arrivee sur une station : recharge");
    appliquer_commande(&sim, DROITE);
    verifier(position_vaut(drone->pos, 2, 3), "B3  pendant la recharge, l'engin ne bouge pas");
    verifier(drone->duree_recharge == 46, "B2b a 8 % il manque 92 % : recharge de 4,6 s");
    attendre_ticks(&sim, drone->duree_recharge / 2);
    verifier(drone->batterie > 40 && drone->batterie < 70, "B4  la batterie remonte peu a peu");
    attendre_ticks(&sim, drone->duree_recharge - drone->duree_recharge / 2 - 1);
    verifier(drone->etat == EN_RECHARGE, "B5  la recharge n'est pas finie avant la fin du temps prevu");
    attendre_ticks(&sim, 1);
    verifier(drone->etat == OPERATIONNEL && drone->batterie == BATTERIE_MAX,
             "B5b au bout du temps prevu : 100 % et de nouveau pilotable");

    verifier(duree_recharge(0) == DUREE_RECHARGE, "B6  batterie vide : recharge de 5 secondes");
    verifier(duree_recharge(50) == DUREE_RECHARGE / 2, "B7  a 50 % : 2,5 secondes");
    verifier(duree_recharge(90) == DUREE_RECHARGE / 10, "B8  a 90 % : 0,5 seconde");
    verifier(duree_recharge(99) >= 1, "B9  presque pleine : au moins un tick");
}

static void test_technicien(void)
{
    t_simulation sim;
    t_engin *drone = &sim.engins[DRONE], *robot = &sim.engins[ROBOT];
    int t, vu_va_chercher = 0, vu_porte = 0, chemin_valide = 1, porte_ensemble = 1, deux_portes = 0;

    printf("Panne et technicien\n");
    init_test(&sim);
    placer(drone, 4, 4);
    drone->batterie = 2;
    appliquer_commande(&sim, DROITE);   /* (4, 5), batterie a 0 */
    verifier(drone->etat == EN_PANNE && position_vaut(drone->pos, 4, 5) && sim.stats.nb_pannes == 1,
             "P1  batterie vide : le drone s'arrete sur place (pas de teleportation)");
    verifier(definir_destination(&sim, 0, 0) == 0, "P1b un engin en panne ne se pilote plus");

    for (t = 0; t < 3000 && !(sim.technicien.etat == A_LA_MAISON && drone->etat == OPERATIONNEL); t++) {
        avancer_temps(&sim);
        if (sim.technicien.etat == VA_CHERCHER) {
            vu_va_chercher = 1;
        }
        if (drone->etat == TRANSPORTE) {
            vu_porte = 1;
            if (!position_vaut(drone->pos, sim.technicien.pos.lig, sim.technicien.pos.col)) {
                porte_ensemble = 0;
            }
        }
        if (!case_praticable_a_pied(&sim, sim.technicien.pos.lig, sim.technicien.pos.col)) {
            chemin_valide = 0;
        }
    }
    verifier(vu_va_chercher, "P2  le technicien sort de sa maison et va chercher le drone");
    verifier(vu_porte && porte_ensemble, "P3  il porte le drone (ils avancent ensemble)");
    verifier(chemin_valide, "P4  le technicien ne marche que sur des cases praticables");
    verifier(position_vaut(drone->pos, 2, 3), "P5  le drone est depose a la station la plus proche");
    verifier(drone->etat == OPERATIONNEL && drone->batterie == BATTERIE_MAX, "P6  puis il est recharge");
    verifier(sim.technicien.etat == A_LA_MAISON && position_vaut(sim.technicien.pos, 9, 12),
             "P7  le technicien est rentre chez lui");

    /* Deux pannes en meme temps : un seul technicien les traite l'une apres l'autre */
    init_test(&sim);
    placer(drone, 0, 20);
    placer(robot, 18, 10);
    robot->charge[VERRE] = 2;
    declencher_panne(&sim, drone);
    declencher_panne(&sim, robot);
    for (t = 0; t < 4000; t++) {
        avancer_temps(&sim);
        if (drone->etat == TRANSPORTE && robot->etat == TRANSPORTE) {
            deux_portes = 1;
        }
    }
    verifier(!deux_portes, "P8  un seul technicien : il ne porte qu'un engin a la fois");
    verifier(drone->etat == OPERATIONNEL && robot->etat == OPERATIONNEL
             && sim.technicien.etat == A_LA_MAISON, "P9  les deux engins sont sauves, le technicien est rentre");
    verifier(robot->charge[VERRE] == 2, "P10 le robot garde ses dechets pendant la panne");
}

static void test_commandes(void)
{
    t_simulation sim;

    printf("Commandes (F7, F12)\n");
    init_test(&sim);
    appliquer_commande(&sim, CHANGER_ENGIN);
    verifier(sim.engin_actif == ROBOT, "K1  Tab : on pilote le robot");
    appliquer_commande(&sim, AUCUNE);
    verifier(sim.engin_actif == ROBOT && sim.en_cours, "K2  aucune commande : rien ne change");
    appliquer_commande(&sim, QUITTER);
    verifier(sim.en_cours == 0, "K3  Echap : la simulation s'arrete");
    attendre_ticks(&sim, 10);
    verifier(sim.stats.nb_ticks == 0, "K4  plus rien n'avance apres l'arret");
}

int main(void)
{
    printf("===== Tests du moteur EcoBots =====\n\n");
    test_carte();
    test_reserve_aleatoire();
    test_deplacements();
    test_clic();
    test_detection();
    test_tri();
    test_apparition();
    test_equilibre_dechets();
    test_trajets();
    test_pollution();
    test_pollution_definitive();
    test_mode_auto();
    test_robot_objectif_faisable();
    test_recharge();
    test_technicien();
    test_commandes();
    test_fleches_batterie_faible();
    test_deux_equipes();
    test_evenements();
    printf("\n%d test(s) reussi(s), %d echec(s)\n", nb_reussis, nb_echecs);
    if (nb_echecs > 0) {
        return 1;
    }
    return 0;
}
