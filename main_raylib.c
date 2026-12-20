/*
 * main_raylib.c — Programme principal EcoBots, mode graphique (raylib)
 *
 * Même moteur que la version console (simulation.c) : seuls l'affichage et la saisie changent.
 * La fenêtre est redessinée 60 fois par seconde ; la simulation, elle, avance de
 * TICKS_PAR_SECONDE ticks par seconde, comme en console.
 *
 * Fonctions raylib utilisées pour la saisie :
 *   IsKeyDown (flèches et Z Q S D maintenues), IsKeyPressed (Tab, 1 à 4, Entrée, Échap, F, V, F11),
 *   GetCharPressed (lettres A et M, quel que soit le clavier),
 *   IsMouseButtonPressed (clic gauche) ; position_souris() convertit la souris dans la fenêtre agrandie.
 *
 * Fenêtre : SetConfigFlags, InitWindow, GetCurrentMonitor, GetMonitorWidth, GetMonitorHeight,
 *   SetWindowSize, SetWindowPosition, SetWindowMinSize, ToggleBorderlessWindowed.
 *   Le jeu démarre en plein écran ; F11 passe en fenêtre (redimensionnable) et inversement.
 *   Le dessin s'adapte toujours à la taille disponible.
 */

#include <stdlib.h>
#include <time.h>
#include "raylib.h"
#include "simulation.h"
#include "affichage_raylib.h"
#include "son.h"

typedef enum {
    ECRAN_MENU,
    ECRAN_JEU,
    ECRAN_BILAN
} t_ecran;

/* Direction demandée au clavier en ce moment (touche enfoncée), ou AUCUNE.
 * Z Q S D sont reconnues par leur PLACE sur le clavier : sur un clavier AZERTY ce sont bien les
 * touches Z Q S D, sur un clavier QWERTY ce sont W A S D (même place). Les flèches marchent aussi. */
static t_commande direction_enfoncee(void)
{
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) {
        return HAUT;
    }
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) {
        return BAS;
    }
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) {
        return GAUCHE;
    }
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) {
        return DROITE;
    }
    return AUCUNE;
}

/* Touche de direction maintenue : l'engin avance d'une case toutes les 0,2 s (5 cases par seconde,
 * comme un trajet au clic), et non à la vitesse de répétition du clavier (environ 30 par seconde),
 * qui donnait l'impression qu'il se téléportait. */
#define DUREE_PAS_CLAVIER ((float) TICKS_PAR_CASE_ENGIN / TICKS_PAR_SECONDE)
static float attente_deplacement = 0.0f;   /* secondes avant le prochain pas au clavier */

/* Lit clavier et souris pendant le jeu et les transmet au moteur */
static void traiter_saisies(t_simulation *sim)
{
    t_position cible;
    int c;

    t_commande direction = direction_enfoncee();

    attente_deplacement = attente_deplacement - GetFrameTime();
    if (direction == AUCUNE) {
        attente_deplacement = 0.0f;   /* touche relâchée : le prochain appui fait avancer tout de suite */
    } else if (attente_deplacement <= 0.0f) {
        appliquer_commande(sim, direction);
        attente_deplacement = DUREE_PAS_CLAVIER;
    }

    if (IsKeyPressed(KEY_TAB))    appliquer_commande(sim, CHANGER_ENGIN);
    /* 1 à 4 : on prend la PLACE de la touche (pas besoin de Maj sur un clavier AZERTY) */
    if (IsKeyPressed(KEY_ONE)   || IsKeyPressed(KEY_KP_1)) appliquer_commande(sim, PILOTER_DRONE_1);
    if (IsKeyPressed(KEY_TWO)   || IsKeyPressed(KEY_KP_2)) appliquer_commande(sim, PILOTER_DRONE_2);
    if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) appliquer_commande(sim, PILOTER_ROBOT_1);
    if (IsKeyPressed(KEY_FOUR)  || IsKeyPressed(KEY_KP_4)) appliquer_commande(sim, PILOTER_ROBOT_2);
    if (IsKeyPressed(KEY_ESCAPE)) appliquer_commande(sim, QUITTER);

    /* Lettres A et M : on lit la LETTRE tapée (et non la place de la touche) */
    c = GetCharPressed();
    while (c != 0) {
        if ((c == 'a' || c == 'A') && !IsKeyDown(KEY_A)) {
            /* sur un clavier QWERTY, la touche A sert à aller à gauche : on ne la compte pas ici */
            appliquer_commande(sim, MODE_AUTO);   /* pilote automatique oui / non */
        }
        if (c == 'm' || c == 'M') {
            basculer_son();
        }
        c = GetCharPressed();
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        int x, y;
        position_souris(&x, &y);
        if (bouton_sous_souris(x, y) == BOUTON_AUTO) {
            appliquer_commande(sim, MODE_AUTO);              /* bouton « Mode auto » du panneau */
        } else if (bouton_sous_souris(x, y) == BOUTON_SON) {
            basculer_son();                                  /* bouton « Son » du panneau */
        } else if (souris_vers_case(x, y, &cible)) {
            definir_destination(sim, cible.lig, cible.col);  /* clic sur la carte : y envoyer l'engin */
        }
    }
}

/* Prépare une fenêtre à 90 % de l'écran (pour quand on quitte le plein écran), puis passe en plein écran */
static void ouvrir_fenetre(void)
{
    int ecran, largeur_ecran, hauteur_ecran, largeur, hauteur;
    float echelle;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(LARGEUR_FENETRE, HAUTEUR_FENETRE, "EcoBots");

    ecran = GetCurrentMonitor();
    largeur_ecran = GetMonitorWidth(ecran);
    hauteur_ecran = GetMonitorHeight(ecran);
    if (largeur_ecran > 0 && hauteur_ecran > 0) {
        echelle = 0.9f * largeur_ecran / LARGEUR_FENETRE;
        if (0.85f * hauteur_ecran / HAUTEUR_FENETRE < echelle) {
            echelle = 0.85f * hauteur_ecran / HAUTEUR_FENETRE;
        }
        largeur = (int) (LARGEUR_FENETRE * echelle);
        hauteur = (int) (HAUTEUR_FENETRE * echelle);
        SetWindowSize(largeur, hauteur);
        SetWindowPosition((largeur_ecran - largeur) / 2, (hauteur_ecran - hauteur) / 2);
    }
    SetWindowMinSize(LARGEUR_FENETRE / 3, HAUTEUR_FENETRE / 3);
    ToggleBorderlessWindowed();   /* plein écran (sans changer la résolution de l'écran) */
}

int main(void)
{
    t_simulation sim;
    t_ecran ecran = ECRAN_MENU;
    float temps_accumule = 0.0f;
    const float duree_tick = 1.0f / TICKS_PAR_SECONDE;
    int fin = 0;

    srand((unsigned int) time(NULL));
    init_simulation(&sim);   /* remplie pour de vrai au lancement d'une partie (menu) */

    ouvrir_fenetre();
    charger_ressources();   /* police : après InitWindow */
    charger_sons();
    SetExitKey(KEY_NULL);   /* Échap ne ferme pas la fenêtre : c'est nous qui le gérons */
    SetTargetFPS(60);

    while (!fin && !WindowShouldClose()) {
        if (IsKeyPressed(KEY_F11)) {
            ToggleBorderlessWindowed();   /* plein écran <-> fenêtre */
        }

        /* ----- Mise à jour ----- */
        switch (ecran) {
            case ECRAN_MENU:
                if (IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    init_simulation_aleatoire(&sim);   /* nouvelle réserve tirée au hasard (E1) */
                    temps_accumule = 0.0f;
                    ecran = ECRAN_JEU;
                    son_debut_partie();
                } else if (IsKeyPressed(KEY_F)) {
                    init_simulation(&sim);             /* réserve fixe, toujours la même */
                    temps_accumule = 0.0f;
                    ecran = ECRAN_JEU;
                    son_debut_partie();
                } else if (IsKeyPressed(KEY_ESCAPE)) {
                    fin = 1;
                }
                break;

            case ECRAN_JEU:
                if (IsKeyPressed(KEY_V)) {
                    basculer_vue();
                }
                traiter_saisies(&sim);
                temps_accumule += GetFrameTime();
                while (temps_accumule >= duree_tick && sim.en_cours) {
                    avancer_temps(&sim);   /* 10 ticks par seconde, quel que soit le nombre d'images */
                    temps_accumule -= duree_tick;
                }
                jouer_sons(&sim);   /* sons des événements de la simulation, et oiseaux */
                if (!sim.en_cours) {
                    ecran = ECRAN_BILAN;
                    son_fin_partie();
                }
                break;

            case ECRAN_BILAN:
                if (IsKeyPressed(KEY_ENTER)) {
                    ecran = ECRAN_MENU;
                } else if (IsKeyPressed(KEY_ESCAPE)) {
                    fin = 1;
                }
                break;
        }

        /* ----- Dessin ----- */
        commencer_dessin();
        switch (ecran) {
            case ECRAN_MENU:
                dessiner_menu();
                break;
            case ECRAN_JEU: {
                int x, y;
                position_souris(&x, &y);
                dessiner_simulation(&sim, x, y);
                break;
            }
            case ECRAN_BILAN:
                dessiner_bilan(&sim);
                break;
        }
        finir_dessin();
    }

    liberer_sons();
    liberer_ressources();
    CloseWindow();
    return EXIT_SUCCESS;
}
