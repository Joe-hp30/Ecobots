/*
 * affichage.c — Tous les affichages de la version console (partie IHM)
 *
 * Utilise le module affichage_console du cours : clrscr() efface l'écran, gotoxy() place le curseur,
 * set_color() choisit la couleur du texte et du fond.
 *
 * Pendant la simulation, l'écran est redessiné 10 fois par seconde : on replace le curseur
 * en haut à gauche avec gotoxy(0, 0) et on réécrit par-dessus (sans tout effacer), pour éviter
 * le clignotement. Chaque ligne a toujours la même largeur, pour recouvrir l'image précédente.
 */

#include <stdio.h>
#include "affichage_console.h"
#include "affichage.h"

#define LARGEUR_PANNEAU 56   /* largeur des lignes du panneau d'infos, à droite de la grille */

/* Un symbole = une lettre, une couleur de texte et une couleur de fond */
typedef struct {
    char lettre;
    int texte;
    int fond;
} t_symbole;

static const t_symbole S_LIBRE = {'.', DARKGRAY, BLACK};
static const t_symbole S_FORET = {'#', GREEN, BLACK};
static const t_symbole S_FALAISE = {'^', LIGHTGRAY, BLACK};
static const t_symbole S_EAU = {'~', LIGHTBLUE, BLACK};
static const t_symbole S_STATION = {'+', LIGHTGREEN, BLACK};
static const t_symbole S_MAISON = {'H', WHITE, DARKGRAY};
static const t_symbole S_DESTINATION = {'x', LIGHTCYAN, BLACK};
static const t_symbole S_DECHET[NB_TYPES_DECHETS] = {{'p', YELLOW, BLACK}, {'v', LIGHTCYAN, BLACK},
                                                     {'m', LIGHTMAGENTA, BLACK}};
static const t_symbole S_CENTRE[NB_TYPES_DECHETS] = {{'P', BLACK, YELLOW}, {'V', BLACK, CYAN},
                                                     {'M', BLACK, MAGENTA}};
static const char LETTRE_ENGIN[NB_ENGINS] = {'D', 'R', 'd', 'r'};   /* majuscule : n° 1, minuscule : n° 2 */

/* Écrit un symbole en couleur suivi d'une espace (une case = 2 colonnes), puis remet les couleurs normales */
static void symbole(t_symbole s)
{
    set_color(s.texte, s.fond);
    printf("%c", s.lettre);
    set_color(WHITE, BLACK);
    printf(" ");
}

/* Écrit un texte en couleur, puis remet la couleur normale */
static void texte_couleur(const char *texte, int couleur)
{
    text_color(couleur);
    printf("%s", texte);
    text_color(WHITE);
}

void affichage_initialiser(void)
{
    hide_cursor();
}

void afficher_menu(void)
{
    clrscr();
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
    clrscr();
    printf("REGLES\n\n");
    printf("- Des dechets de 3 types (plastique, verre, metal) apparaissent au hasard, invisibles.\n");
    printf("- Un drone detecte un dechet s'il passe sur sa case ou sur une des 8 cases voisines.\n");
    printf("- Un robot ramasse les dechets detectes en passant dessus (%d au maximum),\n", CAPACITE_ROBOT);
    printf("  puis les trie : chaque centre (P, V, M) n'accepte qu'un type de dechet.\n");
    printf("- Batteries : un drone use %d %% par case ; un robot %d %% a vide, + %d %% par dechet porte.\n",
           CONSO_DRONE, CONSO_ROBOT_VIDE, CONSO_ROBOT_PAR_DECHET);
    printf("  Sur une station (+), un engin remonte a 100 %% : %d secondes s'il est vide,\n"
           "  moins s'il lui reste de la batterie (a 50 %% : moitie moins).\n",
           DUREE_RECHARGE / TICKS_PAR_SECONDE);
    printf("- 2 drones (D, d) et 2 robots (R, r) : touches 1 a 4 (ou Tab). Mode auto (A) : ils se\n"
           "  pilotent seuls ; les drones se partagent la reserve, les robots visent des dechets differents.\n");
    printf("- Batterie vide = panne. Le technicien (@) sort de sa maison (H), va chercher l'engin,\n");
    printf("  le porte jusqu'a la station la plus proche, puis rentre chez lui.\n");
    printf("- Pollution : un dechet au sol depuis %d s pollue (10 %% chacun). S'il y reste %d minutes,\n",
           DELAI_POLLUTION / TICKS_PAR_SECONDE, DELAI_POLLUTION_DEFINITIVE / TICKS_PAR_SECONDE / 60);
    printf("  la reserve est abimee pour de bon : +%d %% de pollution qui ne redescendront jamais.\n"
           "  A 100 %%, c'est l'ALERTE ROUGE : la partie continue, mais l'alarme sonne.\n\n",
           POLLUTION_DEFINITIVE_PAR_DECHET * 100 / POLLUTION_MAX);
    printf("COMMANDES\n\n");
    printf("  Fleches ou Z Q S D : avancer d'une case\n");
    printf("  1 2 3 4            : piloter drone 1, drone 2, robot 1, robot 2\n");
    printf("  Tab                : passer a l'engin suivant\n");
    printf("  A                  : mode automatique (oui / non)\n");
    printf("  Echap              : terminer la simulation\n\n");
    printf("Agrandissez la fenetre a au moins 140 colonnes x 28 lignes.\n\n");
    printf("Appuyez sur une touche pour revenir au menu...");
    fflush(stdout);
}

void preparer_ecran_simulation(void)
{
    clrscr();
    fflush(stdout);
}

/* Symbole d'un engin : bleu pour un drone, blanc pour un robot ; vert en recharge, rouge en panne */
static t_symbole symbole_engin(const t_simulation *sim, int k)
{
    t_symbole s = {LETTRE_ENGIN[k], WHITE, BLUE};

    if (!est_un_drone(&sim->engins[k])) {
        s.texte = BLACK;
        s.fond = LIGHTGRAY;
    }
    if (sim->engins[k].etat == EN_RECHARGE) {
        s.texte = BLACK;
        s.fond = GREEN;
    } else if (sim->engins[k].etat != OPERATIONNEL) {
        s.texte = WHITE;
        s.fond = RED;
    }
    return s;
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
        t_symbole technicien = {'@', WHITE, BLACK};
        if (tech->etat == RAMENE) {
            technicien.fond = RED;   /* il porte un engin en panne */
        }
        symbole(technicien);
    } else if (meme_position(pilote->pos, ici)) {
        symbole(symbole_engin(sim, sim->engin_actif));   /* l'engin piloté passe devant les autres */
    } else if (engin_ici(sim, ici) != -1) {
        symbole(symbole_engin(sim, engin_ici(sim, ici)));
    } else if (pilote->a_destination && meme_position(pilote->destination, ici)) {
        symbole(S_DESTINATION);
    } else if (dechet_visible) {
        symbole(S_DECHET[sim->dechets[i].type]);
    } else if (est_centre(terrain)) {
        symbole(S_CENTRE[type_du_centre(terrain)]);
    } else {
        switch (terrain) {
            case FORET:   symbole(S_FORET); break;
            case FALAISE: symbole(S_FALAISE); break;
            case EAU:     symbole(S_EAU); break;
            case STATION: symbole(S_STATION); break;
            case MAISON:  symbole(S_MAISON); break;
            default:      symbole(S_LIBRE); break;
        }
    }
}

/* Jauge de batterie de 10 traits, rouge sous le seuil d'alerte */
static void afficher_jauge(int batterie)
{
    int i, pleins = (batterie + 9) / 10;

    printf("[");
    if (batterie <= SEUIL_BATTERIE_FAIBLE) {
        text_color(LIGHTRED);
    } else {
        text_color(LIGHTGREEN);
    }
    for (i = 0; i < 10; i++) {
        if (i < pleins) {
            printf("|");
        } else {
            printf(" ");
        }
    }
    text_color(WHITE);
    printf("] %3d %%", batterie);
}

static void afficher_etat_engin(const t_engin *engin)
{
    switch (engin->etat) {
        case OPERATIONNEL:
            afficher_jauge(engin->batterie);
            break;
        case EN_RECHARGE:
            afficher_jauge(engin->batterie);
            text_color(LIGHTGREEN);
            printf(" recharge %d s", (engin->temps_recharge + TICKS_PAR_SECONDE - 1) / TICKS_PAR_SECONDE);
            text_color(WHITE);
            break;
        case EN_PANNE:
            texte_couleur("EN PANNE", LIGHTRED);
            printf(" - attend le technicien");
            break;
        default:
            texte_couleur("EN PANNE", LIGHTRED);
            printf(" - porte par le technicien");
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

/* Contenu de la benne d'un robot : p1 v0 m2 (3/3) */
static void afficher_benne(const t_engin *robot)
{
    int t;

    for (t = 0; t < NB_TYPES_DECHETS; t++) {
        text_color(S_DECHET[t].texte);
        printf("%c", S_DECHET[t].lettre);
        text_color(WHITE);
        printf("%d ", robot->charge[t]);
    }
    printf("(%d/%d)", charge_totale(robot), CAPACITE_ROBOT);
}

/* Affiche la ligne numéro "ligne" du panneau d'infos, à droite de la grille */
static void afficher_ligne_panneau(const t_simulation *sim, int ligne)
{
    const t_engin *e = sim->engins;
    int t, secondes = sim->stats.nb_ticks / TICKS_PAR_SECONDE;

    switch (ligne) {
        case 0:
            printf("Temps %02d:%02d    Pilote : %s", secondes / 60, secondes % 60, nom_engin(&e[sim->engin_actif]));
            break;
        case 1:  printf("1 Drone 1 (D)  "); afficher_etat_engin(&e[DRONE]); break;
        case 2:  printf("2 Drone 2 (d)  "); afficher_etat_engin(&e[DRONE_2]); break;
        case 3:  printf("3 Robot 1 (R)  "); afficher_etat_engin(&e[ROBOT]); break;
        case 4:  printf("4 Robot 2 (r)  "); afficher_etat_engin(&e[ROBOT_2]); break;
        case 5:
            printf("Bennes : R ");
            afficher_benne(&e[ROBOT]);
            printf("   r ");
            afficher_benne(&e[ROBOT_2]);
            break;
        case 6:  printf("Technicien : "); afficher_etat_technicien(sim); break;
        case 8:  printf("             detectes  tries  au sol"); break;
        case 9:
        case 10:
        case 11:   /* une ligne par type de déchet */
            t = ligne - 9;
            symbole(S_DECHET[t]);
            printf("%-9s  %8d  %5d  %6d", nom_type_dechet((t_type_dechet) t), sim->stats.nb_detectes[t],
                   sim->stats.nb_collectes[t], nb_dechets_en_attente_type(sim, (t_type_dechet) t));
            break;
        case 12: printf("Pannes : %d   Recharges : %d", sim->stats.nb_pannes, sim->stats.nb_recharges); break;
        case 13:
            if (pollution_pourcent(sim) == 100) {   /* alerte rouge : clignote (1 s sur 2) */
                if (sim->stats.nb_ticks / TICKS_PAR_SECONDE % 2 == 0) {
                    set_color(WHITE, RED);
                } else {
                    text_color(LIGHTRED);
                }
                printf("ALERTE ROUGE");
                set_color(WHITE, BLACK);
                printf(" 100 %%");   /* plus court, pour tenir dans le panneau */
            } else {
                printf("Pollution : %3d %%", pollution_pourcent(sim));
            }
            if (sim->pollution_definitive > 0) {
                printf(" (dont ");
                text_color(LIGHTRED);
                printf("%d %% definitifs", pollution_definitive_pourcent(sim));
                text_color(WHITE);
                printf(")");
            }
            if (sim->mode_auto) {
                printf("   (mode auto)");
            }
            break;
        case 15: printf("Fleches/ZQSD : avancer d'une case"); break;
        case 16: printf("1 a 4 ou Tab : choisir l'engin   Echap : quitter"); break;
        case 17: printf("A : mode automatique (oui / non)"); break;
        case 18:
            for (t = 0; t < NB_TYPES_DECHETS; t++) {
                symbole(S_CENTRE[t]);
            }
            printf("centres de tri   ");
            symbole(S_STATION);
            printf("station");
            break;
        case 19:
            symbole(S_MAISON);
            printf("maison   ");
            symbole(S_FORET);
            printf("foret   ");
            symbole(S_FALAISE);
            printf("falaise   ");
            symbole(S_EAU);
            printf("eau");
            break;
        default:
            break;
    }
}

/* Efface une zone de "largeur" caractères en (x, y) en y écrivant des espaces */
static void effacer_zone(int x, int y, int largeur)
{
    int i;

    gotoxy(x, y);
    for (i = 0; i < largeur; i++) {
        printf(" ");
    }
}

void afficher_simulation(const t_simulation *sim)
{
    int lig, col, x_panneau = 2 * NB_COLONNES + 2;   /* une case = 2 colonnes, puis 2 espaces */

    for (lig = 0; lig < NB_LIGNES; lig++) {
        gotoxy(0, lig);
        for (col = 0; col < NB_COLONNES; col++) {
            afficher_case(sim, lig, col);
        }
        effacer_zone(x_panneau, lig, LARGEUR_PANNEAU);   /* on efface l'ancienne ligne du panneau... */
        gotoxy(x_panneau, lig);
        afficher_ligne_panneau(sim, lig);                /* ...et on écrit la nouvelle */
    }
    effacer_zone(0, NB_LIGNES + 1, TAILLE_MESSAGE + 2);
    gotoxy(0, NB_LIGNES + 1);
    printf("> %s", sim->message);
    fflush(stdout);
}

void afficher_bilan(const t_simulation *sim)
{
    int t, secondes = sim->stats.nb_ticks / TICKS_PAR_SECONDE;

    clrscr();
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
    printf("  Dechets dans les robots  : %d\n", charge_totale(&sim->engins[ROBOT]) + charge_totale(&sim->engins[ROBOT_2]));
    printf("  Pollution finale / max   : %d %% / %d %%\n", pollution_pourcent(sim),
           sim->pollution_max * 100 / POLLUTION_MAX);
    printf("  Dechets oublies (2 min)  : %d, soit %d %% de pollution definitive\n\n",
           sim->stats.nb_pollutions_definitives, pollution_definitive_pourcent(sim));
    if (sim->stats.nb_ticks_alerte_rouge > 0) {
        text_color(LIGHTRED);
        printf("  Alerte rouge (100 %%)     : pendant %d s\n\n", sim->stats.nb_ticks_alerte_rouge / TICKS_PAR_SECONDE);
        text_color(WHITE);
    }
    printf("Appuyez sur une touche pour revenir au menu...");
    fflush(stdout);
}

void afficher_au_revoir(void)
{
    clrscr();
    show_cursor();
    printf("Merci d'avoir protege la reserve. A bientot !\n");
    fflush(stdout);
}
