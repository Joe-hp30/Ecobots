/*
 * son.c — Petits effets sonores de la version graphique (raylib)
 *
 * Chaque son est une courte suite de notes calculée au lancement (onde sinusoïdale avec une pointe
 * d'onde carrée, attaque rapide et fin qui s'éteint en douceur), puis chargée avec LoadSoundFromWave.
 * Fonctions raylib utilisées : InitAudioDevice, IsAudioDeviceReady, CloseAudioDevice,
 * LoadSoundFromWave, UnloadSound, PlaySound, SetSoundVolume.
 */

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "raylib.h"
#include "son.h"

#define FREQ_ECHANTILLONS 44100
#define VOLUME            0.35f

typedef enum {
    S_DETECTION, S_RAMASSAGE, S_TRI, S_RECHARGE, S_RECHARGE_FINIE, S_PANNE, S_REFUS, S_EN_ROUTE,
    S_ALERTE, S_AUTO_OUI, S_AUTO_NON, NB_SONS
} t_son;

/* Une note : fréquence de départ et d'arrivée (glissando), durée en secondes, part d'onde carrée */
typedef struct {
    float f_debut, f_fin, duree, carre;
} t_note;

static Sound sons[NB_SONS];
static int sons_charges = 0;
static int actif = 1;

/* Fabrique un son à partir d'une suite de notes */
static Sound fabriquer(const t_note *notes, int nb)
{
    Wave w;
    int i, k, total = 0, pos = 0;
    short *ech;

    for (i = 0; i < nb; i++) {
        total += (int) (notes[i].duree * FREQ_ECHANTILLONS);
    }
    ech = (short *) calloc((size_t) total, sizeof(short));
    if (ech == NULL) {
        Sound vide;
        memset(&vide, 0, sizeof(vide));
        return vide;
    }
    for (i = 0; i < nb; i++) {
        int n = (int) (notes[i].duree * FREQ_ECHANTILLONS);
        float phase = 0.0f;
        for (k = 0; k < n; k++) {
            float t = (float) k / n;                                     /* avancée dans la note : de 0 à 1 */
            float f = notes[i].f_debut + (notes[i].f_fin - notes[i].f_debut) * t;   /* la note peut glisser */
            float volume = 1.0f - t;                                     /* le son s'éteint peu à peu */
            float onde, carre;
            if (k < 200) {
                volume = volume * k / 200.0f;                            /* début en douceur (pas de "clic") */
            }
            phase += 2.0f * 3.14159265f * f / FREQ_ECHANTILLONS;
            /* surtout une sinusoïde (son doux), avec un peu d'onde carrée (son de jeu vidéo) */
            if (sinf(phase) > 0) {
                carre = 1.0f;
            } else {
                carre = -1.0f;
            }
            onde = sinf(phase) * (1.0f - notes[i].carre) + carre * notes[i].carre * 0.5f;
            ech[pos] = (short) (onde * volume * 0.8f * 32767.0f);   /* 32767 = valeur maximale d'un short */
            pos++;
        }
    }
    w.frameCount = (unsigned int) total;
    w.sampleRate = FREQ_ECHANTILLONS;
    w.sampleSize = 16;
    w.channels = 1;
    w.data = ech;
    {
        Sound s = LoadSoundFromWave(w);
        UnloadWave(w);   /* libère "ech" */
        SetSoundVolume(s, VOLUME);
        return s;
    }
}

void charger_sons(void)
{
    static const t_note detection[] = {{880, 880, 0.07f, 0.1f}, {1320, 1320, 0.16f, 0.1f}};
    static const t_note ramassage[] = {{520, 900, 0.09f, 0.2f}};
    static const t_note tri[] = {{523, 523, 0.07f, 0.15f}, {659, 659, 0.07f, 0.15f}, {784, 784, 0.07f, 0.15f},
                                 {1047, 1047, 0.18f, 0.15f}};
    static const t_note recharge[] = {{300, 900, 0.30f, 0.3f}};
    static const t_note recharge_finie[] = {{784, 784, 0.08f, 0.1f}, {1047, 1047, 0.16f, 0.1f}};
    static const t_note panne[] = {{440, 300, 0.20f, 0.6f}, {330, 200, 0.30f, 0.6f}};
    static const t_note refus[] = {{180, 170, 0.09f, 0.7f}, {180, 160, 0.12f, 0.7f}};
    static const t_note en_route[] = {{1000, 1100, 0.035f, 0.0f}};
    static const t_note alerte[] = {{988, 988, 0.12f, 0.5f}, {740, 740, 0.12f, 0.5f}, {988, 988, 0.12f, 0.5f},
                                    {740, 740, 0.18f, 0.5f}};
    static const t_note auto_oui[] = {{587, 587, 0.07f, 0.1f}, {880, 880, 0.14f, 0.1f}};
    static const t_note auto_non[] = {{880, 880, 0.07f, 0.1f}, {587, 587, 0.14f, 0.1f}};

    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        return;   /* pas de carte son : le jeu marche sans */
    }
    sons[S_DETECTION] = fabriquer(detection, 2);
    sons[S_RAMASSAGE] = fabriquer(ramassage, 1);
    sons[S_TRI] = fabriquer(tri, 4);
    sons[S_RECHARGE] = fabriquer(recharge, 1);
    sons[S_RECHARGE_FINIE] = fabriquer(recharge_finie, 2);
    sons[S_PANNE] = fabriquer(panne, 2);
    sons[S_REFUS] = fabriquer(refus, 2);
    sons[S_EN_ROUTE] = fabriquer(en_route, 1);
    sons[S_ALERTE] = fabriquer(alerte, 4);
    sons[S_AUTO_OUI] = fabriquer(auto_oui, 2);
    sons[S_AUTO_NON] = fabriquer(auto_non, 2);
    sons_charges = 1;
}

void liberer_sons(void)
{
    int i;

    if (sons_charges) {
        for (i = 0; i < NB_SONS; i++) {
            UnloadSound(sons[i]);
        }
        sons_charges = 0;
    }
    if (IsAudioDeviceReady()) {
        CloseAudioDevice();
    }
}

void basculer_son(void)
{
    actif = !actif;
}

int son_actif(void)
{
    return actif;
}

static void jouer(t_son s)
{
    if (sons_charges && actif) {
        PlaySound(sons[s]);
    }
}

static int commence_par(const char *texte, const char *debut)
{
    return strncmp(texte, debut, strlen(debut)) == 0;
}

static int somme(const int *t)
{
    int i, n = 0;

    for (i = 0; i < NB_TYPES_DECHETS; i++) {
        n += t[i];
    }
    return n;
}

/* Ce qu'on retient d'une image à l'autre pour savoir ce qui vient de se passer */
typedef struct {
    int ticks, detectes, tries, charge, recharges, pannes, mode_auto;
    t_etat_engin etat_drone, etat_robot;
    char message[TAILLE_MESSAGE];
} t_souvenir;

void jouer_sons(const t_simulation *sim)
{
    static t_souvenir avant;
    static int premier = 1;
    t_souvenir maintenant;

    if (sim == NULL) {
        return;
    }
    maintenant.ticks = sim->stats.nb_ticks;
    maintenant.detectes = somme(sim->stats.nb_detectes);
    maintenant.tries = somme(sim->stats.nb_collectes);
    maintenant.charge = charge_totale(&sim->robot);
    maintenant.recharges = sim->stats.nb_recharges;
    maintenant.pannes = sim->stats.nb_pannes;
    maintenant.mode_auto = sim->mode_auto;
    maintenant.etat_drone = sim->drone.etat;
    maintenant.etat_robot = sim->robot.etat;
    memcpy(maintenant.message, sim->message, TAILLE_MESSAGE);

    /* première image, ou nouvelle partie : rien à jouer */
    if (!premier && maintenant.ticks >= avant.ticks) {
        if (maintenant.pannes > avant.pannes) {
            jouer(S_PANNE);
        } else if (maintenant.tries > avant.tries) {
            jouer(S_TRI);
        } else if (maintenant.detectes > avant.detectes) {
            jouer(S_DETECTION);
        } else if (maintenant.charge > avant.charge) {
            jouer(S_RAMASSAGE);
        } else if (maintenant.recharges > avant.recharges) {
            jouer(S_RECHARGE);
        } else if ((avant.etat_drone == EN_RECHARGE && maintenant.etat_drone == OPERATIONNEL)
                   || (avant.etat_robot == EN_RECHARGE && maintenant.etat_robot == OPERATIONNEL)) {
            jouer(S_RECHARGE_FINIE);
        }
        if (maintenant.mode_auto != avant.mode_auto) {
            if (maintenant.mode_auto) {
                jouer(S_AUTO_OUI);
            } else {
                jouer(S_AUTO_NON);
            }
        } else if (strcmp(maintenant.message, avant.message) != 0) {
            if (commence_par(sim->message, "Batterie insuffisante") || commence_par(sim->message, "Destination inaccessible")) {
                jouer(S_REFUS);
            } else if (commence_par(sim->message, "Attention : la pollution") || commence_par(sim->message, "Alerte")) {
                jouer(S_ALERTE);
            } else if (commence_par(sim->message, "En route")) {
                jouer(S_EN_ROUTE);
            }
        }
    }
    avant = maintenant;
    premier = 0;
}
