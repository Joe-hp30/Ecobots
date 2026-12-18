/*
 * affichage.c — Tous les affichages du programme (partie IHM)
 *
 * Utilise les codes couleur ANSI, qui marchent dans le Terminal macOS, sous Linux
 * et dans la console Windows 10/11. Sous Windows, on pourra remplacer effacer_ecran()
 * et changer_couleur() par les fonctions du module affichage_console.h vu en cours,
 * sans rien changer d'autre dans le programme.
 *
 * Pendant la simulation, l'écran est redessiné 10 fois par seconde : on replace le curseur
 * en haut à gauche et on réécrit par-dessus (sans tout effacer), pour éviter le clignotement.
 */

#include <stdio.h>
#include "affichage.h"

#ifdef _WIN32
#include <windows.h>
#endif

#define LARGEUR_CASE 2   /* chaque case occupe 2 colonnes à l'écran */

/* Codes couleur ANSI */
#define DEFAUT          "\033[0m"
#define C_DRONE         "\033[1;97;44m"   /* blanc sur bleu    */
#define C_ROBOT         "\033[1;30;47m"   /* noir sur blanc    */
#define C_PANNE         "\033[1;97;41m"   /* blanc sur rouge   */
#define C_RECHARGE      "\033[1;30;42m"   /* noir sur vert     */
#define C_TECH          "\033[1;97m"      /* blanc gras        */
#define C_MAISON        "\033[1;97;100m"  /* blanc sur gris    */
#define C_FORET         "\033[32m"        /* vert              */
#define C_FALAISE       "\033[37m"        /* gris clair        */
#define C_EAU           "\033[34m"        /* bleu              */
#define C_STATION       "\033[1;92m"      /* vert vif          */
#define C_LIBRE         "\033[90m"        /* gris foncé        */
#define C_DESTINATION   "\033[1;96m"      /* cyan vif          */
#define C_ALERTE        "\033[1;31m"      /* rouge             */
#define FIN_LIGNE       "\033[K\n"        /* efface la fin de la ligne puis passe à la suivante */

/* Couleurs par type de déchet : lettre du déchet, puis centre de tri */
static const char *C_DECHET[NB_TYPES_DECHETS] = {"\033[1;93m", "\033[1;96m", "\033[1;95m"};
static const char *C_CENTRE[NB_TYPES_DECHETS] = {"\033[1;30;43m", "\033[1;30;46m", "\033[1;30;45m"};
static const char LETTRE_DECHET[NB_TYPES_DECHETS] = {'p', 'v', 'm'};
static const char LETTRE_CENTRE[NB_TYPES_DECHETS] = {'P', 'V', 'M'};

static void effacer_ecran(void)
{
    printf("\033[H\033[2J");
}

static void changer_couleur(const char *code)
{
    printf("%s", code);
}

/* Écrit un symbole en couleur suivi d'une espace (une case = 2 colonnes) */
static void symbole(const char *couleur, char c)
{
    printf("%s%c%s ", couleur, c, DEFAUT);
}

void affichage_initialiser(void)
{
    static char tampon[65536];

    /* Gros tampon : chaque image est envoyée d'un bloc, donc sans scintillement */
    setvbuf(stdout, tampon, _IOFBF, sizeof(tampon));
#ifdef _WIN32
    {
        HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        if (GetConsoleMode(console, &mode)) {
            SetConsoleMode(console, mode | 0x0004 /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */);
        }
    }
#endif
}

void afficher_menu(void)
{
    effacer_ecran();
    printf("=========================================\n");
    printf("   ECOBOTS - Protection d'une reserve\n");
    printf("=========================================\n\n");
    printf("  1. Nouvelle simulation (reserve tiree au hasard)\n");
    printf("  2. Nouvelle simulation (reserve fixe)\n");
    printf("  3. Regles et commandes\n");
    printf("  4. Quitter\n\n");
    printf("Votre choix : ");
    fflush(stdout);
}

void afficher_regles(void)
{
    effacer_ecran();
    printf("REGLES\n\n");
    printf("- Des dechets de 3 types (plastique, verre, metal) apparaissent au hasard, invisibles.\n");
    printf("- Le drone detecte un dechet s'il passe sur sa case ou sur une des 8 cases voisines.\n");
    printf("- Le robot ramasse les dechets detectes en passant dessus (%d au maximum),\n", CAPACITE_ROBOT);
    printf("  puis les trie : chaque centre (P, V, M) n'accepte qu'un type de dechet.\n");
    printf("- Batteries : le drone use %d %% par case ; le robot %d %% a vide, + %d %% par dechet porte.\n",
           CONSO_DRONE, CONSO_ROBOT_VIDE, CONSO_ROBOT_PAR_DECHET);
    printf("  Sur une station (+), un engin remonte a 100 %% : %d secondes s'il est vide,\n"
           "  moins s'il lui reste de la batterie (a 50 %% : moitie moins).\n",
           DUREE_RECHARGE / TICKS_PAR_SECONDE);
    printf("- 2 drones (D, d) et 2 robots (R, r) : Tab passe au suivant. Mode auto (A) : ils se\n"
           "  pilotent seuls ; les drones se partagent la reserve, les robots visent des dechets differents.\n");
    printf("- Batterie vide = panne. Le technicien (@) sort de sa maison (H), va chercher l'engin,\n");
    printf("  le porte jusqu'a la station la plus proche, puis rentre chez lui.\n");
    printf("- Pollution : un dechet au sol depuis %d s pollue (10 %% chacun). S'il y reste %d minutes,\n",
           DELAI_POLLUTION / TICKS_PAR_SECONDE, DELAI_POLLUTION_DEFINITIVE / TICKS_PAR_SECONDE / 60);
    printf("  la reserve est abimee pour de bon : +%d %% de pollution qui ne redescendront jamais.\n\n",
           POLLUTION_DEFINITIVE_PAR_DECHET * 100 / POLLUTION_MAX);
    printf("COMMANDES\n\n");
    printf("  Clic gauche        : envoyer l'engin pilote sur la case (plus court chemin)\n");
    printf("  Fleches ou Z Q S D : avancer d'une case\n");
    printf("  Tab                : passer du drone au robot\n");
    printf("  A                  : mode automatique (oui / non)\n");
    printf("  Echap              : terminer la simulation\n\n");
    printf("Agrandissez la fenetre a au moins 125 colonnes x 23 lignes.\n\n");
    printf("Appuyez sur une touche pour revenir au menu...");
    fflush(stdout);
}

void preparer_ecran_simulation(void)
{
    effacer_ecran();
    fflush(stdout);
}

int ecran_vers_case(int x, int y, t_position *p)
{
    p->lig = y;
    p->col = x / LARGEUR_CASE;
    return est_dans_grille(p->lig, p->col);
}

/* Couleur d'un engin selon son état : sa couleur normale, vert en recharge, rouge en panne */
static const char *couleur_engin(const t_engin *engin, const char *couleur_normale)
{
    if (engin->etat == OPERATIONNEL) {
        return couleur_normale;
    }
    if (engin->etat == EN_RECHARGE) {
        return C_RECHARGE;
    }
    return C_PANNE;
}

/* Lettre de chaque engin : majuscule pour le n° 1, minuscule pour le n° 2 */
static const char LETTRE_ENGIN[NB_ENGINS] = {'D', 'R', 'd', 'r'};

/* Couleur de base : bleu pour un drone, orange pour un robot */
static const char *couleur_si_drone(const t_engin *engin)
{
    if (est_un_drone(engin)) {
        return C_DRONE;
    }
    return C_ROBOT;
}

/* Indice du premier engin sur la case "ici", ou -1 s'il n'y en a pas */
static int engin_ici(const t_simulation *sim, t_position ici)
{
    int k;

    for (k = 0; k < NB_ENGINS; k++) {
        if (meme_position(sim->engins[k].pos, ici)) {
            return k;
        }
    }
    return -1;
}

/* Affiche une case en choisissant ce qu'il y a de plus important à montrer */
static void afficher_case(const t_simulation *sim, int lig, int col)
{
    const t_technicien *tech = &sim->technicien;
    const t_engin *e = sim->engins;   /* e[DRONE], e[ROBOT], e[DRONE_2], e[ROBOT_2] */
    const t_engin *pilote = &e[sim->engin_actif];
    t_position ici;
    t_case terrain = sim->grille[lig][col];
    int i = indice_dechet_en(sim, lig, col);   /* -1 s'il n'y a pas de déchet ici */
    int dechet_visible = (i != -1 && sim->dechets[i].detecte);

    ici.lig = lig;
    ici.col = col;
    if (tech->etat != A_LA_MAISON && meme_position(tech->pos, ici)) {
        if (tech->etat == RAMENE) {
            symbole(C_PANNE, '@');
        } else {
            symbole(C_TECH, '@');
        }
    } else if (meme_position(pilote->pos, ici)) {
        /* l'engin piloté passe devant les autres s'ils sont sur la même case */
        symbole(couleur_engin(pilote, couleur_si_drone(pilote)), LETTRE_ENGIN[sim->engin_actif]);
    } else if (engin_ici(sim, ici) != -1) {
        int k = engin_ici(sim, ici);
        symbole(couleur_engin(&e[k], couleur_si_drone(&e[k])), LETTRE_ENGIN[k]);
    } else if (pilote->a_destination && meme_position(pilote->destination, ici)) {
        symbole(C_DESTINATION, 'x');
    } else if (dechet_visible) {
        symbole(C_DECHET[sim->dechets[i].type], LETTRE_DECHET[sim->dechets[i].type]);
    } else if (est_centre(terrain)) {
        symbole(C_CENTRE[type_du_centre(terrain)], LETTRE_CENTRE[type_du_centre(terrain)]);
    } else {
        switch (terrain) {
            case FORET:   symbole(C_FORET, '#'); break;
            case FALAISE: symbole(C_FALAISE, '^'); break;
            case EAU:     symbole(C_EAU, '~'); break;
            case STATION: symbole(C_STATION, '+'); break;
            case MAISON:  symbole(C_MAISON, 'H'); break;
            default:      symbole(C_LIBRE, '.'); break;
        }
    }
}

/* Jauge de batterie de 10 traits, rouge sous le seuil d'alerte */
static void afficher_jauge(int batterie)
{
    int i, pleins = (batterie + 9) / 10;

    printf("[");
    if (batterie <= SEUIL_BATTERIE_FAIBLE) {
        changer_couleur(C_ALERTE);
    } else {
        changer_couleur(C_STATION);
    }
    for (i = 0; i < 10; i++) {
        printf("%c", i < pleins ? '|' : ' ');
    }
    printf("%s] %3d %%", DEFAUT, batterie);
}

static void afficher_etat_engin(const t_engin *engin)
{
    switch (engin->etat) {
        case OPERATIONNEL:
            afficher_jauge(engin->batterie);
            break;
        case EN_RECHARGE:
            afficher_jauge(engin->batterie);
            printf(" %srecharge %d s%s", C_STATION,
                   (engin->temps_recharge + TICKS_PAR_SECONDE - 1) / TICKS_PAR_SECONDE, DEFAUT);
            break;
        case EN_PANNE:
            printf("%sEN PANNE%s - attend le technicien", C_ALERTE, DEFAUT);
            break;
        default:
            printf("%sEN PANNE%s - porte par le technicien", C_ALERTE, DEFAUT);
            break;
    }
}

static void afficher_etat_technicien(const t_simulation *sim)
{
    const t_technicien *tech = &sim->technicien;
    const char *engin = nom_engin(&sim->engins[tech->cible]);

    switch (tech->etat) {
        case A_LA_MAISON:
            printf("a la maison");
            break;
        case VA_CHERCHER:
            printf("va chercher le %s", engin);
            break;
        case RAMENE:
            printf("porte le %s (%d cases)", engin, distance_trajet(sim, tech->pos, tech->station, 1));
            break;
        default:
            printf("rentre chez lui (%d cases)", distance_trajet(sim, tech->pos, tech->maison, 1));
            break;
    }
}

/* Ligne "type de déchet" du tableau de statistiques */
static void afficher_ligne_type(const t_simulation *sim, t_type_dechet t)
{
    printf("%s%c%s %-9s  %8d  %5d  %6d", C_DECHET[t], LETTRE_DECHET[t], DEFAUT, nom_type_dechet((t_type_dechet) t),
           sim->stats.nb_detectes[t], sim->stats.nb_collectes[t], nb_dechets_en_attente_type(sim, t));
}

/* Affiche la ligne numéro "ligne" du panneau d'infos, à droite de la grille */
static void afficher_ligne_panneau(const t_simulation *sim, int ligne)
{
    const t_engin *e = sim->engins;
    int secondes = sim->stats.nb_ticks / TICKS_PAR_SECONDE;

    printf("  ");
    switch (ligne) {
        case 0:
            printf("Temps %02d:%02d    Pilote : %s", secondes / 60, secondes % 60,
                   nom_engin(&e[sim->engin_actif]));
            break;
        case 1:  printf("Drone 1 (D)  "); afficher_etat_engin(&e[DRONE]); break;
        case 2:  printf("Drone 2 (d)  "); afficher_etat_engin(&e[DRONE_2]); break;
        case 3:  printf("Robot 1 (R)  "); afficher_etat_engin(&e[ROBOT]); break;
        case 4:  printf("Robot 2 (r)  "); afficher_etat_engin(&e[ROBOT_2]); break;
        case 5:
            printf("Bennes : R %sp%s%d %sv%s%d %sm%s%d (%d/%d)   r %sp%s%d %sv%s%d %sm%s%d (%d/%d)",
                   C_DECHET[PLASTIQUE], DEFAUT, e[ROBOT].charge[PLASTIQUE],
                   C_DECHET[VERRE], DEFAUT, e[ROBOT].charge[VERRE],
                   C_DECHET[METAL], DEFAUT, e[ROBOT].charge[METAL], charge_totale(&e[ROBOT]), CAPACITE_ROBOT,
                   C_DECHET[PLASTIQUE], DEFAUT, e[ROBOT_2].charge[PLASTIQUE],
                   C_DECHET[VERRE], DEFAUT, e[ROBOT_2].charge[VERRE],
                   C_DECHET[METAL], DEFAUT, e[ROBOT_2].charge[METAL], charge_totale(&e[ROBOT_2]), CAPACITE_ROBOT);
            break;
        case 6:  printf("Technicien : "); afficher_etat_technicien(sim); break;
        case 8:  printf("             detectes  tries  au sol"); break;
        case 9:  afficher_ligne_type(sim, PLASTIQUE); break;
        case 10: afficher_ligne_type(sim, VERRE); break;
        case 11: afficher_ligne_type(sim, METAL); break;
        case 12: printf("Pannes : %d   Recharges : %d", sim->stats.nb_pannes, sim->stats.nb_recharges); break;
        case 13:
            printf("Pollution : %3d %%", pollution_pourcent(sim));
            if (sim->pollution_definitive > 0) {
                printf(" (dont %s%d %% definitifs%s)", C_ALERTE, pollution_definitive_pourcent(sim), DEFAUT);
            }
            if (sim->mode_auto) {
                printf("   (mode auto)");
            }
            break;
        case 14: printf("Clic gauche : y envoyer l'engin"); break;
        case 15: printf("Fleches/ZQSD : avancer d'une case"); break;
        case 16: printf("Tab : changer d'engin   Echap : quitter"); break;
        case 17: printf("A : mode automatique (oui / non)"); break;
        case 18:
            printf("%sP%s %sV%s %sM%s centres de tri   %s+%s station",
                   C_CENTRE[PLASTIQUE], DEFAUT, C_CENTRE[VERRE], DEFAUT, C_CENTRE[METAL], DEFAUT,
                   C_STATION, DEFAUT);
            break;
        case 19:
            printf("%sH%s maison  %s@%s technicien  %s#%s foret %s^%s falaise %s~%s eau",
                   C_MAISON, DEFAUT, C_TECH, DEFAUT, C_FORET, DEFAUT, C_FALAISE, DEFAUT, C_EAU, DEFAUT);
            break;
        default:
            break;
    }
}

void afficher_simulation(const t_simulation *sim)
{
    int lig, col;

    printf("\033[H");   /* curseur en haut à gauche : on dessine par-dessus l'image précédente */
    for (lig = 0; lig < NB_LIGNES; lig++) {
        for (col = 0; col < NB_COLONNES; col++) {
            afficher_case(sim, lig, col);
        }
        afficher_ligne_panneau(sim, lig);
        printf(FIN_LIGNE);
    }
    printf(FIN_LIGNE);
    printf("> %s" FIN_LIGNE, sim->message);
    fflush(stdout);
}

void afficher_bilan(const t_simulation *sim)
{
    int t, secondes = sim->stats.nb_ticks / TICKS_PAR_SECONDE;

    effacer_ecran();
    printf("=========== BILAN DE LA SIMULATION ===========\n\n");
    printf("  Duree                    : %02d:%02d\n", secondes / 60, secondes % 60);
    printf("  Dechets apparus          : %d\n\n", sim->stats.nb_apparus);
    printf("               detectes   tries   restes au sol\n");
    for (t = 0; t < NB_TYPES_DECHETS; t++) {
        printf("  %-10s   %8d   %5d   %13d\n", nom_type_dechet((t_type_dechet) t), sim->stats.nb_detectes[t],
               sim->stats.nb_collectes[t], nb_dechets_en_attente_type(sim, (t_type_dechet) t));
    }
    printf("\n  Recharges                : %d\n", sim->stats.nb_recharges);
    printf("  Pannes de batterie       : %d\n", sim->stats.nb_pannes);
    printf("  Dechets dans le robot    : %d\n", charge_totale(&sim->engins[ROBOT]));
    printf("  Pollution finale / max   : %d %% / %d %%\n", pollution_pourcent(sim),
           sim->pollution_max * 100 / POLLUTION_MAX);
    printf("  Dechets oublies (2 min)  : %d, soit %d %% de pollution definitive\n\n",
           sim->stats.nb_pollutions_definitives, pollution_definitive_pourcent(sim));
    printf("Appuyez sur une touche pour revenir au menu...");
    fflush(stdout);
}

void afficher_au_revoir(void)
{
    effacer_ecran();
    printf("Merci d'avoir protege la reserve. A bientot !\n");
    fflush(stdout);
}
