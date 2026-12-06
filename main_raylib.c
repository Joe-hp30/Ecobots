/*
 * main_raylib.c — Programme principal EcoBots, mode graphique (raylib)
 *
 * Même moteur que la version console (simulation.c) : seuls l'affichage et la saisie changent.
 * La fenêtre est redessinée 60 fois par seconde ; la simulation, elle, avance de
 * TICKS_PAR_SECONDE ticks par seconde, comme en console.
 *
 * Fonctions raylib utilisées pour la saisie :
 *   IsKeyPressed, IsKeyPressedRepeat (flèches, Tab, Entrée, Échap),
 *   GetCharPressed (lettres Z Q S D, quel que soit le clavier),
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

/* Touche maintenue : répétée automatiquement */
static int touche(int code)
{
    return IsKeyPressed(code) || IsKeyPressedRepeat(code);
}

/* Lit clavier et souris pendant le jeu et les transmet au moteur */
static void traiter_saisies(t_simulation *sim)
{
    t_position cible;
    int c;

    if (touche(KEY_UP))    appliquer_commande(sim, HAUT);
    if (touche(KEY_DOWN))  appliquer_commande(sim, BAS);
    if (touche(KEY_LEFT))  appliquer_commande(sim, GAUCHE);
    if (touche(KEY_RIGHT)) appliquer_commande(sim, DROITE);
    if (IsKeyPressed(KEY_TAB))    appliquer_commande(sim, CHANGER_ENGIN);
    if (IsKeyPressed(KEY_ESCAPE)) appliquer_commande(sim, QUITTER);

    /* Lettres tapées (clavier AZERTY ou QWERTY : on lit la lettre, pas la position de la touche) */
    while ((c = GetCharPressed()) != 0) {
        switch (c) {
            case 'z': case 'Z': appliquer_commande(sim, HAUT); break;
            case 's': case 'S': appliquer_commande(sim, BAS); break;
            case 'q': case 'Q': appliquer_commande(sim, GAUCHE); break;
            case 'd': case 'D': appliquer_commande(sim, DROITE); break;
            case 'a': case 'A': appliquer_commande(sim, MODE_AUTO); break;   /* pilote automatique oui / non */
            case 'm': case 'M': basculer_son(); break;
            default: break;
        }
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
    init_simulation(&sim);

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
                    init_simulation(&sim);
                    temps_accumule = 0.0f;
                    ecran = ECRAN_JEU;
                } else if (IsKeyPressed(KEY_ESCAPE)) {
                    fin = 1;
                }
                break;

            case ECRAN_JEU:
                if (IsKeyPressed(KEY_V)) {
                    basculer_vue();
                }
                mettre_a_jour_camera(&sim);   /* zoom, déplacement de la vue, suivi de l'engin */
                traiter_saisies(&sim);
                temps_accumule += GetFrameTime();
                while (temps_accumule >= duree_tick && sim.en_cours) {
                    avancer_temps(&sim);   /* 10 ticks par seconde, quel que soit le nombre d'images */
                    temps_accumule -= duree_tick;
                }
                jouer_sons(&sim);
                if (!sim.en_cours) {
                    ecran = ECRAN_BILAN;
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
