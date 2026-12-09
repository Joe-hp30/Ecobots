/*
 * son.h — Effets sonores de la version graphique (raylib)
 *
 * Les sons sont fabriqués par le programme lui-même (petites notes synthétisées) : aucun fichier
 * audio à fournir. Ils sont déclenchés par les événements que le moteur note (EVT_... dans
 * simulation.h) : déchet détecté, ramassé, trié, recharge, panne, technicien, pollution...
 */

#ifndef SON_H
#define SON_H

#include "simulation.h"

void charger_sons(void);                      /* après InitWindow */
void liberer_sons(void);                      /* avant CloseWindow */
void jouer_sons(t_simulation *sim);           /* à chaque image pendant le jeu (lit les événements) */
void son_debut_partie(void);
void son_fin_partie(void);
void basculer_son(void);                      /* touche M : couper / remettre le son */
int son_actif(void);

#endif
