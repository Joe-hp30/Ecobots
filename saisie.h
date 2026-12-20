/*
 * saisie.h — Clavier (partie IHM de la version console)
 *
 * Traduit les touches en t_commande avec kbhit() et getch() (module affichage_console, annexe 1
 * du cours). Le moteur ne voit jamais les codes de touches.
 */

#ifndef SAISIE_H
#define SAISIE_H

#include "simulation.h"

/* Lecture NON bloquante : renvoie AUCUNE si aucune touche n'a été tapée */
t_commande lire_commande(void);

/* Lit un choix de menu entre min et max ; attend tant que la touche n'est pas un chiffre valable */
int lire_choix_menu(int min, int max);

/* Attend que l'utilisateur appuie sur une touche */
void attendre_touche(void);

#endif
