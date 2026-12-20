/*
 * saisie.c — Clavier (partie IHM de la version console)
 *
 * Programmation évènementielle (annexe 1 du cours) : kbhit() dit si une touche attend, sans
 * bloquer ; getch() la lit. Pour une flèche, getch() renvoie d'abord 0 ou 224, puis son code.
 */

#include "affichage_console.h"
#include "saisie.h"

/* Codes des touches */
#define TOUCHE_TAB      9
#define TOUCHE_ECHAP   27
#define FLECHE_HAUT    72   /* codes des flèches, après le 0 ou 224 */
#define FLECHE_BAS     80
#define FLECHE_GAUCHE  75
#define FLECHE_DROITE  77

t_commande lire_commande(void)
{
    int touche;

    if (!kbhit()) {
        return AUCUNE;   /* aucune touche : le programme continue sans attendre */
    }
    touche = getch();
    if (touche == 0 || touche == 224) {   /* touche spéciale : son code arrive au getch() suivant */
        switch (getch()) {
            case FLECHE_HAUT:   return HAUT;
            case FLECHE_BAS:    return BAS;
            case FLECHE_GAUCHE: return GAUCHE;
            case FLECHE_DROITE: return DROITE;
            default:            return AUCUNE;
        }
    }
    switch (touche) {
        case 'z': case 'Z': return HAUT;
        case 's': case 'S': return BAS;
        case 'q': case 'Q': return GAUCHE;
        case 'd': case 'D': return DROITE;
        case 'a': case 'A': return MODE_AUTO;
        case TOUCHE_TAB:    return CHANGER_ENGIN;
        /* 1 2 3 4 : sur un clavier AZERTY sans Maj, ces touches donnent & é " ' */
        case '1': case '&': return PILOTER_DRONE_1;
        case '2': case 130: return PILOTER_DRONE_2;   /* 130 : é sous Windows */
        case '3': case '"': return PILOTER_ROBOT_1;
        case '4': case '\'': return PILOTER_ROBOT_2;
        case 195:           /* é sur Mac : il arrive en deux codes, 195 puis 169 */
            if (getch() == 169) {
                return PILOTER_DRONE_2;
            }
            return AUCUNE;
        case TOUCHE_ECHAP:  return QUITTER;
        default:            return AUCUNE;   /* touche inutile */
    }
}

/* Lit un chiffre entre min et max. Toute autre touche est ignorée :
 * impossible de faire planter le menu avec une lettre. */
int lire_choix_menu(int min, int max)
{
    int touche;

    do {
        touche = getch();
    } while (touche < '0' + min || touche > '0' + max);
    return touche - '0';
}

void attendre_touche(void)
{
    getch();
}
