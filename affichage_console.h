/*
 * affichage_console.h — Module d'affichage console fourni en cours (Annexes 1 et 2)
 *
 * Mêmes fonctions que le module du cours : couleurs, curseur, et lecture du clavier sans bloquer
 * (kbhit / getch). Sous Windows, c'est le code du cours (windows.h et conio.h).
 * Sous macOS / Linux, les mêmes fonctions sont réécrites pour le Terminal, pour que toute
 * l'équipe puisse compiler : le reste du programme ne voit pas la différence.
 */

#ifndef AFFICHAGE_CONSOLE_H_INCLUDED
#define AFFICHAGE_CONSOLE_H_INCLUDED

/* 16 couleurs utilisables en mode console de base */
typedef enum {
    BLACK,
    BLUE,
    GREEN,
    CYAN,
    RED,
    MAGENTA,
    BROWN,
    LIGHTGRAY,
    DARKGRAY,
    LIGHTBLUE,
    LIGHTGREEN,
    LIGHTCYAN,
    LIGHTRED,
    LIGHTMAGENTA,
    YELLOW,
    WHITE
} COLORS;

/* effacer la console */
void clrscr(void);
/* déplacer le curseur à la position horizontale x, verticale y */
void gotoxy(int x, int y);
/* changer la couleur du texte */
void text_color(int color);
/* changer la couleur du texte et du fond */
void set_color(int colorT, int colorBg);
/* cacher / montrer le curseur */
void hide_cursor(void);
void show_cursor(void);
/* kbhit : savoir si une touche a été pressée (1 si oui, la touche se lit alors avec getch), 0 sinon.
 * getch : lire une touche immédiatement, sans attendre Entrée. Pour les flèches, getch renvoie
 * d'abord 0 ou 224, puis le code de la flèche au 2e appel (72 haut, 80 bas, 75 gauche, 77 droite).
 * Sous Windows, ce sont celles de conio.h ; sous macOS / Linux, celles de affichage_console.c. */
#ifdef _WIN32
#include <conio.h>
#else
int kbhit(void);
int getch(void);
#endif
/* mettre le programme en pause pendant "ms" millisecondes (ajouté pour le projet) */
void attendre_ms(int ms);

#endif
