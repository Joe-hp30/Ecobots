/*
 * son.h — Petits effets sonores de la version graphique (raylib)
 *
 * Les sons sont fabriqués par le programme lui-même (petites notes synthétisées) : aucun fichier
 * audio à fournir. Ils sont déclenchés en comparant l'état de la simulation d'une image à l'autre
 * (nouveau déchet détecté, déchet ramassé, tri, recharge, panne, refus d'un trajet...).
 */

#ifndef SON_H
#define SON_H

#include "simulation.h"

void charger_sons(void);                      /* après InitWindow */
void liberer_sons(void);                      /* avant CloseWindow */
void jouer_sons(const t_simulation *sim);     /* à chaque image pendant le jeu */
void basculer_son(void);                      /* touche M : couper / remettre le son */
int son_actif(void);

#endif
