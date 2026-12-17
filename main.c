/*
 * main.c — Programme principal EcoBots
 *
 * Relie les trois modules : saisie (clavier, souris) -> simulation (moteur) -> affichage (écran).
 * C'est le seul fichier qui connaît à la fois l'IHM et le moteur.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "simulation.h"
#include "affichage.h"
#include "saisie.h"

/* Traite toutes les touches et tous les clics arrivés depuis le dernier tick */
static void traiter_saisies(t_simulation *sim)
{
    t_commande cmd;
    t_position case_cliquee;
    int x, y;

    while ((cmd = lire_commande(&x, &y)) != AUCUNE && sim->en_cours) {
        if (cmd == CLIC) {
            if (ecran_vers_case(x, y, &case_cliquee)) {
                definir_destination(sim, case_cliquee.lig, case_cliquee.col);
            }
        } else {
            appliquer_commande(sim, cmd);
        }
    }
}

/* Un bip (caractère '\a') pour les événements importants : la console n'a pas d'autres sons */
static void bip_si_important(t_simulation *sim)
{
    if (sim->evenements[EVT_PANNE] || sim->evenements[EVT_ALERTE_POLLUTION]
        || sim->evenements[EVT_POLLUTION_DEFINITIVE]) {
        printf("\a");
    }
    effacer_evenements(sim);
}

/* Joue une simulation en temps réel, jusqu'à ce que l'utilisateur appuie sur Échap.
 * aleatoire = 1 : réserve tirée au hasard ; 0 : réserve fixe. */
static void lancer_simulation(int aleatoire)
{
    t_simulation sim;

    if (aleatoire) {
        init_simulation_aleatoire(&sim);
    } else {
        init_simulation(&sim);
    }
    preparer_ecran_simulation();
    while (sim.en_cours) {
        traiter_saisies(&sim);                 /* 1. lire clavier et souris */
        avancer_temps(&sim);                   /* 2. faire avancer le monde d'un tick */
        afficher_simulation(&sim);             /* 3. redessiner */
        bip_si_important(&sim);
        attendre_ms(1000 / TICKS_PAR_SECONDE); /* 4. attendre le tick suivant */
    }
    afficher_bilan(&sim);
    attendre_touche();
}

int main(void)
{
    int choix;

    srand((unsigned int) time(NULL));   /* une seule fois, au tout début */
    affichage_initialiser();
    saisie_initialiser();

    do {
        afficher_menu();
        choix = lire_choix_menu(1, 4);

        if (choix == 1) {
            lancer_simulation(1);
        } else if (choix == 2) {
            lancer_simulation(0);
        } else if (choix == 3) {
            afficher_regles();
            attendre_touche();
        }
    } while (choix != 4);

    afficher_au_revoir();
    saisie_terminer();   /* rend au terminal son fonctionnement normal */
    return EXIT_SUCCESS;
}
