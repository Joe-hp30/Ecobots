/*
 * affichage_raylib.h — Affichage graphique avec raylib (partie IHM, mode graphique)
 *
 * Même rôle que affichage.h, mais dans une fenêtre graphique au lieu de la console.
 * Ces fonctions LISENT l'état de la simulation (const) mais ne le modifient jamais.
 *
 * Tout est dessiné dans une "fenêtre virtuelle" de LARGEUR_FENETRE x HAUTEUR_FENETRE pixels,
 * agrandie ou réduite automatiquement pour remplir l'écran (le jeu démarre en plein écran,
 * F11 pour passer en fenêtre) : la carte prend toute la place disponible.
 */

#ifndef AFFICHAGE_RAYLIB_H
#define AFFICHAGE_RAYLIB_H

#include "simulation.h"

/* Dimensions de la fenêtre virtuelle */
#define TAILLE_CASE      32
#define HAUT_BANDEAU     64                              /* bandeau du haut (titre, temps) */
#define LARGEUR_GRILLE   (NB_COLONNES * TAILLE_CASE)
#define HAUTEUR_GRILLE   (NB_LIGNES * TAILLE_CASE)
#define LARGEUR_PANNEAU  360                             /* panneau d'infos, à droite */
#define LARGEUR_FENETRE  (LARGEUR_GRILLE + LARGEUR_PANNEAU)
#define HAUTEUR_FENETRE  (HAUT_BANDEAU + HAUTEUR_GRILLE)

/* À appeler une fois après InitWindow (charge la police), et avant CloseWindow */
void charger_ressources(void);
void liberer_ressources(void);

/* Remplacent BeginDrawing / EndDrawing : mettent la fenêtre virtuelle à l'échelle */
void commencer_dessin(void);
void finir_dessin(void);

void dessiner_menu(void);
void dessiner_simulation(const t_simulation *sim, int souris_x, int souris_y);
void dessiner_bilan(const t_simulation *sim);

/* Vue « Factorio » (par défaut) : la caméra suit l'engin piloté, molette = zoom, clic droit = déplacer,
 * Espace = recentrer, clic sur la mini-carte = y aller. À appeler à chaque image pendant le jeu. */
void mettre_a_jour_camera(const t_simulation *sim);
void basculer_vue(void);   /* touche V : vue « Factorio » <-> ancienne vue (carte entière) */

/* Boutons cliquables du panneau (mode auto, son) : lequel est sous la souris ? */
enum { AUCUN_BOUTON, BOUTON_AUTO, BOUTON_SON };
int bouton_sous_souris(int x, int y);

/* Position de la souris dans la fenêtre virtuelle (à donner aux fonctions ci-dessous) */
void position_souris(int *x, int *y);

/* Convertit une position (fenêtre virtuelle) en case de la grille. Renvoie 1 si elle est sur la grille. */
int souris_vers_case(int x, int y, t_position *p);

#endif
